# Trinity Express GPU — Guest/Host Graphics Protocol Map

**Inspection basis:** the host-side source in this repository at the current main revision. This document records the implemented path found in source; it is not a claim that the guest-side producer ABI has been fully recovered.

## 1. Executive finding

The inherited Express GPU path is a **custom VirtIO command transport carrying EGL and OpenGL-style API calls**. QEMU receives descriptor chains through the direct-express VirtIO device, assembles calls, routes them to worker contexts, and the express-gpu subsystem decodes the function IDs into host OpenGL calls. EGL-like context and surface handles are mapped to host objects. Rendering occurs into host OpenGL textures/framebuffers, and a separate GLFW/WGL main-window thread composites a selected graphic buffer to the visible window.

The existing GPU probes do not alter this path. Creating a Vulkan logical device or presenting a Vulkan diagnostic frame proves only that the standalone Vulkan probe can use that adapter; it does not make the inherited Express GPU calls execute on Vulkan.

**Integration consequence:** Vulkan cannot be integrated by replacing only the final glfwSwapBuffers call, the opengl_paint routine, or the standalone presentation probe. A backend must account for the command decoder, context/surface semantics, resource identity and lifetime, synchronization, buffer transfer/composition, and the visible-window presentation path.

## 2. Source map

| Responsibility | Main source |
| --- | --- |
| VirtIO device and queue realization | [direct_express.c](../../hw/direct-express/direct_express.c), [direct_express_pci.c](../../hw/direct-express/direct_express_pci.c) |
| Virtqueue call assembly, scatter/gather access and recycling | [direct_express_distribute.c](../../hw/direct-express/direct_express_distribute.c), [direct_express_distribute.h](../../include/direct-express/direct_express_distribute.h) |
| Bounded host descriptor/scatter validation | [direct_express_sg.c](../../hw/direct-express/direct_express_sg.c), [direct_express_sg.h](../../include/direct-express/direct_express_sg.h) |
| Per-thread worker queue | [express_handle_thread.c](../../hw/direct-express/express_handle_thread.c) |
| Device/function ID encoding | [express_device_common.h](../../include/direct-express/express_device_common.h) |
| GL command IDs and decoder | [glv3_trans.h](../../include/express-gpu/glv3_trans.h), hw/express-gpu/glv3_trans.c, hw/express-gpu/glv1.c |
| EGL command IDs and decoder | [egl_trans.h](../../include/express-gpu/egl_trans.h), [egl_trans.c](../../hw/express-gpu/egl_trans.c); bounded EGLint parsing in [express_gpu_egl_attributes.c](../../hw/express-gpu/express_gpu_egl_attributes.c) |
| Counted GL string payloads | [glv3_trans.c](../../hw/express-gpu/glv3_trans.c); bounded string parsing/copying in [express_gpu_gl_string_payload.c](../../hw/express-gpu/express_gpu_gl_string_payload.c) |
| Fixed buffer/mapping command headers | [glv3_trans.c](../../hw/express-gpu/glv3_trans.c); alignment-safe C99 decoders in [express_gpu_gl_flush_mapped_range_payload.c](../../hw/express-gpu/express_gpu_gl_flush_mapped_range_payload.c), [express_gpu_gl_unmap_buffer_payload.c](../../hw/express-gpu/express_gpu_gl_unmap_buffer_payload.c), [express_gpu_gl_map_buffer_range_payload.c](../../hw/express-gpu/express_gpu_gl_map_buffer_range_payload.c) and [express_gpu_gl_buffer_data_payload.c](../../hw/express-gpu/express_gpu_gl_buffer_data_payload.c) |
| Counted GL uniform-query payloads | [glv3_trans.c](../../hw/express-gpu/glv3_trans.c); overflow-safe count sizing in [express_gpu_gl_uniform_payload.c](../../hw/express-gpu/express_gpu_gl_uniform_payload.c) |
| Bounded GL query result buffers | [glv3_trans.c](../../hw/express-gpu/glv3_trans.c); fixed-header/variable-result sizing in [express_gpu_gl_query_output.c](../../hw/express-gpu/express_gpu_gl_query_output.c) |
| Guest-handle to host-context/surface mapping | [offscreen_render_thread.c](../../hw/express-gpu/offscreen_render_thread.c), [offscreen_render_thread.h](../../include/express-gpu/offscreen_render_thread.h) |
| Host WGL/EGL setup | [egl_display_wgl.c](../../hw/express-gpu/egl_display_wgl.c), [egl_window_wgl.c](../../hw/express-gpu/egl_window_wgl.c) |
| FBO, surface and graphic-buffer management | [egl_draw.c](../../hw/express-gpu/egl_draw.c), [egl_surface.c](../../hw/express-gpu/egl_surface.c), hw/express-gpu/glv3_resource.c |
| Visible window, composition and input | [express_gpu_render.c](../../hw/express-gpu/express_gpu_render.c) |

## 3. Transport and call envelope

### Device realization

- direct_express_pci.c exposes the device through the VirtIO PCI wrapper and forces VirtIO 1.0 mode.
- direct_express.c realizes a VirtIO device named direct-express, with device ID 32.
- The device adds one VirtQueue with a configured size of 1024 and advertises VIRTIO_RING_F_INDIRECT_DESC.
- The queue callback starts or wakes the distribution worker. The device is marked as a display-category device and is not hot-pluggable in this implementation.

### Call header and function encoding

The first element in a packaged call is parsed as a Direct_Express_Flag_Buf. Its fields include id, para_num, thread_id, process_id and unique_id, plus flag/timing fields.

express_device_common.h defines the packed ID interpretation:

- GET_DEVICE_ID(id) extracts the high 32 bits and selects the registered Express device handler.
- GET_FUN_ID(id) extracts the low 24 bits and selects the operation within that handler.
- Bits around bit 24 are also used by the FUN_NEED_SYNC and FUN_HAS_HOST_SYNC macros.

The following queue elements are packaged as the call's parameter elements. Each element can hold multiple scatter/gather segments through Guest_Mem and Scatter_Data. The packer expects the dispatch/header element and parameter elements to follow different descriptor-direction checks; malformed or incomplete groups are not treated as complete calls.

The data helpers' names are easy to misread: in the current implementation, guest_write() copies bytes from guest descriptor memory into a host buffer, while guest_read() copies host-buffer bytes back into guest descriptor memory. Backend work must preserve the actual byte direction and lifetime, not infer it from the helper names.

### Dispatch and execution

1. call_distribute_thread() polls/pops the VirtQueue and packages the descriptor chain into a Direct_Express_Call.
2. push_to_thread() uses the device ID in the packed function ID to find the registered Express_Device_Info.
3. Express_Device_Info.get_context() returns or creates a worker context.
4. call_push() places the call on that context's bounded ring queue; handle_thread_run() executes the handler on its QEMU worker thread.
5. Completion callbacks place calls on a recycle queue. The distribution thread returns the descriptor elements to the VirtQueue and notifies the guest according to the existing batching logic.

A Thread_Context is created per unique_id in the renderer's context map; process-level state is shared through a Process_Context indexed by process_id. The process context holds guest-handle maps for contexts and surfaces, a graphic-buffer map and EGL-sync resource bookkeeping.

## 4. Graphics command decoding

offscreen_render_thread.c registers an Express_Device_Info entry named express-gpu with type ID EXPRESS_GPU_FUN_ID (1). Its call handler is decode_invoke().

The current host-side decoder dispatches by GET_FUN_ID(call->id):

| Function ID range/value | Decoder |
| --- | --- |
| >= 200000 | Test/diagnostic decoder |
| > 10000 | EGL decoder |
| == 9999 | Cluster/batched-call decoder |
| Otherwise | GL v3 decoder |

The GL decoder is not a generic opaque command-buffer pass-through. It parses operation-specific parameter payloads and invokes host GL wrappers. The function-ID header contains a large set of operations for buffers, textures, shaders/programs, vertex state, draw calls, framebuffers, queries and synchronization. For example, glTexImage2D, glDrawArrays, glBindFramebuffer, glReadPixels and glFenceSync have explicit host-side decode/translation paths. GL v1 operations are also present.

The EGL decoder parses operations including context creation/destruction, surface creation/destruction, make-current, swap, sync and related resource operations. eglMakeCurrent carries guest display/draw/read/context handles and graphic-buffer metadata. eglSwapBuffers_sync carries the surface handle, graphic-buffer ID, dimensions and HAL pixel format.

The five legacy EGLint attribute-list paths now validate the terminator against
the remaining packed descriptor byte count before dispatch. The C99 parser
requires complete attribute/value pairs and uses `memcpy` for safe bounded
inspection. The translator copies the validated list into aligned host storage
before the existing EGL handlers read its entries. This is host-side input
bounds hardening, not a guest-protocol or ABI change. EGLAttrib lists continue
to use their separate pointer-width parser. The GL decoder also validates counted C-string arrays and the length-prefixed shader-source payload before building host pointer arrays. Shader source is copied into writable, NUL-terminated storage because the existing translator scans and rewrites source text. Chunk 57 bounds the count-driven uniform-query inputs and outputs. Chunk 58 validates fixed metadata plus guest-requested variable output capacity for active attribute/uniform names, transform-feedback varying names, uniform-block/resource names and program/shader info logs; host result storage is zero-initialized before copying to the guest. Chunk 57 applies the same boundary discipline to glGetUniformIndices and glGetActiveUniformsiv: parameter counts, each name terminator, the input index array and result capacity are checked before either host GL query. Chunk 59 extends count-to-byte and descriptor checks to glGetProgramResourceiv and glGetAttachedShaders: property inputs are copied into aligned host storage, result sizing includes the fixed GLsizei prefix, and zero-initialized output buffers are copied only after complete scatter capacity is verified. Chunk 61 fixes glGetActiveUniformBlockiv output bounds, including the variable-length GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES array sized from GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS.

Chunk 60 hardens variable-length glGetProgramBinary, glGetShaderSource and glGetProgramPipelineInfoLog outputs using fixed result metadata prefixes, overflow-safe bufSize checks, complete output descriptor capacity validation and checked zero-initialized result storage.\n\n## 5. Surface, buffer and presentation lifecycle

The inherited implementation has at least two distinct rendering/composition roles:

**Guest-context rendering worker**

- Render_Thread_Context stores the current host OpenGL context, current draw/read surfaces and the process context.
- Guest EGL handles are mapped to host Opengl_Context and Window_Buffer objects.
- egl_surface_swap_buffer() resolves or creates a Graphic_Buffer by the guest graphic-buffer ID and HAL format.
- connect_gbuffer_to_surface() attaches the buffer texture to host framebuffer objects. Window surfaces maintain multiple FBO slots and rotate the active slot; multisample configurations may use separate sampler FBO/renderbuffer resources.
- GL sync objects are used to coordinate access to shared buffer resources. Context and buffer destruction is delayed/managed through the process maps and main-window events.

**Main-window composer/presenter**

- The first render context starts native_window_thread().
- That thread creates a GLFW window and current OpenGL context, obtains the WGL context/DC on Windows, initializes the WGL-backed EGL support and loads GL entry points through GLAD.
- The main loop services buffer/window lifecycle events, polls input, paints the selected display_gbuffer texture and calls glfwSwapBuffers().
- The paint path waits on the graphic buffer's GL sync object before sampling it and creates a new GL fence after use.
- GLFW keyboard/mouse callbacks are forwarded into QEMU's input event path.

This separation matters for a Vulkan backend: guest rendering, shared-buffer synchronization, composition and visible-window presentation currently span more than one context/thread role. Any replacement must define the resource-sharing and synchronization contract between them.

## 6. Guest-visible graphics capabilities are virtualized

express_gpu_render.c defines fixed guest-facing values including:

- GL_VENDOR: ARM
- GL_RENDERER: Mali-G77
- GLES version prefix: OpenGL ES 3.1 (
- GLSL version: OpenGL ES GLSL ES 3.10

The static capability builder combines those values with queried host-GL information and filters/constructs the guest extension set using explicit supported/unsupported extension lists. The host GL_VENDOR, GL_RENDERER and GL_VERSION are separately queried for diagnostics; they are not simply copied through as the guest-facing vendor/renderer identity.

Therefore, **do not use the guest-reported ARM / Mali-G77 strings to identify the physical Windows render adapter**. The host GL context and OS/driver telemetry are the relevant evidence for that. The existing Vulkan probe also remains separate from this guest-facing capability layer.

## 7. What is and is not proven by this inspection

**Confirmed from the inspected host source**

- The guest/host graphics path uses a custom VirtIO transport and packed function IDs.
- The renderer decodes EGL and GL-style operations and calls host OpenGL functions.
- The Windows host setup uses GLFW and WGL-specific EGL/context helpers.
- Graphic buffers, FBOs and GL sync resources participate in the render/composition path.
- The guest-visible GL vendor/renderer strings are fixed constants rather than raw physical-adapter identity.

**Not established by the inspected tree**

- The matching guest-side producer/driver source and its exact ABI/version contract. The current repository tree contains the host QEMU device/decoder files but no corresponding Express guest driver/client source tree.
- A complete guest-protocol specification or version negotiation mechanism.
- A Vulkan command stream, Vulkan resource ABI or Vulkan guest driver in this host path.
- A runtime mechanism that connects the standalone LUID-selected Vulkan device to express-gpu.
- Physical GPU/display routing for the user's laptop.

The guest-side implementation must be located and version-pinned before changing or claiming compatibility with the transport ABI.

## 8. Backend integration constraints and recommended seam

Do not change the VirtIO transport or guest function IDs as the first renderer task. Keep the direct-express descriptor protocol and the guest API contract stable while defining a host-side renderer boundary.

The boundary must eventually own or explicitly delegate:

1. Host device/adapter initialization and actual-device identity reporting.
2. Guest-context creation, sharing, current-context transitions and destruction.
3. Guest-surface creation, dimensions, format selection and swap/surface lifecycle.
4. Buffer, texture, renderbuffer and framebuffer object identity, storage and import/export.
5. Shader/program compilation/linking and all translated GL state/draw operations.
6. Readback paths and guest-visible results for query/get operations.
7. EGLImage/graphic-buffer sharing, multisample resolve and buffer lifetime.
8. GL fence/wait semantics and cross-thread/cross-queue synchronization.
9. The composer path that samples the completed guest buffer and presents to the Win32 window.
10. Capability reporting so the advertised GLES/extension set never exceeds what the chosen backend can actually implement.

There are two broad implementation strategies to evaluate; neither has been selected:

- **Preserve the guest GL/EGL command contract and use a GL/GLES-to-explicit-API translation layer** behind the host EGL/GL boundary. This could limit changes to the command decoder, but must be checked for the required GLES/EGL extensions, external-buffer semantics, synchronization, licensing and Windows deployment constraints.
- **Implement a native explicit-API renderer** that translates the existing GL/EGL calls into Vulkan or Direct3D resources/commands. This offers control but is a substantial API implementation: resource/state tracking, shader translation, query/readback behaviour, sync, shared buffers and context semantics all need coverage.

Do not assume a replacement of glfwSwapBuffers() or a Vulkan swapchain alone is a renderer backend. The first implementation step should be a deliberately narrow backend interface with a proof path for one context, one offscreen surface, one texture/buffer and one presentable frame—after the guest ABI and resource ownership are documented.

## 9. Immediate next engineering gates

1. Locate and pin the guest-side Express producer/driver source and compare its structure definitions/function IDs with the host code.
2. Host-side descriptor direction and bounded scatter/gather copy tests are implemented in Chunk 48; a guest-origin packet fixture remains unavailable and must not be fabricated.
3. Document the current host GL context/device identity at context creation separately from the synthesized guest strings.
4. Define a C-compatible host renderer interface that can coexist with the existing renderer while the baseline remains buildable.
5. Prototype a single EGL context/surface and buffer-composition path behind that interface before expanding to the complete GL operation set.
6. Evaluate candidate translation layers and explicit backends only against the actual required EGL/GLES extensions and graphic-buffer/sync model.

## 10. First host renderer boundary (Chunk 9)

The first versioned host backend interface is now present in
`include/express-gpu/express_gpu_backend.h`. It uses opaque C handles and a
small vtable for backend initialization, context creation, make-current /
unbind, and context destruction. The generic dispatcher in
`hw/express-gpu/express_gpu_backend.c` validates the ABI version and vtable
size before forwarding operations.

The only implementation is
`hw/express-gpu/express_gpu_backend_gl.c`, which wraps inherited OpenGL/WGL
main-context setup, the WGL pbuffer context path and independent GLFW child
window contexts. Context lifecycle calls in the Express renderer are routed
through this boundary. The main-window event loop, independent-window
visibility/resize policy, GL object/resource operations, FBO/graphic-buffer
management, GL synchronization, composition and `glfwSwapBuffers()` remain
on the legacy renderer path.

This is an architectural seam, not a new graphics backend. It has no adapter
selection or LUID plumbing, and it does not connect the standalone Vulkan
probe to Express GPU. The guest-side producer ABI remains unverified; no
transport or guest function-ID changes were made. See
[RENDERER_BACKEND.md](RENDERER_BACKEND.md) for scope and source map.


## 11. Variable-length GL state-query result (Chunk 62)

The host decoder's `glGetIntegerv(GL_COMPRESSED_TEXTURE_FORMATS, ...)` path must not treat the format list as a scalar. The correct result count is obtained from the same current host context with `glGetIntegerv(GL_NUM_COMPRESSED_TEXTURE_FORMATS, &count)`. The decoder validates the count, byte-size arithmetic and complete guest output scatter capacity before issuing the list query, allocates checked zero-initialized storage, and copies back exactly the number of bytes reported by the count.

This hardens the host-side result buffer only. It does not infer the guest producer's descriptor convention, alter the command ID or transport, or prove Android guest compatibility.


## 12. Typed compressed-format GL query results (Chunk 63)

The `GL_COMPRESSED_TEXTURE_FORMATS` pname is a variable-length array whose
element count is `GL_NUM_COMPRESSED_TEXTURE_FORMATS`. The host decoder applies
that count to `glGetIntegerv`, `glGetBooleanv` and `glGetFloatv`, computing
bytes with the corresponding `GLint`, `GLboolean` or `GLfloat` element size.
The shared sizing path rejects negative counts, overflow and incomplete guest
scatter capacity before the list query.

The boolean and float paths also use bounded pname extraction, checked
zero-initialized host result buffers and exact-length guest copy-back instead
of copying the full descriptor length. No function IDs, parameter ordering,
transport layout or asserted guest ABI changed. The matching guest producer
descriptor convention remains unverified.


## 13. 64-bit GL state-query output bounds (Chunk 64)

The `glGetInteger64v` host decoder now uses the shared checked pname
extraction, result-size calculation and guest scatter-capacity validation
used by the other typed state getters. It allocates zero-initialized
`GLint64` storage and copies back only the required result bytes, rather than
the complete guest descriptor length. The portable counted-array contract
covers eight-byte elements. Function IDs, parameter order and transport
layout are unchanged; guest producer descriptor compatibility remains
unverified.


## 14. Indexed GL state-query output bounds (Chunk 65)

The indexed `glGetBooleani_v`, `glGetIntegeri_v` and
`glGetInteger64i_v` decoders now copy their fixed target/index inputs from a
validated guest payload rather than direct casts. They derive result element
count from `gl_pname_size(target)`, multiply by the exact `GLboolean`,
`GLint` or `GLint64` width with overflow and descriptor-capacity validation,
use zero-initialized host buffers, and copy back only the required bytes.
This covers both scalar indexed state and vector-valued targets such as
indexed color masks, viewport and scissor rectangles. No guest function IDs,
parameter ordering or transport layout is changed; the guest descriptor
convention remains to be checked against matching producer source.



## 15. Count-bounded internal-format query output (Chunk 66)

The `glGetInternalformativ` decoder now treats its `GLsizei count` as an
untrusted guest-supplied result element count. It reads the fixed
target/internalformat/pname/count header through a validated guest payload,
checks nonnegative count-to-byte arithmetic and complete output scatter
capacity before the host call, and returns only the exact number of
zero-initialized `GLint` result bytes requested. This removes the legacy
signed multiplication and full-descriptor copy-back in this handler.

The change is host-side marshalling only. It does not change the command ID,
parameter order, VirtIO/Direct Express envelope or claim guest descriptor ABI
compatibility; the corresponding guest producer source remains unavailable.



## 16. Bounded multisample-position query output (Chunk 67)

The `glGetMultisamplefv` decoder now copies its fixed `GLenum pname +
GLuint index` header from validated guest payload memory using `memcpy`,
rather than direct pointer casts. It reuses the common typed query-result
sizing helper, which resolves `GL_SAMPLE_POSITION` to two `GLfloat`
elements, and checks the complete output scatter capacity before dispatch.
The result buffer is zero-initialized and only the exact result bytes are
copied back, not the full output descriptor.

This is host-side marshalling only; command IDs, parameter ordering and
transport layout remain unchanged. The matching guest producer descriptor
convention is still unverified.



## 17. Bounded sync query result output (Chunk 68)

The `glGetSynciv` decoder now copies its fixed sync-handle, pname and
`GLsizei bufSize` header from validated guest payload memory using
`memcpy`. It calculates result capacity with the shared counted-array
helper including the fixed `GLsizei length` prefix, rejects negative counts
and overflow/short descriptors before the host GL call, and copies back only
the exact zero-initialized prefix-plus-`GLint` array bytes.

This does not change the guest command ID, parameter order or transport
layout. The serialized sync-handle and descriptor conventions are still
not verified against matching guest producer source.


## 18. Bounded texture-level parameter query results (Chunk 69)

The `glGetTexLevelParameteriv` and `glGetTexLevelParameterfv` host
decoders now read their fixed `GLenum target + GLint level + GLenum pname`
header from a validated guest payload and extract each field with aligned
`memcpy`. They derive result element count from `gl_pname_size(pname)`,
calculate bytes using the exact `GLint` or `GLfloat` width, and verify the
complete output scatter capacity before dispatch. Result storage is checked
and zero-initialized; only the required result bytes are copied back.

The existing legacy target-based and DSA texture-name query branches remain
unchanged. This is host-side marshalling only: guest function IDs, parameter
ordering and transport layout are not changed, and the matching guest
producer's descriptor convention remains unverified.


## 19. Bounded texture parameter query results (Chunk 70)

The `glGetTexParameteriv` and `glGetTexParameterfv` host decoders now
extract their fixed `GLenum target + GLenum pname` input header from a
validated guest payload using aligned `memcpy`. They reuse the typed
pname-derived output sizing helper with the exact `GLint`/`GLfloat`
element width, verify complete scatter capacity before host GL dispatch,
use checked zero-initialized result storage and copy back only the exact
result bytes.

The existing `GL_TEXTURE_EXTERNAL_OES` temporary 2D binding and active
texture restoration behavior is preserved, as is the DSA texture-name query
branch. This is host-side marshalling only; command IDs, input ordering and
transport layout are unchanged. Guest producer descriptor compatibility
remains unverified.


## 20. Bounded sampler parameter query results (Chunk 71)

The `glGetSamplerParameteriv` and `glGetSamplerParameterfv` host
decoders now copy their fixed `GLuint sampler + GLenum pname` input header
from validated guest payload memory using aligned `memcpy`. They reuse the
pname-derived typed output-size helper with the exact `GLint`/`GLfloat`
element width, verify complete output scatter capacity before host GL
dispatch, allocate checked zero-initialized result buffers and copy back
only the exact required bytes.

This change is host-side marshalling only. Guest command IDs, parameter
ordering and transport layout are unchanged; the matching guest producer
sampler-handle and output descriptor conventions remain unverified.


### Sampler border-color result extent

The shared `gl_pname_size()` mapping now classifies
`GL_TEXTURE_BORDER_COLOR` as a four-component result. This prevents the
sampler parameter handlers from allocating a one-element buffer for the
four-component border-color query. Both integer and float output paths use
the same corrected pname mapping and then apply their respective element
width.


## 21. Bounded query-object query results (Chunk 72)

The `glGetQueryiv` and `glGetQueryObjectuiv` host decoders now extract
their fixed `GLenum target + GLenum pname` and `GLuint query + GLenum
pname` headers from validated guest payload memory using bounded helpers
and aligned `memcpy`. They use pname-derived output sizing with the precise
`GLint`/`GLuint` element width, validate the complete output scatter
capacity before GL dispatch, allocate zero-initialized result buffers and
copy back only the exact result bytes.

This is host-side marshalling only. Guest command IDs, parameter order and
transport layout are unchanged; the guest query-object handle and output
descriptor conventions remain unverified against matching producer source.


## 22. Bounded framebuffer and renderbuffer query results (Chunk 73)

The `glGetFramebufferAttachmentParameteriv` and
`glGetRenderbufferParameteriv` host decoders now read fixed input headers
from validated guest payload memory using bounded helpers and aligned
`memcpy`. The framebuffer attachment header is three `GLenum` values;
the renderbuffer header is two. Both paths calculate result capacity with
the pname-derived helper and `GLint` element width, verify the complete
output scatter descriptor before GL dispatch, allocate zero-initialized
storage and copy back only the exact scalar bytes.

This is host-side marshalling only. Guest command IDs, parameter ordering
and transport layout are unchanged; guest producer descriptor conventions
remain unverified.


## 23. Bounded program and shader query results (Chunk 74)

The `glGetProgramiv` and `glGetShaderiv` host decoders now read their
fixed `GLuint object + GLenum pname` headers from validated guest payload
memory through the typed bounded decoder and aligned `memcpy`. Both use
pname-derived `GLint` result sizing, validate the complete output scatter
capacity before GL dispatch, allocate zero-initialized storage and copy
back only the exact required bytes.

The program query preserves the three-element
`GL_COMPUTE_WORK_GROUP_SIZE` result. No command IDs, parameter order or
transport layout changed; guest producer handle and output descriptor
conventions remain unverified.


## 24. Bounded framebuffer and program-pipeline query results (Chunk 75)

The `glGetFramebufferParameteriv` and `glGetProgramPipelineiv` host
decoders now extract their fixed `GLenum target + GLenum pname` and
`GLuint pipeline + GLenum pname` input headers from validated guest
payload memory through bounded decoders and aligned `memcpy`. Both use
the common pname-derived output-size helper with the exact `GLint`
element width, verify complete output scatter capacity before dispatch,
allocate zero-initialized result buffers and copy back only exact result
bytes.

This is host-side marshalling only. Guest command IDs, parameter ordering
and transport layout are unchanged; guest producer input/output descriptor
conventions remain unverified.


## 25. Bounded program-interface query result (Chunk 76)

The `glGetProgramInterfaceiv` host decoder now extracts its fixed
`GLuint program + GLenum programInterface + GLenum pname` input header
from validated guest payload memory through a typed bounded decoder and
aligned `memcpy`. It uses the shared pname-derived output-size helper with
the exact `GLint` element width, verifies complete output scatter capacity
before host dispatch, allocates zero-initialized result storage and copies
back only the exact scalar result.

This is host-side marshalling only. Guest command IDs, parameter ordering
and transport layout are unchanged; the guest producer input/output
descriptor conventions remain unverified.


## 26. Bounded buffer parameter query results (Chunk 78)

The `glGetBufferParameteriv` and `glGetBufferParameteri64v` host
decoders now extract their fixed target/pname header from validated guest
payload memory through the bounded two-`GLenum` decoder. A shared
fail-closed pname contract accepts only supported scalar buffer parameters,
with the 64-bit path restricted to buffer size, map offset and map length.
The decoders validate exact `GLint`/`GLint64` output width and complete
guest scatter capacity before host dispatch, then use zero-initialized
storage and exact-length copy-back.

DSA named-buffer and target-bound dispatch are preserved. Guest command
IDs, parameter ordering and transport layout are unchanged; guest producer
descriptor conventions remain unverified.


## 27. Bounded vertex attribute value query results (Chunk 79)

The `glGetVertexAttribfv`, `glGetVertexAttribiv`,
`glGetVertexAttribIiv` and `glGetVertexAttribIuiv` decoders now read
the fixed `GLuint index + GLenum pname` header through the bounded
typed payload helper. They use an explicit pname-to-component-count
contract instead of the generic `gl_pname_size()` fallback. Supported
array-state pnames produce one value; `GL_CURRENT_VERTEX_ATTRIB`
produces four values. The pointer pname and unknown values are rejected.

Each handler validates its `GLfloat`, `GLint` or `GLuint` output
capacity and complete guest scatter destination before dispatch, then
uses zero-initialized output storage and exact-length copy-back. Guest
command IDs, argument ordering and transport layout are unchanged; the
guest producer descriptor convention remains unverified.


## 28. Bounded program-name lookup results (Chunk 80)

The `glGetAttribLocation`, `glGetUniformLocation` and
`glGetFragDataLocation` decoders now extract their fixed `GLuint program`
input through a bounded payload helper. The name descriptor is materialized
only after the existing GL C-string validator confirms one NUL-terminated
string within its byte bounds. Direct guest memory and scatter-backed
payloads are supported; unterminated input is rejected and temporary
storage ownership is tracked explicitly.

The three host calls validate complete guest scatter capacity for exactly
one `GLint` result before dispatch and copy back only that scalar result.
Guest command IDs, argument ordering and transport layout are unchanged;
guest producer descriptor conventions remain unverified.


## 29. Bounded program resource scalar query results (Chunk 81)

The `glGetUniformBlockIndex`,
`glGetProgramResourceIndex` and `glGetProgramResourceLocation`
decoders now read their program and optional program-interface headers
from bounded guest payload memory. They share the validated single
NUL-terminated name materializer and reject malformed strings before
host GL dispatch.

Uniform-block and program-resource indexes validate one `GLuint`
result; program-resource locations validate one `GLint` result. Each
path checks the full guest scatter destination and copies back only the
exact scalar width. Guest command IDs, argument ordering and transport
layout remain unchanged; guest producer descriptor conventions remain
unverified.



## 30. Bounded active attribute and uniform name results (Chunk 82)

The `glGetActiveAttrib` and `glGetActiveUniform` handlers now decode
their fixed `GLuint program + GLuint index + GLsizei bufSize` inputs
through the checked guest-payload helper and aligned `memcpy`. They no
longer use a direct guest-pointer/fallback read for these headers.

Before host GL dispatch, each path validates a result extent containing
the fixed `GLsizei length + GLint size + GLenum type` metadata and the
guest-requested name capacity, plus the complete destination scatter
capacity. Host result storage is zero-initialized and allocated only for
the computed required extent. Copy-back excludes unused descriptor tail
bytes. The portable C99 query-output tests cover exact, truncated,
zero-length, negative-capacity and oversized descriptor cases.

The change preserves function IDs, parameter ordering, transport layout
and the unverified status of the guest producer ABI. Android guest and
physical GPU validation remain separate gates.


## 31. Bounded program-resource name output (Chunk 83)

The `glGetProgramResourceName` handler now decodes its fixed
`GLuint program + GLenum programInterface + GLuint index + GLsizei bufSize`
header through the checked guest-payload helper and aligned `memcpy`.
The direct guest-pointer/fallback header read has been removed.

Before host GL dispatch, the handler validates the fixed `GLsizei length`
result prefix plus the guest-requested name capacity and the complete
guest scatter destination. It allocates zero-initialized result storage
for only the exact required extent, then copies back only the metadata
and requested name bytes, excluding unused descriptor tail capacity.

Portable C99 tests cover exact capacity, one-byte truncation,
zero-length names, negative capacities and excess descriptor tail space.
The change preserves guest function IDs, parameter ordering, transport
layout and the unverified status of the matching guest producer ABI.
Android guest and physical GPU validation remain separate gates.


## 32. Bounded program-resource property query output (Chunk 84)

The `glGetProgramResourceiv` decoder retains bounded extraction of its
fixed program/interface/index/property-count/result-capacity header and
checked materialization of the requested `GLenum` property array. The
counted output-size helper calculates the exact result extent as the
`GLsizei length` prefix plus `bufSize` `GLint` values. The complete guest
output descriptor and scatter capacity are still checked before the host
query, while result storage allocation and guest copy-back are limited to
that exact extent rather than the descriptor's unused tail.

Portable C99 tests cover property-array sizing, negative counts, exact and
short result capacities, zero result values, excess descriptor capacity and
multiplication overflow. The guest function ID, parameter ordering,
transport layout and unverified guest producer ABI are unchanged.


## 33. Bounded attached-shader query output (Chunk 85)

The `glGetAttachedShaders` decoder retains bounded extraction of its
`GLuint program + GLsizei maxCount` request header and checked counted
output sizing. Its result extent is exactly the `GLsizei count` prefix
plus `maxCount` `GLuint` shader IDs. The complete guest output descriptor
and scatter capacity are validated before host dispatch, while host result
storage allocation and guest copy-back are limited to that exact extent.

Portable C99 tests cover exact and truncated output capacities, zero
capacity, negative counts, multiplication overflow and excess descriptor
tail capacity. The guest function ID, parameter ordering, transport layout
and unverified guest producer ABI remain unchanged.


## 34. Bounded program-pipeline info-log output (Chunk 86)

The `glGetProgramPipelineInfoLog` decoder retains bounded extraction of
its `GLuint pipeline + GLsizei bufSize` input header and validates the
requested log capacity against the complete guest output descriptor and
scatter destination before host GL dispatch. The result extent is exactly
the `GLsizei length` prefix plus the requested log bytes. Host result
storage allocation and guest copy-back are limited to that extent, excluding
unused descriptor tail capacity.

Portable C99 tests cover exact and truncated capacities, empty logs,
negative capacities, result-size overflow and unused descriptor tails.
The guest function ID, parameter order, transport layout and unverified
guest producer ABI remain unchanged.


## 35. Bounded program and shader info-log outputs (Chunk 87)

The `glGetProgramInfoLog` and `glGetShaderInfoLog` decoders now read
their fixed `GLuint object + GLsizei bufSize` headers from validated
guest payload memory using aligned `memcpy`, replacing direct guest-pointer
and fallback reads. Both validate the nonnegative requested log capacity,
the fixed `GLsizei length` prefix and complete guest output descriptor and
scatter destination before host GL dispatch.

Zero-initialized host result storage is allocated only for the exact
length-prefix-plus-requested-log-byte extent, and guest copy-back excludes
unused descriptor tails. Portable C99 query-output tests cover exact,
truncated, empty, negative-capacity, overflow and excess-tail cases for
both log types. Guest function IDs, parameter ordering and transport
layout remain unchanged; the matching guest producer ABI remains
unverified.


## 36. Bounded program-binary query output (Chunk 88)

The `glGetProgramBinary` decoder retains bounded extraction of its fixed
`GLuint program + GLsizei bufSize` request header and validates the
complete guest output descriptor and scatter capacity against the
`GLsizei length + GLenum binary format + bufSize` result layout before
host dispatch. Host result storage allocation and guest copy-back are
limited to that exact metadata-plus-binary extent, excluding unused
descriptor tail capacity.

Portable C99 tests cover exact and truncated binary capacities, excess
descriptor tails, zero-byte binary payloads and negative capacities.
The guest function ID, parameter ordering, transport layout and
unverified guest producer ABI remain unchanged.


## 37. Bounded shader-source query output (Chunk 89)

The `glGetShaderSource` decoder retains bounded extraction of its fixed
`GLuint shader + GLsizei bufSize` request header and validates the requested
source capacity against the complete guest output descriptor and scatter
destination before host GL dispatch. The result extent is exactly the
`GLsizei length` prefix plus the requested source bytes. Host result storage
allocation and guest copy-back are limited to that extent, excluding unused
descriptor tail capacity.

Portable C99 tests cover exact and truncated source capacities, empty
source, negative capacities, result-size overflow and unused descriptor tails.
The guest function ID, parameter ordering, transport layout and unverified
guest producer ABI remain unchanged.


## 38. Bounded active-uniform-block name output (Chunk 90)

The `glGetActiveUniformBlockName` decoder now reads its fixed
`GLuint program + GLuint uniformBlockIndex + GLsizei bufSize` request
header through the checked guest-payload helper and aligned `memcpy`,
replacing its direct guest-pointer and fallback-buffer path. It validates
the nonnegative requested name capacity, the fixed `GLsizei length`
prefix and the complete guest output descriptor/scatter destination before
host GL dispatch.

Zero-initialized result storage and guest copy-back are limited to the exact
length-prefix-plus-requested-name-capacity extent, excluding unused
descriptor tails. Portable C99 tests cover exact and truncated capacities,
empty names, negative capacities, result-size overflow and excess tails.
The guest function ID, parameter ordering, transport layout and unverified
guest producer ABI remain unchanged.


## 39. Bounded transform-feedback varying output (Chunk 91)

The `glGetTransformFeedbackVarying` decoder now reads its fixed
`GLuint program + GLuint index + GLsizei bufSize` request header through
the checked guest-payload helper and aligned `memcpy`, replacing the direct
guest-pointer and fallback-buffer path. It validates the requested name
capacity against the complete guest output descriptor and scatter destination
before host GL dispatch.

The result extent is exactly the `GLsizei length + GLsizei size + GLenum type`
metadata prefix plus the requested varying-name bytes. Zero-initialized host
result allocation and guest copy-back are limited to this extent, excluding
unused descriptor tails. Portable C99 tests cover exact and truncated
capacities, empty names, negative capacities, result-size overflow and
excess tails. The guest function ID, parameter ordering, transport layout
and unverified guest producer ABI remain unchanged.


## 40. Bounded texture parameter setter payloads (Chunk 144)

The `glTexParameterf` and `glTexParameteri` handlers now obtain their
packed `GLenum target + GLenum pname + scalar value` records through the
bounded guest-payload materializer. The fixed record is validated as 12 bytes,
and its fields are extracted without unaligned pointer casts.

The `glTexParameterfv` and `glTexParameteriv` handlers validate the same
8-byte target/pname prefix, then use the existing host `gl_pname_size(pname)`
rule to calculate the complete typed value-array extent with overflow checks.
Only the required record bytes are materialized. Vector values are copied into
aligned host storage before GL dispatch, so a guest-provided unaligned pointer
is never passed directly to the driver.

The DSA and bind-to-edit paths are preserved, including the existing
`GL_TEXTURE_EXTERNAL_OES` binding and active-texture restore sequence. Function
IDs 216, 217, 290 and 291, parameter order and transport layout are unchanged.
The C99 query-payload contract tests cover unaligned input, scalar and
four-component arrays, exact extents, descriptor tails, truncation, invalid
widths, missing outputs and overflow. Host-only tests do not prove compatibility
with the proprietary guest producer ABI.


## 41. Bounded fixed-point texture parameter setter (Chunk 145)

The `FUNID_glTexParameterx` handler (function ID 362) now reads its packed
`GLenum target + GLenum pname + GLint param` record through the bounded
guest-payload materializer introduced for the scalar texture setters. The
12-byte record is validated before the signed fixed-point value is extracted
with `memcpy`, avoiding unaligned pointer dereferences and whole-descriptor
fallback allocation.

The call remains routed through `d_glTexParameterx_special`; function ID,
parameter order, signed value bits and transport layout are unchanged. C99
contract tests cover an unaligned record, negative fixed-point value
preservation, exact record length, descriptor tail and truncation. The tests
validate only the host-side layout and do not establish proprietary guest ABI
compatibility.


## 42. Bounded shade-model enum input (Chunk 146)

The `FUNID_glShadeModel` handler (function ID 363) now reads its single
32-bit `GLenum mode` through the existing bounded single-`GLuint` payload
decoder. The helper validates the descriptor/scatter capacity, materializes
only the required value when direct guest memory is unavailable, and decodes
through the alignment-safe uint32 header helper. The result is converted to
`GLenum` and passed to the unchanged `d_glShadeModel_special` dispatch.

The operation's function ID, one-value payload width, parameter-count guard
and transport layout are unchanged. C99 checks cover unaligned input,
enum-bit preservation, descriptor tail, truncation and null input. As with
the other host-side contract tests, this does not prove compatibility with
the proprietary guest producer ABI.


## 43. Bounded fixed-point texture environment setter (Chunk 147)

The `FUNID_glTexEnvx` handler (function ID 361) now validates and
materializes its fixed 12-byte `GLenum target + GLenum pname + GLfixed param`
record through the bounded guest-payload path. It reuses the alignment-safe
three-uint header decoder through the generalized
`glv3_get_enum_enum_glint_params` helper, with a width check and
`memcpy` preservation of the signed fixed-point bits.

The existing `d_glTexEnvx_special` dispatch, function ID, parameter ordering
and transport layout remain unchanged. C99 coverage checks unaligned input,
target/pname ordering, negative fixed-point preservation, descriptor tail
capacity, truncation and null input. The related `glTexEnvf` and
`glTexEnvi` handlers remain outside this chunk. Host-side contract tests do
not prove compatibility with the proprietary guest producer ABI.


## 44. Bounded texture environment setter inputs (Chunk 148)

The `FUNID_glTexEnvf` (function ID 359) and `FUNID_glTexEnvi`
(function ID 360) handlers now validate and materialize their fixed
12-byte `GLenum target + GLenum pname + 32-bit value` records through
the bounded guest-payload path and the generalized
`glv3_get_enum_enum_glint_params` decoder.

The float operation first decodes the final 32-bit wire field into a
fixed-width `GLint` bit container, checks that `GLfloat` has the same
width, and uses `memcpy` to preserve the exact floating-point
representation. The integer operation decodes that field as a signed
`GLint`. Both paths avoid unaligned guest-pointer dereferences and
whole-descriptor fallback allocations.

The existing `d_glTexEnvf_special` and `d_glTexEnvi_special`
dispatches, operation IDs, parameter order, payload width and transport
layout remain unchanged. C99 coverage checks unaligned input,
target/pname ordering, exact float-bit preservation, negative signed
integer values, descriptor-tail capacity, truncation and null input.
Host-side contract tests do not prove compatibility with the
proprietary guest producer ABI.


## 45. Bounded fixed-point texture-generation setter (Chunk 149)

The `FUNID_glTexGenxOES` handler (function ID 269) now validates and
materializes its fixed 12-byte `GLenum coord + GLenum pname + GLfixed param`
record through the bounded guest-payload path. It reuses the generalized
`glv3_get_enum_enum_glint_params` decoder, checks that `GLfixed` matches
the 32-bit wire width, and uses `memcpy` to preserve the signed fixed-point
bit pattern without an unaligned dereference.

The existing `glTexGenxOES` dispatch, function ID, parameter order and
transport layout remain unchanged. C99 coverage checks unaligned input,
coord/pname ordering, negative fixed-point preservation, descriptor-tail
capacity, truncation and null input. These host-side checks do not prove
compatibility with the proprietary guest producer ABI.


## 46. Bounded fixed-point texture-generation vector input (Chunk 150)

The `FUNID_glTexGenxvOES` handler (function ID 336) now validates the
packed `GLenum coord + GLenum pname + GLfixed[]` input before dispatch.
The value count is resolved from the texture-generation pname: mode uses
one fixed-point value, while object-plane and eye-plane use four. Unknown
pnames retain the prior one-value fallback so normal GL invalid-enum
handling remains with the host implementation.

The bounded payload materializer verifies the complete prefix and vector
extent against the parameter descriptor and scatter capacity. The handler
then copies the fixed-point values into aligned host storage before calling
the existing `glTexGenxvOES` dispatch, avoiding direct unaligned guest-pointer
reads and whole-descriptor fallback allocations. Function ID, field order,
parameter guard and transport layout remain unchanged.

C99 coverage checks pname sizing, unaligned input, signed value preservation,
descriptor-tail capacity, truncation, null input and overflow. These
host-side tests do not establish compatibility with the proprietary guest
producer ABI.


## 47. Bounded fixed-point texture-environment vector input (Chunk 151)

The `FUNID_glTexEnvxvOES` handler (function ID 334) now validates and
materializes its packed `GLenum target + GLenum pname + GLfixed[]` input
through the existing bounded texture-parameter payload helper. The original
`gl_pname_size(pname)` rule is retained: `GL_TEXTURE_ENV_COLOR` carries
four fixed-point values, while scalar texture-environment pnames carry one.

The handler copies the complete validated vector into aligned host storage
before calling the existing `glTexEnvxvOES` dispatch. This avoids direct
unaligned guest-pointer reads and whole-descriptor fallback allocations.
Function ID, field order, parameter-count guard, dispatch and transport
layout remain unchanged.

C99 coverage checks an unaligned four-value color vector, signed
fixed-point preservation, descriptor-tail capacity, truncation, null input,
overflow and scalar pname payloads. These host-side tests do not prove
compatibility with the proprietary guest producer ABI.


## 48. Bounded fixed-point fog vector input (Chunk 152)

The `FUNID_glFogxvOES` handler (function ID 327) now validates its packed
`GLenum pname + GLfixed[]` payload through a bounded single-enum vector
layout helper. It obtains the value count from the existing
`gl_pname_size(pname)` table, validates the complete vector extent against
descriptor and scatter capacity, then copies the fixed-point values into
aligned host storage before calling the existing `glFogxvOES` dispatch.

The previous direct guest-pointer casts and whole-descriptor fallback
allocation have been removed. Function ID, pname/value ordering, parameter
guard, dispatch and transport layout remain unchanged.

C99 coverage checks an unaligned four-value `GL_FOG_COLOR` record,
signed fixed-point preservation, descriptor-tail capacity, truncation,
null input, multiplication overflow and scalar `GL_FOG_DENSITY` input.
These host-side tests do not prove compatibility with the proprietary
guest producer ABI.


## 49. Bounded fixed-point light-model vector input (Chunk 153)

The `FUNID_glLightModelxvOES` handler (function ID 328) now uses the
bounded single-`GLenum` vector materializer and existing
`gl_pname_size(pname)` sizing rule. It validates the complete packed
`GLenum pname + GLfixed[]` payload against descriptor and scatter capacity,
then copies the vector into aligned host storage before the existing
`glLightModelxvOES` dispatch.

The raw guest-pointer casts and whole-descriptor fallback allocation are
removed. Function ID, pname/value order, parameter guard, dispatch and
transport layout are unchanged. C99 tests cover unaligned four-value ambient
input, signed fixed-point preservation, descriptor tails, truncation, null
input, multiplication overflow and a scalar pname. Host-only checks do not
prove compatibility with the proprietary Android guest producer.


## 50. Bounded fixed-point light vector input (Chunk 154)

The `FUNID_glLightxvOES` handler (function ID 329) now validates its packed
`GLenum light + GLenum pname + GLfixed[]` payload through a generic bounded
two-enum vector materializer. It derives the vector size from the existing
`gl_pname_size(pname)` table, verifies descriptor and scatter capacity, and
copies the fixed-point values into aligned host storage before the existing
`glLightxvOES` dispatch.

The old raw guest-pointer casts and whole-descriptor fallback allocation are
removed. Function ID, light/pname/value ordering, parameter guard, dispatch
and transport layout are unchanged. C99 coverage checks an unaligned
four-value `GL_POSITION` vector, signed fixed-point preservation, descriptor
tails, truncation, null input, overflow, missing outputs, scalar
`GL_SPOT_EXPONENT` and three-value `GL_SPOT_DIRECTION` records.
These host-side checks do not prove compatibility with the proprietary
Android guest producer.


## 51. Bounded fixed-point material vector input (Chunk 155)

The `FUNID_glMaterialxvOES` handler (function ID 331) now validates its
packed `GLenum face + GLenum pname + GLfixed[]` payload through the generic
bounded two-enum vector materializer. It retains the existing
`gl_pname_size(pname)` rule, verifies the complete vector extent against
descriptor and scatter capacity, and copies the fixed-point values into
aligned host storage before the existing `glMaterialxvOES` dispatch.

The previous unaligned guest-pointer casts and whole-descriptor fallback
allocation are removed. Function ID, face/pname/value ordering, parameter
guard, dispatch and transport layout remain unchanged. C99 coverage checks
an unaligned four-value `GL_AMBIENT_AND_DIFFUSE` vector, signed fixed-point
preservation, descriptor tails, truncation, null input, overflow, missing
outputs, scalar `GL_SHININESS` and the shared three-value `GL_SPOT_DIRECTION` sizing entry. The latter checks generic payload extent only; it does not assert that `GL_SPOT_DIRECTION` is valid for the material API.
These host-side checks do not prove compatibility with the proprietary
Android guest producer.


## 52. Bounded fixed-point point-parameter vector input (Chunk 156)

The `FUNID_glPointParameterxvOES` handler (function ID 333) now validates
its packed `GLenum pname + GLfixed[]` payload through the existing bounded
single-enum vector materializer. It retains the existing
`gl_pname_size(pname)` rule, validates the complete vector extent against
descriptor and scatter capacity, and copies the fixed-point values into
aligned host storage before the existing `glPointParameterxvOES` dispatch.

The previous unaligned guest-pointer casts and whole-descriptor fallback
allocation are removed. Function ID, pname/value ordering, parameter guard,
dispatch and transport layout remain unchanged. C99 coverage checks an
unaligned three-value `GL_POINT_DISTANCE_ATTENUATION` vector, signed
fixed-point preservation, descriptor tails, truncation, null input,
overflow, missing outputs and scalar `GL_POINT_SIZE_MIN`. These host-side
checks do not prove compatibility with the proprietary Android guest
producer.


## 53. Bounded fixed-point clip-plane equation input (Chunk 157)

The `FUNID_glClipPlanexOES` handler (function ID 326) now validates the
fixed packed `GLenum plane + GLfixed[4]` input through the bounded
guest-payload materializer. It requires the complete 20-byte record,
uses the existing alignment-safe enum-vector layout validator with an
explicit four-element count, and copies all four signed fixed-point
equation values into aligned host storage before the existing
`glClipPlanexOES` dispatch.

The prior unaligned plane/equation pointer casts and whole-descriptor
fallback allocation are removed. Function ID, plane/equation order,
parameter guard, dispatch and transport layout remain unchanged. C99
coverage checks unaligned input, signed value preservation, descriptor
tails, truncation, null input, overflow and missing outputs. These host-side
checks do not prove compatibility with the proprietary Android guest
producer.


## 54. Bounded fixed-point matrix inputs (Chunk 158)

The `FUNID_glLoadMatrixxOES` (function ID 330) and
`FUNID_glMultMatrixxOES` (function ID 332) handlers now validate their
unprefixed 4x4 matrix payloads as exactly sixteen 32-bit `GLfixed` values.
A shared host helper checks the fixed-width payload extent through the
bounded guest-payload materializer, ignores unused descriptor tail bytes,
and copies all sixteen values into an aligned stack matrix before the
existing OpenGL dispatch.

The old direct guest-pointer casts and whole-descriptor fallback allocations
are removed. Function IDs, parameter guards, payload ordering, dispatch
functions and transport layout remain unchanged. The portable C99 contract
checks unaligned input, all sixteen signed fixed-point values, descriptor
tails, truncation, null input, overflow, invalid element width and missing
size output. These host-side tests do not prove compatibility with the
proprietary Android guest producer ABI.


## 55. Bounded alpha-test fixed-point scalar input (Chunk 159)

The `FUNID_glAlphaFuncxOES` handler (function ID 247) now decodes its
packed 8-byte `GLenum func + GLfixed ref` input using the existing bounded
two-32-bit-value guest-payload path. The fixed-point reference is copied from
its unsigned wire bits into aligned `GLfixed` storage with `memcpy`, so
negative values and all other bit patterns are preserved without an unaligned
host access.

The handler retains its parameter-count guard, function ID, field order,
`glAlphaFuncxOES` dispatch and transport layout. C99 contract coverage
checks unaligned input, field ordering, signed fixed-point bit preservation,
descriptor tails, truncation and null input. These host-side tests do not
prove compatibility with the proprietary Android guest producer ABI.


## 56. Bounded fixed-point clear-color input (Chunk 160)

The `FUNID_glClearColorxOES` handler (function ID 248) now materializes
its unprefixed four-component RGBA payload through the shared bounded
fixed-vector helper. The helper validates the exact number of 32-bit
`GLfixed` elements, checks guest descriptor/scatter capacity and copies
the values into aligned host storage before the existing OpenGL dispatch.

The same helper now serves the 16-element fixed-point matrix handlers from
Chunk 158 and this four-element color operation. Raw guest-pointer casts
and whole-descriptor fallback allocation have been removed from the
clear-color handler. Function ID, parameter-count guard, RGBA order,
dispatch and transport layout remain unchanged. C99 coverage exercises
unaligned input, signed component preservation, descriptor tails,
truncation and null input. Host-side tests do not prove compatibility with
the proprietary Android guest producer ABI.


## 57. Bounded fixed-point clear-depth scalar input (Chunk 161)

The `FUNID_glClearDepthxOES` handler (function ID 249) now reads its
unprefixed 32-bit `GLfixed depth` payload through the shared bounded
fixed-vector materializer with an explicit one-element count. The value is
copied into aligned host storage before the existing `glClearDepthxOES`
dispatch.

The previous direct guest-pointer cast, descriptor-sized fallback allocation
and guest copy into that allocation are removed. Function ID, parameter-count
guard, scalar payload width, dispatch and transport layout remain unchanged.
Portable C99 coverage checks unaligned input, signed fixed-point bit
preservation, descriptor tails, truncation, null input and overflowing
element counts. Host-side tests do not prove compatibility with the
proprietary Android guest producer ABI.


## 58. Bounded fixed-point current-color input (Chunk 162)

The `FUNID_glColor4xOES` handler (function ID 250) now materializes its
unprefixed four-component `GLfixed` payload through the shared bounded
fixed-vector helper. It validates exactly four 32-bit values and copies them
into aligned host storage before the unchanged `glColor4xOES` dispatch.

The previous direct guest-pointer casts, descriptor-sized fallback
allocation and guest copy into that allocation are removed. Function ID,
parameter-count guard, RGBA order, payload width, dispatch and transport
layout remain unchanged. Portable C99 coverage checks unaligned input,
signed component preservation, descriptor tails, truncation and null input.
Host-side tests do not prove compatibility with the proprietary Android
guest producer ABI.


## 59. Bounded fixed-point depth-range input (Chunk 163)

The `FUNID_glDepthRangexOES` handler (function ID 251) now materializes
its unprefixed two-value `GLfixed` payload through the shared bounded
fixed-vector helper with an explicit element count of two. The near and far
values are copied into aligned host storage before the existing
`glDepthRangexOES` dispatch.

The previous direct guest-pointer casts, descriptor-sized fallback
allocation and guest copy into that allocation are removed. Function ID,
parameter-count guard, near/far order, payload width, dispatch and transport
layout remain unchanged. Portable C99 coverage checks unaligned input,
signed fixed-point preservation, near/far ordering, descriptor tails,
truncation and null input. Host-side tests do not prove compatibility with
the proprietary Android guest producer ABI.


## 60. Bounded fixed-point fog parameter input (Chunk 164)

The `FUNID_glFogxOES` handler (function ID 252) now decodes its packed
8-byte input as a 32-bit `GLenum pname` followed by a signed 32-bit
`GLfixed param` through the shared bounded two-word header decoder. The
fixed-point word is copied into aligned `GLfixed` storage with `memcpy`
before the existing `glFogxOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, signed fixed-point preservation,
pname/parameter ordering, descriptor tails, truncation and null input.
Host-side tests do not prove compatibility with the proprietary Android
guest producer ABI.



## 61. Bounded fixed-point frustum input (Chunk 165)

The `FUNID_glFrustumxOES` handler (function ID 253) now validates and
materializes its unprefixed six-value payload through the shared bounded
fixed-vector helper. It copies exactly six 32-bit `GLfixed` values into
aligned stack storage before calling the existing `glFrustumxOES`
dispatch, preserving the left, right, bottom, top, near and far ordering.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, 24-byte
payload width, argument ordering, dispatch and transport layout remain
unchanged. Portable C99 coverage checks unaligned input, all six signed
fixed-point values and their order, unused descriptor tail capacity,
truncation, null input and overflowing element counts. Host-side checks do
not prove compatibility with the proprietary Android guest producer ABI.


## 62. Bounded fixed-point light-model scalar input (Chunk 166)

The `FUNID_glLightModelxOES` handler (function ID 254) now decodes its
packed 8-byte input as a 32-bit `GLenum pname` followed by a signed
32-bit `GLfixed param` through the bounded two-word guest-payload decoder.
The fixed-point value is copied into aligned host storage with `memcpy`
before the unchanged `glLightModelxOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, pname/parameter order, signed
fixed-point preservation, descriptor-tail capacity, truncation, null
input and output clearing on truncation. Host-side tests do not prove
compatibility with the proprietary Android guest producer ABI.


## 63. Bounded fixed-point light scalar input (Chunk 167)

The `FUNID_glLightxOES` handler (function ID 255) now decodes its packed
12-byte input as a 32-bit `GLenum light`, a 32-bit `GLenum pname` and a
signed 32-bit `GLfixed param` through the bounded three-word guest-payload
decoder. The fixed-point value is copied into aligned host storage with
`memcpy` before the unchanged `glLightxOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, light/pname ordering, signed
fixed-point preservation, descriptor-tail capacity, truncation, null
input and output clearing on truncation. Host-side tests do not prove
compatibility with the proprietary Android guest producer ABI.


## 64. Bounded fixed-point line-width input (Chunk 168)

The `FUNID_glLineWidthxOES` handler (function ID 256) now validates and
materializes its unprefixed 4-byte `GLfixed width` payload through the
shared bounded fixed-vector helper with an explicit element count of one.
The value is copied into aligned host storage before the unchanged
`glLineWidthxOES` dispatch.

The previous raw guest-pointer cast and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, payload width,
dispatch and transport layout remain unchanged. Portable C99 coverage
checks unaligned input, signed fixed-point preservation, descriptor-tail
capacity, truncation, null input and overflowing element counts. Host-side
tests do not prove compatibility with the proprietary Android guest
producer ABI.


## 65. Bounded fixed-point material scalar input (Chunk 169)

The `FUNID_glMaterialxOES` handler (function ID 257) now decodes its
packed 12-byte input as a 32-bit `GLenum face`, a 32-bit `GLenum pname`
and a signed 32-bit `GLfixed param` through the bounded three-word
guest-payload decoder. The fixed-point value is copied into aligned host
storage with `memcpy` before the unchanged `glMaterialxOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, face/pname ordering, signed
fixed-point preservation, descriptor-tail capacity, truncation, null
input and output clearing on truncation. Host-side tests do not prove
compatibility with the proprietary Android guest producer ABI.


## 66. Bounded fixed-point multi-texture coordinate input (Chunk 170)

The `FUNID_glMultiTexCoord4xOES` handler (function ID 258) now validates
and materializes its packed 20-byte payload through a bounded decoder:
one 32-bit `GLenum texture` followed by four signed 32-bit `GLfixed`
values in `s`, `t`, `r`, `q` order. The enum prefix is decoded with
`memcpy`, and the coordinate vector is copied into aligned host storage
before the unchanged `glMultiTexCoord4xOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, texture/coordinate ordering, signed
fixed-point preservation, descriptor-tail capacity, truncation, null
input, zero elements and overflowing element counts. Host-side tests do
not prove compatibility with the proprietary Android guest producer ABI.


## 67. Bounded fixed-point normal-vector input (Chunk 171)

The `FUNID_glNormal3xOES` handler (function ID 259) now validates and
materializes its unprefixed 12-byte payload through the shared bounded
fixed-vector materializer. It copies three signed 32-bit `GLfixed`
components into aligned host storage in `nx`, `ny`, `nz` order before
the unchanged `glNormal3xOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, component
order, payload width, dispatch and transport layout remain unchanged.
Portable C99 coverage checks unaligned input, signed fixed-point
preservation, descriptor-tail capacity, truncation, null input, zero
count, invalid element width and overflowing element counts. Host-side
tests do not prove compatibility with the proprietary Android guest
producer ABI.


## 68. Bounded fixed-point orthographic projection input (Chunk 172)

The `FUNID_glOrthoxOES` handler (function ID 260) now validates and
materializes its unprefixed 24-byte payload through the shared bounded
fixed-vector materializer. It copies six signed 32-bit `GLfixed` values
into aligned host storage in `left`, `right`, `bottom`, `top`,
`near`, `far` order before the unchanged `glOrthoxOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, all six values and their order,
signed fixed-point preservation, descriptor-tail capacity, truncation,
null input, zero count, invalid element width and overflowing element
counts. Host-side tests do not prove compatibility with the proprietary
Android guest producer ABI.


## 69. Bounded fixed-point point-size input (Chunk 173)

The `FUNID_glPointSizexOES` handler (function ID 261) now validates and
materializes its unprefixed 4-byte payload through the shared bounded
fixed-vector materializer. It copies one signed 32-bit `GLfixed size`
value into aligned host storage before the unchanged
`glPointSizexOES` dispatch.

The previous raw guest-pointer cast and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, payload
width, dispatch and transport layout remain unchanged. Portable C99
coverage checks unaligned input, signed-value preservation,
descriptor-tail capacity, truncation, null input, zero element count,
invalid element width and overflowing element counts. Host-side tests do
not prove compatibility with the proprietary Android guest producer ABI.


## 70. Bounded fixed-point polygon-offset input (Chunk 174)

The `FUNID_glPolygonOffsetxOES` handler (function ID 262) now validates
and materializes its unprefixed 8-byte payload through the shared bounded
fixed-vector materializer. It copies two signed 32-bit `GLfixed` values
into aligned host storage in `factor`, `units` order before the
unchanged `glPolygonOffsetxOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, both values and their order, signed
fixed-point preservation, descriptor-tail capacity, truncation, null
input, zero count, invalid element width and overflowing element counts.
Host-side tests do not prove compatibility with the proprietary Android
guest producer ABI.


## 71. Bounded fixed-point rotation input (Chunk 175)

The `FUNID_glRotatexOES` handler (function ID 263) now validates and
materializes its unprefixed 16-byte payload through the shared bounded
fixed-vector materializer. It copies four signed 32-bit `GLfixed` values
into aligned host storage in `angle`, `x`, `y`, `z` order before
the unchanged `glRotatexOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, all four values and their order,
signed fixed-point preservation, descriptor-tail capacity, truncation,
null input, zero count, invalid element width and overflowing element
counts. Host-side tests do not prove compatibility with the proprietary
Android guest producer ABI.


## 72. Bounded fixed-point scale input (Chunk 176)

The `FUNID_glScalexOES` handler (function ID 264) now validates and
materializes its unprefixed 12-byte payload through the shared bounded
fixed-vector materializer. It copies three signed 32-bit `GLfixed` values
into aligned host storage in `x`, `y`, `z` order before the unchanged
`glScalexOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, all three values and their order,
signed fixed-point preservation, descriptor-tail capacity, truncation,
null input, zero count, invalid element width and overflowing element
counts. Host-side tests do not prove compatibility with the proprietary
Android guest producer ABI.


## 73. Bounded fixed-point texture-environment scalar input (Chunk 177)

The `FUNID_glTexEnvxOES` handler (function ID 265) now decodes its
unprefixed 12-byte record with the existing bounded three-word header
materializer. The record remains `GLenum target`, `GLenum pname`, and
signed 32-bit `GLfixed param` in that order. The fixed-point bits are
copied into aligned `GLfixed` storage before the unchanged
`glTexEnvxOES` dispatch.

The previous direct guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage includes an unaligned exact record, target/pname ordering,
signed fixed-point preservation, descriptor-tail capacity, truncation,
null input and missing output pointers. Host-side tests do not prove
compatibility with the proprietary Android guest producer ABI.

## 74. Bounded fixed-point translation input (Chunk 178)

The `FUNID_glTranslatexOES` handler (function ID 266) now validates and
materializes its unprefixed 12-byte payload through the shared bounded
fixed-vector materializer. It copies three signed 32-bit `GLfixed` values
into aligned host storage in `x`, `y`, `z` order before the unchanged
`glTranslatexOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, all three values and their order,
signed fixed-point preservation, descriptor-tail capacity, truncation,
null input, zero count, invalid element width and overflowing element
counts. Host-side tests do not prove compatibility with the proprietary
Android guest producer ABI.


## 75. Bounded fixed-point point-parameter scalar input (Chunk 179)

The `FUNID_glPointParameterxOES` handler (function ID 267) now
validates and materializes its unprefixed 8-byte payload through the
existing bounded enum-plus-fixed-vector decoder. The record remains
`GLenum pname` followed by one signed 32-bit `GLfixed param`. The
decoder copies the value into aligned host storage before the unchanged
`glPointParameterxOES` dispatch.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, pname/param order, signed fixed-point
preservation, descriptor-tail capacity, truncation, null input, zero
value count and overflowing value counts. Host-side tests do not prove
compatibility with the proprietary Android guest producer ABI.


## 76. Bounded fixed-point sample-coverage input (Chunk 180)

The `FUNID_glSampleCoveragexOES` handler (function ID 268) now validates
and materializes its fixed 8-byte record through a dedicated bounded
decoder. The record remains a signed 32-bit `GLclampx value` at byte
offset 0 and a `GLboolean invert` byte at offset 4. The remaining three
bytes in the second 32-bit slot are skipped, matching the existing host
decoder's field access exactly.

The previous raw guest-pointer casts and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field offsets,
payload width, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned input, signed fixed-point preservation,
the exact boolean-byte offset, ignored padding/descriptor-tail bytes,
truncation, null input and missing output pointers. Host-side tests do not
prove compatibility with the proprietary Android guest producer ABI.


## 77. Bounded floating-point clear-depth input (Chunk 181)

The `FUNID_glClearDepthfOES` handler (function ID 270) now validates
and materializes its unprefixed 4-byte `GLclampf depth` input through
the existing bounded guest-payload path and single-GLuint header decoder.
It copies the decoded 32-bit wire representation into aligned
`GLclampf` storage with `memcpy`, preserving the floating-point bits
without an unaligned guest-pointer dereference.

The previous raw pointer cast and descriptor-sized fallback allocation
are removed. Function ID, parameter-count guard, payload width, dispatch
and transport layout remain unchanged. Portable C99 coverage checks an
unaligned exact scalar, bit-for-bit float round trip, ignored descriptor
tail, truncation, null input, output clearing and missing output pointer.
These host-side checks do not prove compatibility with the proprietary
Android guest producer ABI.


## 78. Bounded floating-point depth-range input (Chunk 182)

The `FUNID_glDepthRangefOES` handler (function ID 271) now validates
and materializes its unprefixed 8-byte pair of `GLclampf` values
through the existing bounded guest-payload path and two-GLuint header
decoder. It copies the near and far 32-bit wire representations into
aligned host storage with `memcpy`, preserving field order and exact
floating-point bits without unaligned guest-pointer dereferences.

The previous raw pointer casts and descriptor-sized fallback allocation
are removed. Function ID, parameter-count guard, payload width,
near/far order, dispatch and transport layout remain unchanged. Portable
C99 coverage checks unaligned exact input, near/far order, bit-for-bit
round trips, ignored descriptor-tail capacity, truncation, null input,
output clearing and missing output pointers. These host-side checks do
not prove compatibility with the proprietary Android guest producer ABI.


## 79. Bounded floating-point frustum input (Chunk 183)

The `FUNID_glFrustumfOES` handler (function ID 272) now validates and
copies its unprefixed 24-byte vector through the bounded guest-payload
materializer and fixed-width vector layout validator. The six 32-bit
`GLfloat` values are copied into aligned host storage in
`left`, `right`, `bottom`, `top`, `near`, `far` order before the
existing `glFrustumfOES` dispatch.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, payload width,
field order, dispatch and transport layout remain unchanged. Portable C99
coverage checks unaligned exact input, all six bit patterns and their
order, descriptor-tail ignoring, truncation, null input, invalid widths,
zero count, overflow and missing output-size pointers. These host-side
checks do not prove compatibility with the proprietary Android guest
producer ABI.


## 80. Bounded floating-point orthographic projection input (Chunk 184)

The `FUNID_glOrthofOES` handler (function ID 273) now validates and
copies its unprefixed 24-byte vector through the shared bounded
guest-payload materializer and fixed-width vector layout validator.
The six 32-bit `GLfloat` values are copied into aligned host storage in
`left`, `right`, `bottom`, `top`, `near`, `far` order before the
existing `glOrthofOES` dispatch.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, payload width,
field order, dispatch and transport layout remain unchanged. Portable C99
coverage checks unaligned exact input, all six float bit patterns and
their order, descriptor-tail ignoring, truncation, null input, invalid
widths, zero count, overflow and missing required-size output. These
host-side checks do not prove compatibility with the proprietary Android
guest producer ABI.


## 81. Bounded renderbuffer multisample input (Chunk 185)

The `FUNID_glRenderbufferStorageMultisampleEXT` handler (function ID 274)
now validates and materializes its unprefixed 20-byte record through a
bounded guest-payload read and a dedicated C99 decoder. The record remains
`GLenum target`, signed `GLsizei samples`, `GLenum internalformat`,
signed `GLsizei width`, and signed `GLsizei height`, in that order.
The decoder uses `memcpy` for every field, so unaligned guest memory is
not dereferenced through typed pointers.

The previous direct pointer casts and descriptor-sized fallback allocation
are removed. Function ID, parameter-count guard, field order, payload
width, dispatch and transport layout remain unchanged. Portable C99
coverage checks exact unaligned input, signed-value preservation, field
ordering, descriptor-tail ignoring, truncation, null input, output
clearing and missing output pointers. These host-side checks do not prove
compatibility with the proprietary Android guest producer ABI.


## 82. Bounded program-stage input (Chunk 186)

The `FUNID_glUseProgramStages` handler (function ID 275) now validates
and materializes its unprefixed 12-byte record through the bounded
guest-payload path and existing three-word decoder. The fields remain
`GLuint pipeline`, `GLbitfield stages`, and `GLuint program`, in that
order. The stage mask is preserved bit-for-bit; guest pipeline and
program names continue through the existing host-ID translation functions.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, ID translation, GL dispatch and transport layout remain
unchanged. Portable C99 coverage checks exact unaligned input, stage-bit
preservation, descriptor-tail ignoring, truncation, null input, output
clearing and missing output pointers. These host-side checks do not prove
compatibility with the proprietary Android guest producer ABI.


## 83. Bounded active shader program input (Chunk 187)

The `FUNID_glActiveShaderProgram` handler (function ID 276) now
validates and materializes its unprefixed 8-byte record through the
bounded guest-payload path and existing two-word decoder. The fields
remain `GLuint pipeline` followed by `GLuint program`, in that order.
Guest pipeline and program names continue through the original
host-ID translation functions.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, ID translation, GL dispatch and transport layout remain
unchanged. Portable C99 coverage checks exact unaligned input, both full
32-bit values and order, descriptor-tail ignoring, truncation, null input,
output clearing and missing output pointers. These host-side checks do not
prove compatibility with the proprietary Android guest producer ABI.


## 84. Bounded glProgramUniform1i input (Chunk 188)

The `FUNID_glProgramUniform1i` handler (function ID 277) now validates
and materializes its unprefixed 12-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location`, and signed `GLint value`,
in that order. The existing guest-to-host program-name translation and
OpenGL dispatch are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
field preservation, descriptor-tail ignoring, truncation, null input,
output clearing and missing outputs. These host-side checks do not prove
compatibility with the proprietary Android guest producer ABI.


## 85. Bounded glProgramUniform2i input (Chunk 189)

The `FUNID_glProgramUniform2i` handler (function ID 278) now validates
and materializes its unprefixed 16-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location`, signed `GLint value0`,
and signed `GLint value1`, in that order. The existing guest-to-host
program-name translation and OpenGL dispatch are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
field preservation, descriptor-tail ignoring, truncation, null input,
output clearing and each missing output pointer. These host-side tests do
not establish compatibility with the proprietary Android guest producer ABI.


## 86. Bounded glProgramUniform3i input (Chunk 190)

The `FUNID_glProgramUniform3i` handler (function ID 279) now validates
and materializes its unprefixed 20-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location`, and signed `GLint value0`,
`value1` and `value2`, in that order. The existing guest-to-host
program-name translation and OpenGL dispatch are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
field preservation, descriptor-tail ignoring, truncation, null input,
output clearing and each missing output pointer. These host-side tests do
not establish compatibility with the proprietary Android guest producer ABI.


## 87. Bounded glProgramUniform4i input (Chunk 191)

The `FUNID_glProgramUniform4i` handler (function ID 280) now validates
and materializes its unprefixed 24-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location`, and signed `GLint value0`,
`value1`, `value2` and `value3`, in that order. The existing
guest-to-host program-name translation and OpenGL dispatch are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
field preservation, descriptor-tail ignoring, truncation, null input,
output clearing and each missing output pointer. These host-side tests do
not establish compatibility with the proprietary Android guest producer ABI.


## 88. Bounded glProgramUniform1ui input (Chunk 192)

The `FUNID_glProgramUniform1ui` handler (function ID 281) now validates
and materializes its unprefixed 12-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location` and unsigned `GLuint value`,
in that order. The decoder uses `memcpy` for all fields, preserving the
full unsigned value including its high bit. Guest-to-host program-name
translation and the existing OpenGL dispatch are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
location, unsigned high-bit preservation, descriptor-tail ignoring,
truncation, null input, output clearing and each missing output pointer.
These host-side tests do not establish compatibility with the proprietary
Android guest producer ABI.


## 89. Bounded glProgramUniform2ui input (Chunk 193)

The `FUNID_glProgramUniform2ui` handler (function ID 282) now validates
and materializes its unprefixed 16-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location`, and unsigned `GLuint value0`
and `value1`, in that order. The decoder uses `memcpy` for all fields,
preserving each unsigned value's full 32-bit representation, including
high-bit patterns. Guest-to-host program-name translation and the existing
OpenGL dispatch are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
location, unsigned high-bit preservation, descriptor-tail ignoring,
truncation, null input, output clearing and each missing output pointer.
These host-side tests do not establish compatibility with the proprietary
Android guest producer ABI.


## 90. Bounded glProgramUniform3ui input (Chunk 194)

The `FUNID_glProgramUniform3ui` handler (function ID 283) now validates
and materializes its unprefixed 20-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location`, and unsigned `GLuint value0`,
`value1` and `value2`, in that order. The decoder uses `memcpy` for all
fields, preserving every unsigned value's full 32-bit representation.
Guest-to-host program-name translation and the existing OpenGL dispatch
are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
location, unsigned high-bit values, descriptor-tail ignoring, truncation,
null input, output clearing and each missing output pointer. These
host-side tests do not establish compatibility with the proprietary
Android guest producer ABI.


## 91. Bounded glProgramUniform4ui input (Chunk 195)

The `FUNID_glProgramUniform4ui` handler (function ID 284) now validates
and materializes its unprefixed 24-byte record through the bounded
guest-payload path and a dedicated C99 decoder. The fields remain
`GLuint program`, signed `GLint location`, and unsigned `GLuint value0`,
`value1`, `value2` and `value3`, in that order. The decoder uses
`memcpy` for every field, preserving the full 32-bit representation of
all four unsigned values. Guest-to-host program-name translation and the
existing OpenGL dispatch are preserved.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, program-ID translation, GL dispatch and transport layout
remain unchanged. Portable C99 tests cover exact unaligned input, signed
location, unsigned value bit patterns, descriptor-tail ignoring, truncation,
null input, output clearing and each missing output pointer. These
host-side tests do not establish compatibility with the proprietary
Android guest producer ABI.


## 92. Bounded glProgramUniform1f input (Chunk 196)

The `FUNID_glProgramUniform1f` handler (function ID 285) now validates and
materializes its unprefixed 12-byte input record through the bounded
guest-payload path and a dedicated C99 decoder. The record remains
`GLuint program`, signed `GLint location` and one `GLfloat` value. The
decoder copies the final field as its raw 32-bit representation, preserving
all IEEE-754 payload bits without performing floating-point arithmetic during
parsing. The typed wrapper materializes exactly the fixed header, validates
host GL field widths and copies the raw bits into `GLfloat` before dispatch.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, guest-to-host program-ID translation, GL dispatch and
transport layout remain unchanged. Portable C99 tests cover exact unaligned
input, signed location, raw float-bit preservation, descriptor-tail ignoring,
truncation, null input, output clearing and each missing output pointer.
These host-side tests do not establish compatibility with the proprietary
Android guest producer ABI.


## 93. Bounded glProgramUniform2f input (Chunk 197)

The `FUNID_glProgramUniform2f` handler (function ID 286) now validates and
materializes its unprefixed 16-byte input record through the bounded
guest-payload path and a dedicated C99 decoder. The record remains
`GLuint program`, signed `GLint location` and two `GLfloat` values. The
decoder preserves both float fields as raw 32-bit representations until the
typed wrapper copies those bits into the host `GLfloat` outputs.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, guest-to-host program-ID translation, GL dispatch and
transport layout remain unchanged. Portable C99 tests cover exact unaligned
input, signed location, exact bit preservation for both float values,
descriptor-tail ignoring, truncation, null input, output clearing and each
missing output pointer. These host-side tests do not establish compatibility
with the proprietary Android guest producer ABI.


## 94. Bounded glProgramUniform3f input (Chunk 198)

The `FUNID_glProgramUniform3f` handler (function ID 287) now validates and
materializes its unprefixed 20-byte input record through the bounded
guest-payload path and a dedicated C99 decoder. The record remains
`GLuint program`, signed `GLint location` and three `GLfloat` values.
The decoder preserves each float field as a raw 32-bit representation until
the typed wrapper copies those bits into the host `GLfloat` outputs.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, guest-to-host program-ID translation, GL dispatch and
transport layout remain unchanged. Portable C99 tests cover exact unaligned
input, signed location, exact bit preservation for all three float values,
descriptor-tail ignoring, truncation, null input, output clearing and each
missing output pointer. These host-side tests do not establish compatibility
with the proprietary Android guest producer ABI.


## 95. Bounded glProgramUniform4f input (Chunk 199)

The `FUNID_glProgramUniform4f` handler (function ID 288) now validates
and materializes its unprefixed 24-byte input record through the bounded
guest-payload path and a dedicated C99 decoder. The record remains
`GLuint program`, signed `GLint location` and four `GLfloat` values.
The decoder preserves each float field as a raw 32-bit representation until
the typed wrapper copies those bits into the host `GLfloat` outputs.

The previous unaligned typed-pointer reads and descriptor-sized fallback
allocation are removed. Function ID, parameter-count guard, field order,
payload width, guest-to-host program-ID translation, GL dispatch and
transport layout remain unchanged. Portable C99 tests cover exact unaligned
input, signed location, negative zero, a NaN payload, positive and negative
infinity, descriptor-tail ignoring, truncation, null input, output clearing
and each missing output pointer. These host-side tests do not establish
compatibility with the proprietary Android guest producer ABI.


## 96. Bounded glProgramUniform1fv input (Chunk 200)

The `FUNID_glProgramUniform1fv` handler (function ID 345) now validates
its unprefixed counted-float record through a shared C99 layout helper. The
fixed header remains `GLuint program`, signed `GLint location` and signed
`GLsizei count`, followed by exactly `count` raw 32-bit GLfloat values.
The sizing helper reads only the fixed header with `memcpy`, rejects negative
counts and component widths outside one through four, checks prefix-plus-array
size arithmetic and computes required capacity without reading beyond the
header. A second full-record validation checks the actual available bytes.

The runtime first materializes only the fixed header to establish the count,
then materializes only the validated payload extent. It copies the float
bytes into aligned host storage before the existing `glProgramUniform1fv`
dispatch. Descriptor-tail bytes are ignored. Function ID, parameter-count
guard, field order, guest-to-host program-ID translation, GL dispatch and
transport layout remain unchanged.

Portable C99 regression coverage includes unaligned input, signed location,
exact count-derived length, raw float bit patterns, descriptor-tail ignoring,
truncation, negative and zero counts, invalid component widths, null input
and missing outputs. These host-side tests do not establish compatibility
with the proprietary Android guest producer ABI.


## 97. Bounded glProgramUniform2fv input (Chunk 201)

The `FUNID_glProgramUniform2fv` handler (function ID 346) now reuses the
Chunk 200 C99 counted-vector sizing and layout helpers with a component width
of two. Its unprefixed record remains a 12-byte header containing
`GLuint program`, signed `GLint location` and signed `GLsizei count`,
followed by exactly `count * 2 * sizeof(GLfloat)` value bytes.

The runtime validates the fixed header first, computes the exact required
payload length with checked arithmetic, verifies available descriptor
capacity, then materializes only that extent. It copies the raw float bytes
into aligned host storage before calling the existing `glProgramUniform2fv`
dispatch. Descriptor-tail capacity is ignored. Function ID, field order,
parameter-count guard, guest-to-host program translation, GL dispatch and
transport layout remain unchanged.

Portable C99 tests cover unaligned vec2 records, signed location, count and
payload sizing, raw float bit preservation, descriptor tails, truncation,
negative and zero counts, and output clearing. The tests validate the host
implementation only, not the proprietary Android guest producer ABI.


## 98. Bounded glProgramUniform3fv input (Chunk 202)

The `FUNID_glProgramUniform3fv` handler (function ID 347) now reuses the
Chunk 200 C99 counted-vector sizing and layout helpers with a component width
of three. Its unprefixed record remains a 12-byte header containing
`GLuint program`, signed `GLint location` and signed `GLsizei count`,
followed by exactly `count * 3 * sizeof(GLfloat)` value bytes.

The runtime validates the fixed header first, computes the exact required
payload length with checked arithmetic, verifies descriptor capacity, then
materializes only that extent. It copies the raw float bytes into aligned
host storage before the existing `glProgramUniform3fv` dispatch.
Descriptor-tail capacity is ignored. Function ID, field order,
parameter-count guard, guest-to-host program translation, GL dispatch and
transport layout remain unchanged.

Portable C99 tests cover unaligned vec3 records, signed location, count and
payload sizing, raw float bit preservation, descriptor tails, truncation,
negative and zero counts, and output clearing. These tests validate the host
implementation only, not the proprietary Android guest producer ABI.


## 99. Bounded glProgramUniform4fv input (Chunk 203)

The `FUNID_glProgramUniform4fv` handler (function ID 348) now reuses the
Chunk 200 C99 counted-vector sizing and layout helpers with a component width
of four. Its unprefixed record remains a 12-byte header containing
`GLuint program`, signed `GLint location` and signed `GLsizei count`,
followed by exactly `count * 4 * sizeof(GLfloat)` value bytes.

The runtime validates the fixed header first, computes the exact required
payload length with checked arithmetic, verifies descriptor capacity, then
materializes only that extent. It copies the raw float bytes into aligned
host storage before the existing `glProgramUniform4fv` dispatch.
Descriptor-tail capacity is ignored. Function ID, field order,
parameter-count guard, guest-to-host program translation, GL dispatch and
transport layout remain unchanged.

Portable C99 tests cover unaligned vec4 records, signed location, count and
payload sizing, raw float bit preservation, descriptor tails, truncation,
negative and zero counts, and output clearing. These tests validate the host
implementation only, not the proprietary Android guest producer ABI.


## 100. Bounded glProgramUniformMatrix2fv input (Chunk 204)

The `FUNID_glProgramUniformMatrix2fv` handler (function ID 349) now uses a
matrix-specific C99 fixed-header sizing and complete-record validator. The
observed unprefixed header is 16 bytes: `GLuint program`, signed
`GLint location`, signed `GLsizei count`, and a four-byte transpose slot.
The legacy decoder reads `GLboolean transpose` from the first byte of that
slot; the matrix value bytes begin at offset 16 and contain exactly
`count * 4 * sizeof(GLfloat)` bytes.

The runtime first materializes the fixed header, computes the required size
with checked count multiplication, then materializes and validates the exact
record. Matrix float bytes are copied into aligned host storage before
dispatch. Extra descriptor capacity is ignored, negative counts and
truncated payloads are rejected, and the existing program-name translation
and `glProgramUniformMatrix2fv` call remain unchanged.

The C99 contract tests cover unaligned headers and values, signed location,
transpose extraction, representative raw float bit patterns, exact sizing,
descriptor tails, truncation, negative/zero counts and output clearing.
This documents host-side behavior only; it does not establish the
proprietary Android guest producer ABI.


## 101. Bounded glProgramUniformMatrix3fv input (Chunk 205)

The `FUNID_glProgramUniformMatrix3fv` handler (function ID 350) now reuses
the matrix-specific C99 sizing/layout helpers and runtime materializer added
in Chunk 204, with component width nine. The observed unprefixed 16-byte
header remains unchanged: program, signed location, signed count and a
four-byte transpose slot whose first byte is the `GLboolean` transpose
value. Matrix data begins at byte offset 16 and has exactly
`count * 9 * sizeof(GLfloat)` bytes.

The runtime validates the fixed header before computing the required extent,
materializes only the exact full record and copies matrix floats into aligned
host storage before calling the existing `glProgramUniformMatrix3fv`
dispatch. The handler retains its function ID, parameter-count guard,
program-name translation, OpenGL dispatch and transport layout.

The C99 contract tests cover unaligned records, exact nine-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side behavior and does not establish the
proprietary Android guest producer ABI.


## 102. Bounded glProgramUniformMatrix4fv input (Chunk 206)

The `FUNID_glProgramUniformMatrix4fv` handler (function ID 351) now reuses
the matrix-specific C99 sizing/layout helpers and bounded runtime
materializer introduced in Chunk 204, with component width sixteen. The
observed unprefixed header remains 16 bytes: program, signed location, signed
count and a four-byte transpose slot whose first byte holds the `GLboolean`
transpose value. Matrix data begins at byte offset 16 and contains exactly
`count * 16 * sizeof(GLfloat)` bytes.

The runtime validates the header before calculating the counted payload
extent, materializes the exact record and copies matrix floats into aligned
host storage before the existing `glProgramUniformMatrix4fv` dispatch.
Function ID, parameter-count guard, header layout, program-name translation,
GL dispatch and transport remain unchanged.

The C99 contract tests cover unaligned records, exact sixteen-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side validation only and does not establish
the proprietary Android guest producer ABI.


## 103. Bounded glProgramUniformMatrix2x3fv input (Chunk 207)

The `FUNID_glProgramUniformMatrix2x3fv` handler (function ID 352) now
reuses the matrix-specific C99 sizing/layout helpers and bounded runtime
materializer introduced in Chunk 204, with component width six. The
observed unprefixed header remains 16 bytes: program, signed location,
signed count and a four-byte transpose slot whose first byte holds the
`GLboolean` transpose value. Matrix data begins at byte offset 16 and
contains exactly `count * 6 * sizeof(GLfloat)` bytes.

The runtime validates the header before calculating the counted payload
extent, materializes the exact record and copies matrix floats into aligned
host storage before the existing `glProgramUniformMatrix2x3fv` dispatch.
Function ID, parameter-count guard, header layout, program-name translation,
GL dispatch and transport remain unchanged.

The C99 contract tests cover unaligned records, exact six-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side validation only and does not establish
the proprietary Android guest producer ABI.


## 104. Bounded glProgramUniformMatrix3x2fv input (Chunk 208)

The `FUNID_glProgramUniformMatrix3x2fv` handler (function ID 353) now
reuses the matrix-specific C99 sizing/layout helpers and bounded runtime
materializer introduced in Chunk 204, with component width six. The
inspected legacy handler exposes the same host-observed unprefixed 16-byte
header: program, signed location, signed count and a four-byte transpose
slot whose first byte holds the `GLboolean` transpose value. Matrix data
begins at byte offset 16 and contains exactly
`count * 6 * sizeof(GLfloat)` bytes.

The runtime validates the fixed header before calculating the counted
payload extent, materializes the exact record and copies matrix floats into
aligned host storage before the existing
`glProgramUniformMatrix3x2fv` dispatch. Function ID, parameter-count
guard, header layout, program-name translation, GL dispatch and transport
remain unchanged.

The C99 contract tests cover unaligned records, exact six-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side validation only and does not establish
the proprietary Android guest producer ABI.


## 105. Bounded glProgramUniformMatrix2x4fv input (Chunk 209)

The `FUNID_glProgramUniformMatrix2x4fv` handler (function ID 354) now
reuses the matrix-specific C99 sizing/layout helpers and bounded runtime
materializer introduced in Chunk 204, with component width eight. The
inspected legacy handler exposes the same host-observed unprefixed 16-byte
header: program, signed location, signed count and a four-byte transpose
slot whose first byte holds the `GLboolean` transpose value. Matrix data
begins at byte offset 16 and contains exactly
`count * 8 * sizeof(GLfloat)` bytes.

The runtime validates the fixed header before calculating the counted
payload extent, materializes the exact record and copies matrix floats into
aligned host storage before the existing
`glProgramUniformMatrix2x4fv` dispatch. Function ID, parameter-count
guard, header layout, program-name translation, GL dispatch and transport
remain unchanged.

The C99 contract tests cover unaligned records, exact eight-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side validation only and does not establish
the proprietary Android guest producer ABI.


## 106. Bounded glProgramUniformMatrix4x2fv input (Chunk 210)

The `FUNID_glProgramUniformMatrix4x2fv` handler (function ID 355) now
reuses the matrix-specific C99 sizing/layout helpers and bounded runtime
materializer introduced in Chunk 204, with component width eight. The
inspected legacy handler exposes the same host-observed unprefixed 16-byte
header: program, signed location, signed count and a four-byte transpose
slot whose first byte holds the `GLboolean` transpose value. Matrix data
begins at byte offset 16 and contains exactly
`count * 8 * sizeof(GLfloat)` bytes.

The runtime validates the fixed header before calculating the counted
payload extent, materializes the exact record and copies matrix floats into
aligned host storage before the existing
`glProgramUniformMatrix4x2fv` dispatch. Function ID, parameter-count
guard, header layout, program-name translation, GL dispatch and transport
remain unchanged.

The C99 contract tests cover unaligned records, exact eight-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side validation only and does not establish
the proprietary Android guest producer ABI.


## 107. Bounded glProgramUniformMatrix3x4fv input (Chunk 211)

The `FUNID_glProgramUniformMatrix3x4fv` handler (function ID 356) now
reuses the matrix-specific C99 sizing/layout helpers and bounded runtime
materializer introduced in Chunk 204, with component width twelve. The
inspected legacy handler exposes the same host-observed unprefixed 16-byte
header: program, signed location, signed count and a four-byte transpose
slot whose first byte holds the `GLboolean` transpose value. Matrix data
begins at byte offset 16 and contains exactly
`count * 12 * sizeof(GLfloat)` bytes.

The runtime validates the fixed header before calculating the counted
payload extent, materializes the exact record and copies matrix floats into
aligned host storage before the existing
`glProgramUniformMatrix3x4fv` dispatch. Function ID, parameter-count
guard, header layout, program-name translation, GL dispatch and transport
remain unchanged.

The C99 contract tests cover unaligned records, exact twelve-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side validation only and does not establish
the proprietary Android guest producer ABI.


## 108. Bounded glProgramUniformMatrix4x3fv input (Chunk 212)

The `FUNID_glProgramUniformMatrix4x3fv` handler (function ID 357) now
reuses the matrix-specific C99 sizing/layout helpers and bounded runtime
materializer introduced in Chunk 204, with component width twelve. The
inspected legacy handler exposes the same host-observed unprefixed 16-byte
header: program, signed location, signed count and a four-byte transpose
slot whose first byte holds the `GLboolean` transpose value. Matrix data
begins at byte offset 16 and contains exactly
`count * 12 * sizeof(GLfloat)` bytes.

The runtime validates the fixed header before calculating the counted
payload extent, materializes the exact record and copies matrix floats into
aligned host storage before the existing
`glProgramUniformMatrix4x3fv` dispatch. Function ID, parameter-count
guard, header layout, program-name translation, GL dispatch and transport
remain unchanged.

The C99 contract tests cover unaligned records, exact twelve-float sizing,
signed location, transpose extraction, representative raw float bit
patterns, descriptor tail capacity, truncation, negative/zero counts and
output clearing. This is host-side validation only and does not establish
the proprietary Android guest producer ABI.


## 109. Bounded glDrawTexiOES input (Chunk 213)

The `FUNID_glDrawTexiOES` handler (function ID 364) now decodes its
host-observed fixed 36-byte record through the dedicated
`express_gpu_gl_draw_tex_i_payload_layout` C99 helper. The record consists
of five signed 32-bit integer fields (`x`, `y`, `z`, `width` and
`height`) followed by four 32-bit floating-point bit patterns
(`left_x`, `right_x`, `bottom_y` and `top_y`).

The decoder copies all fields with `memcpy`, rejects null or truncated
input, clears output arrays on failure and ignores descriptor tail
capacity. The runtime wrapper validates the expected host type widths,
materializes the required payload through the bounded scatter-gather
guest-payload accessor, reconstructs aligned `GLfloat` values from their
raw bits, and preserves the existing `d_glDrawTexiOES_special` dispatch.

This is host-side protocol validation only. It does not establish the
proprietary Android guest producer ABI or physical GPU/display behavior.


## 110. Bounded glFlushMappedBufferRange input (Chunk 214)

The active Chunk 214 branch hardens
`FUNID_glFlushMappedBufferRange_special` (function ID 370). Inspection of
the legacy host handler showed a fixed 20-byte header: a 32-bit
`GLenum` target followed by 64-bit `GLintptr` offset and 64-bit
`GLsizeiptr` length fields. The legacy implementation used typed pointer
dereferences at byte offsets 0, 4 and 12.

The branch adds a C99 decoder that copies the target and signed range fields
with `memcpy`, rejects null/truncated input, clears outputs on failure and
ignores bytes beyond the fixed record. The translator materializes only the
required header through the bounded guest-payload accessor and rejects
builds where either host pointer-sized GL type is not 64-bit. It preserves
the existing parameter-count guard, second data parameter,
`d_glFlushMappedBufferRange_special` call, function ID and transport.

C99 contract tests exercise unaligned input, exact header sizing, field
order, negative and boundary signed values, trailing descriptor capacity,
truncation, null input and missing outputs. Chunk 214 branch and PR CI are
pending. This host-side inspection does not prove the proprietary Android
guest producer ABI.

## Bounded UnmapBuffer host-header validation (Chunk 215)

The host decoder for `FUNID_glUnmapBuffer_special` (function ID 117)
now materializes only its fixed four-byte target header through the bounded
guest-payload path. The dedicated C99 layout helper copies the 32-bit field
with `memcpy`, so an unaligned descriptor pointer does not cause an
unaligned typed read. Null and truncated payloads are rejected, a supplied
output is cleared on failure, and bytes beyond the fixed header are ignored.

This is a host-side decoder contract only. It does not establish the
proprietary Android guest producer layout, descriptor conventions or runtime
behavior.

## Bounded MapBufferRange write host-header validation (Chunk 216)

The host decoder for `FUNID_glMapBufferRange_write` (function ID 116)
now materializes only its fixed 24-byte header through the bounded
guest-payload path. The C99 layout helper uses `memcpy` for the 32-bit
target, signed 64-bit offset and length, and 32-bit access bitfield. It
rejects null or truncated input and missing outputs, clears supplied
outputs on failure, and ignores bytes beyond the fixed header.

The existing function ID, parameter guard and GL dispatch are unchanged.
This records only the host-side decoder contract; it does not establish the
proprietary Android guest producer layout or runtime behavior.

## Bounded BufferData host-header validation (Chunk 217)

The host decoder for `FUNID_glBufferData_custom` (function ID 371)
now materializes only its fixed 16-byte header through the bounded
guest-payload path. The dedicated C99 layout helper copies the 32-bit
target, signed 64-bit size and 32-bit usage fields with `memcpy`. It
rejects null or truncated input and missing outputs, clears supplied
outputs on failure, and ignores bytes beyond the fixed header.

The independent data parameter, function ID, parameter guard and GL
dispatch are unchanged. This host-side contract does not establish the
proprietary Android guest producer layout or runtime behavior.


### Fixed texture-upload header hardening

The host-side fixed headers for non-buffer-bound texture-upload commands are
decoded separately from their pixel payload parameters. Chunk 223 adds the
alignment-safe C99 decoder for the 36-byte `glTexImage2D_without_bound`
header. It preserves the inspected nine-field order and the existing
second-parameter pixel-data transport. This records host implementation
evidence only, not proof of the proprietary Android guest producer ABI.


### Fixed three-dimensional texture-upload header hardening

Chunk 224 adds an alignment-safe C99 decoder for the host-observed 40-byte
`glTexImage3D_without_bound` input header. Its ten fields retain their
existing order, while the pixel payload remains in the existing separate
parameter. This documents host implementation behavior only and does not
prove the proprietary Android guest producer ABI.


### Fixed two-dimensional texture-subimage header hardening

Chunk 225 adds an alignment-safe C99 decoder for the host-observed 36-byte
`glTexSubImage2D_without_bound` input header. Its nine fields retain their
existing order, while the pixel payload remains in the existing separate
parameter. This documents host implementation behavior only and does not
prove the proprietary Android guest producer ABI.


### Fixed three-dimensional texture-subimage header hardening

Chunk 226 adds an alignment-safe C99 decoder for the host-observed 44-byte
`glTexSubImage3D_without_bound` header. It preserves the inspected order of
target, level, three offsets, three dimensions, format, type and buffer
length; pixel bytes remain in the separate second parameter. This documents
host-side implementation behavior only and does not prove the proprietary
Android guest producer ABI.


### Fixed glPrintf length header hardening (Chunk 227)

Chunk 227 adds bounded decoding of the host-observed four-byte signed
`GLint buf_len` header for `glPrintf`. The output string continues to be
read from the separate second parameter. This records the inspected host
implementation contract and does not establish the proprietary guest ABI.


### Fixed glPrintf length header hardening

Chunk 227 adds alignment-safe decoding of the host-observed four-byte signed
`GLint buf_len` header for `glPrintf`. Before dispatch, the new handler
rejects nonpositive lengths and lengths exceeding the second parameter's
guest allocation size. The output string remains a separate second
parameter. This describes host-side behavior only and does not prove the
proprietary Android guest producer ABI.


### Fixed glBindEGLImage header hardening

Chunk 228 adds alignment-safe decoding of the host-observed 28-byte
`glBindEGLImage` record: 32-bit target, 64-bit image handle, two 32-bit
texture identifiers and a 64-bit EGLContext token. The wrapper explicitly
checks the host pointer width before converting the token. This documents
the inspected host implementation only and does not prove the proprietary
Android guest producer ABI.


### Fixed glGraphicBufferData header and row-bound hardening (Chunk 229)

The inspected host handler decodes a 36-byte record containing a 64-bit EGLContext token, a 64-bit graphic-buffer ID and five signed 32-bit values: width, height, buffer length, row byte length and stride. Pixel data remains in a separate second parameter.

Chunk 229 uses alignment-safe C99 decoding and validates positive dimensions, stride and row pitch before legacy division/modulo operations. It checks mapped extent and padded-row source extent independently, including the final source byte read, against the declared buffer length and actual guest allocation capacity. This records the public host implementation only and does not prove the proprietary guest producer ABI.


### Fixed glReadGraphicBuffer readback bounds (Chunk 230)

The inspected `FUNID_glReadGraphicBuffer` handler uses a fixed 36-byte header: a 64-bit EGLContext token, 64-bit graphic-buffer ID and five signed 32-bit fields (width, height, buffer length, row byte length and stride). The second parameter is a guest output descriptor. The `guest_read()` helper transfers mapped host bytes back into guest memory.

Chunk 230 reuses Chunk 229's alignment-safe decoder and overflow-safe row-extent calculator. It checks both the mapped GL buffer extent and final padded guest output extent against the header length and actual descriptor capacity before the existing readback dispatch. This documents host-side behavior only, not the proprietary guest producer ABI.


### Fixed glGetStaticValues snapshot readback bounds (Chunk 231)

The inspected `FUNID_glGetStaticValues` handler (function ID 385, retaining its operation flag) writes the host-owned `preload_static_context_value` snapshot to the first guest output descriptor. The source allocation is `sizeof(Static_Context_Values) + 512 * 100 + 400` bytes, and `guest_read()` performs the host-to-guest scatter/gather transfer.

Chunk 231 preserves the existing truncation behavior for a guest descriptor shorter than the snapshot, but calculates the exact copy extent with checked size arithmetic and validates descriptor `data_len`, `all_len` and aggregate scatter capacity before the transfer. It also rejects a null snapshot and terminates the switch case explicitly so the call cannot fall through into `glGetProgramData`. The function ID, operation flag, parameter count, snapshot layout and output direction remain unchanged. This describes the inspected host implementation only and does not establish the proprietary guest producer ABI.



### Fixed glGetProgramData header and readback bounds (Chunk 232)

The inspected `FUNID_glGetProgramData` handler (function ID 386, retaining its operation flag) receives an eight-byte first parameter containing a 32-bit guest program ID followed by a signed 32-bit output length. The second parameter is a guest output descriptor. The existing backend maps the guest program ID to a host ID, obtains the saved host-side program metadata and transfers it using `guest_read()`.

Chunk 232 replaces the four-byte-only guard and unaligned typed reads with an alignment-safe fixed-header decoder. It rejects program zero and nonpositive lengths, requires the second descriptor's `data_len` to match the declared output length, and verifies `all_len` and aggregate scatter/gather capacity before dispatch. The existing program-ID translation and saved-program-data lifecycle are retained. This records the public host implementation only and does not prove the proprietary Android guest producer ABI.

### Program metadata snapshot allocation and serialization bounds (Chunk 233)

The inspected `init_program_data()` builder queries active uniform, attribute and uniform-block counts plus the maximum associated name lengths, then serializes a fixed ten-integer header followed by the existing per-uniform, per-attribute and per-block records. The resulting host allocation is stored in `program_data_map` and later consumed by `FUNID_glGetProgramData` (function ID 386).

Chunk 233 checks the GL-reported counts and name capacities before converting them to `size_t`, uses checked aggregate sizing bounded by the existing signed-`int` return contract, uses fallible allocations, and checks each serialized record and NUL-terminated name against the allocated extent. It preserves the existing serialized field order and representation, function IDs and guest parameter contract. Each program-data map entry now owns a `{bytes, length}` snapshot record. `d_glGetProgramData()` validates the requested source read against that saved length before calling `guest_read()`; requests beyond the saved extent are rejected, while shorter reads remain supported. Program deletion and successful readback continue to remove the map entry. The returned extent remains the legacy `min(allocation_bytes, serialized_cursor + 10)`.

This is a hardening of the public host implementation only. It does not establish the unavailable proprietary Android guest producer ABI or end-to-end runtime compatibility.

### Fixed glBindImageTexture input record (Chunk 234)

The inspected `FUNID_glBindImageTexture` handler (function ID 388) consumes one parameter containing a packed 25-byte record: 32-bit unit, 32-bit guest texture ID, signed 32-bit level, one-byte layered flag, signed 32-bit layer, 32-bit access enum and 32-bit format enum. There is no padding before the layer field, which begins at byte offset 13.

Chunk 234 decodes this record using a standalone C99 `memcpy` decoder and validates the host GL field widths before dispatch. It asks the bounded guest-payload helper to materialize only the fixed 25-byte prefix, rather than allocating/copying the entire descriptor. Descriptor tail bytes remain ignored. The function ID, one-parameter contract, field order, texture-ID translation and `glBindImageTexture` dispatch are unchanged.

This is based on the inspected host-side record only; it does not independently establish the unavailable proprietary Android guest producer ABI.

### Fixed glDispatchCompute input header (Chunk 235)

The inspected `FUNID_glDispatchCompute` handler (function ID 393, retaining its one-parameter guard) consumes one fixed 12-byte header containing three consecutive 32-bit `GLuint` workgroup counts in X, Y and Z order.

Chunk 235 decodes the three values through a standalone C99 `memcpy` helper, avoiding unaligned typed pointer reads. The runtime verifies the host `GLuint` width and materializes only the fixed 12-byte prefix through `glv3_get_guest_payload`; additional descriptor capacity is ignored. The function ID, parameter count, field order, unsigned bit patterns and `glDispatchCompute` dispatch remain unchanged.

This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed glDispatchComputeIndirect input offset (Chunk 236)

The inspected `FUNID_glDispatchComputeIndirect` handler (function ID 394, retaining its one-parameter guard) consumes one signed 64-bit `GLintptr` indirect-command offset in an eight-byte first-parameter record.

Chunk 236 decodes the value through a standalone C99 `memcpy` helper and verifies the host `GLintptr` width before conversion. The runtime materializes only the fixed eight-byte prefix through `glv3_get_guest_payload`; extra descriptor capacity is ignored. Negative values and the full signed 64-bit range are preserved for normal OpenGL parameter validation. The function ID, parameter count, offset semantics and `glDispatchComputeIndirect` dispatch remain unchanged.

This documents the public host-side expectation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed glTexBuffer input record (Chunk 237)

The inspected `FUNID_glTexBuffer` handler (function ID 407, retaining its one-parameter guard) consumes one fixed 12-byte record containing three consecutive 32-bit fields in order: `GLenum target`, `GLenum internalformat`, and `GLuint buffer`.

Chunk 237 decodes the record through a standalone C99 `memcpy` helper and verifies the host `GLenum` and `GLuint` widths before conversion. The runtime materializes only the fixed 12-byte prefix through `glv3_get_guest_payload`; additional descriptor capacity is ignored. The function ID, parameter count, field order, guest buffer-ID translation and existing DSA/non-DSA dispatch paths remain unchanged.

This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed glTexBufferRange input record (Chunk 238)

The inspected `FUNID_glTexBufferRange` handler (function ID 408, retaining its one-parameter guard) consumes one packed 28-byte record: 32-bit `GLenum target`, 32-bit `GLenum internalformat`, 32-bit `GLuint buffer`, signed 64-bit `GLintptr offset`, and signed 64-bit `GLsizeiptr size`. The offset and size begin at byte offsets 12 and 20, respectively, with no alignment padding.

Chunk 238 decodes all five fields through a standalone C99 `memcpy` helper and verifies the host GL field widths before conversion. The runtime materializes only the fixed 28-byte prefix through `glv3_get_guest_payload`; additional descriptor capacity is ignored. Signed range values, including negative and boundary values, are preserved for normal OpenGL parameter validation. The function ID, parameter count, field order, guest buffer-ID translation and DSA/non-DSA dispatch remain unchanged.

This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed eglQueueBuffer input record (Chunk 239)

The inspected `FUNID_eglQueueBuffer` handler (function ID 10043, retaining its one-parameter guard) consumes a packed 12-byte record: an unsigned 64-bit graphic-buffer ID at byte offset 0 followed by a signed 32-bit composer flag at byte offset 8.

Chunk 239 decodes both fields through a standalone C99 `memcpy` helper and materializes only the fixed 12-byte prefix after validating the descriptor's declared length, aggregate length and scatter/gather capacity. Additional descriptor capacity is ignored. The existing function ID, parameter count, field order and `d_eglQueueBuffer` dispatch remain unchanged.

This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed eglDestroyImage input record (Chunk 240)

The inspected `FUNID_eglDestroyImage` handler (function ID 10039, retaining its one-parameter guard) consumes a fixed 16-byte record: a 64-bit `EGLDisplay` handle at byte offset 0 followed by a 64-bit `EGLImage` handle at byte offset 8.

Chunk 240 decodes both values through a standalone C99 `memcpy` helper and materializes only the fixed 16-byte prefix after validating the descriptor's declared length, aggregate length and scatter/gather capacity. Before restoring the host handle types, the runtime verifies that `EGLDisplay`, `EGLImage` and `uintptr_t` are all 64-bit. The existing function ID, parameter count, field order and `d_eglDestroyImage` dispatch remain unchanged. The existing backend continues to use the image handle as the graphic-buffer map key.

This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.


### Fixed eglDestroySync input record (Chunk 241)

The inspected `FUNID_eglDestroySync` handler (function ID 10037, retaining its one-parameter guard) consumes a fixed 16-byte record: a 64-bit `EGLDisplay` handle at byte offset 0 followed by a 64-bit `EGLSync` handle at byte offset 8.

Chunk 241 decodes both values through a standalone C99 `memcpy` helper and materializes only the fixed 16-byte prefix after validating the descriptor's declared length, aggregate length and scatter/gather capacity. Before restoring the host handle types, the runtime verifies that `EGLDisplay`, `EGLSync` and `uintptr_t` are all 64-bit. The existing function ID, parameter count, field order and `d_eglDestroySync` dispatch remain unchanged. The backend continues to use the guest sync handle as the key for process-level host-sync bookkeeping, removing that map entry before the existing host sync deletion path.

This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.


### Fixed eglWaitSync input record (Chunk 242)

The inspected `FUNID_eglWaitSync` handler (function ID 10040, retaining its one-parameter guard) consumes a fixed 20-byte record: a 64-bit `EGLDisplay` handle at byte offset 0, a 64-bit `EGLSync` handle at byte offset 8, and a signed 32-bit `EGLint` flags value at byte offset 16.

Chunk 242 decodes all three fields through a standalone C99 `memcpy` helper and materializes only the fixed 20-byte prefix after validating the descriptor's declared length, aggregate length and scatter/gather capacity. Before restoring the host handle types and flags, the runtime verifies that `EGLDisplay`, `EGLSync`, `EGLint` and `uintptr_t` have the expected widths. The existing function ID, parameter count, field order and `d_eglWaitSync` dispatch remain unchanged. The backend continues to resolve the guest sync handle through the existing process-level resource map and issue its normal host GL sync wait.

This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.


### Fixed eglClientWaitSync input/output record (Chunk 243)

The inspected `FUNID_eglClientWaitSync` handler (function ID 10018, retaining its two-parameter guard) consumes a fixed 28-byte input record: a 64-bit `EGLDisplay` handle at byte offset 0, a 64-bit `EGLSync` handle at byte offset 8, signed 32-bit `EGLint` flags at byte offset 16, and a 64-bit `EGLTime` timeout at byte offset 20. The timeout starts at an unaligned byte offset in the packed record.

Chunk 243 decodes all four fields through a standalone C99 `memcpy` helper and materializes only the fixed 28-byte input prefix after validating the input descriptor's declared length, aggregate length and scatter/gather capacity. Before restoring the host types, the runtime verifies the handle, flag, timeout and `uintptr_t` widths.

The second parameter is an output descriptor for a single `EGLint` result. Before calling the backend, the dispatcher validates that its declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity each cover at least `sizeof(EGLint)`. It then writes exactly that four-byte result to the guest descriptor. It does not allocate a temporary buffer sized from the full output descriptor or copy unused output tail bytes.

The existing function ID, parameter count, field order, `d_eglClientWaitSync` dispatch and backend timeout/result mapping remain unchanged. This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.


### Fixed eglGetSyncAttrib input/output record (Chunk 244)

The inspected `FUNID_eglGetSyncAttrib` handler (function ID 10019, retaining its two-parameter guard) consumes a fixed 20-byte input record: a 64-bit `EGLDisplay` handle at byte offset 0, a 64-bit `EGLSync` handle at byte offset 8, and a signed 32-bit `EGLint` attribute at byte offset 16.

The packed output record is `EGLAttrib` followed immediately by `EGLBoolean`. On the supported 64-bit host ABI, the value occupies eight bytes at output offset 0 and the boolean occupies four bytes at output offset 8, for a total of 12 bytes without inter-field padding.

Chunk 244 decodes the input through a standalone C99 `memcpy` helper and materializes only the fixed 20-byte prefix after validating the input descriptor's declared length, aggregate length and scatter/gather capacity. Before restoring host types, the runtime verifies the `EGLDisplay`, `EGLSync`, `EGLint`, `EGLAttrib`, `EGLBoolean` and `uintptr_t` widths.

Before calling the backend, the dispatcher validates that the separate output descriptor's declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity each cover the full 12-byte result. The output encoder packs the value and boolean with `memcpy` into a fixed-size local record, and the dispatcher writes exactly those 12 bytes rather than allocating a temporary buffer sized from the full descriptor or copying unused tail bytes.

The existing function ID, parameter count, field order, `d_eglGetSyncAttrib` backend dispatch, process sync lookup and attribute semantics remain unchanged. This documents the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed eglDestroyContext input record (Chunk 245)

The inspected `FUNID_eglDestroyContext` handler (function ID 10026, retaining its one-parameter guard) consumes a packed 16-byte record: a 64-bit `EGLDisplay` handle at byte offset 0 followed by a 64-bit `EGLContext` handle at byte offset 8.

Chunk 245 decodes both handles through a standalone C99 `memcpy` helper and materializes only the fixed 16-byte prefix after validating the descriptor's declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity. Before restoring the handles, the runtime verifies that `EGLDisplay`, `EGLContext` and `uintptr_t` are all 64-bit.

The existing function ID, parameter count, field order, `d_eglDestroyContext` dispatch and backend context-map removal behavior remain unchanged. This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed eglDestroySurface input record (Chunk 246)

The inspected `FUNID_eglDestroySurface` handler (function ID 10027, retaining its one-parameter guard) consumes a packed 16-byte record: a 64-bit `EGLDisplay` handle at byte offset 0 followed by a 64-bit `EGLSurface` handle at byte offset 8.

Chunk 246 decodes both handles through a standalone C99 `memcpy` helper and materializes only the fixed 16-byte prefix after validating the descriptor's declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity. Before restoring the handles, the runtime verifies that `EGLDisplay`, `EGLSurface` and `uintptr_t` are all 64-bit.

The existing function ID, parameter count, field order and `d_eglDestroySurface` dispatch remain unchanged. Its existing backend behavior is preserved: unknown surfaces return `EGL_FALSE`, current surfaces are marked for deferred destruction, and non-current surfaces are removed from the process surface map. This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed eglTerminate input record (Chunk 247)

The inspected `FUNID_eglTerminate` handler (function ID 10028, retaining its one-parameter guard) consumes a fixed eight-byte record containing one 64-bit `EGLDisplay` handle at byte offset 0.

Chunk 247 decodes the handle through a standalone C99 `memcpy` helper and materializes only the fixed eight-byte prefix after validating the descriptor's declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity. Before restoring the handle, the runtime verifies that `EGLDisplay` and `uintptr_t` are both 64-bit.

The existing function ID, parameter count, field order and `d_eglTerminate` dispatch remain unchanged. This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

### Fixed eglIamComposer input record (Chunk 248)

The inspected `FUNID_eglIamComposer` handler (function ID 10029, retaining its one-parameter guard) consumes a fixed eight-byte record containing one 64-bit `EGLSurface` handle at byte offset 0. The process ID is not part of the payload: the dispatcher obtains it from `call->process_id` and passes it separately to `d_eglIamComposer`.

Chunk 248 decodes the surface handle through a standalone C99 `memcpy` helper and materializes only the fixed eight-byte prefix after validating the descriptor's declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity. Before restoring the handle, the runtime verifies that `EGLSurface` and `uintptr_t` are both 64-bit.

The existing function ID, parameter count, payload field order, process-ID source and `d_eglIamComposer` dispatch remain unchanged. The backend continues to record the composer PID in the static context snapshot and set the selected surface's composer flag. This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.


### Fixed eglGetDisplay input record (Chunk 249)

The inspected `FUNID_eglGetDisplay` handler (function ID 10030, retaining its one-parameter guard) consumes a fixed 16-byte record: an eight-byte `EGLNativeDisplayType` value at byte offset 0 followed by an eight-byte guest `EGLDisplay` handle at byte offset 8.

Chunk 249 decodes both fields through a standalone C99 `memcpy` helper and materializes only the fixed 16-byte prefix after validating the descriptor's declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity. Before restoring the host values, the runtime verifies that `EGLNativeDisplayType`, `EGLDisplay` and `uintptr_t` are all 64-bit.

The existing function ID, parameter count, field order and `d_eglGetDisplay` backend dispatch remain unchanged. This records the inspected public host implementation only and does not establish the unavailable proprietary Android guest producer ABI.

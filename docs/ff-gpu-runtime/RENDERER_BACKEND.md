# Host renderer backend boundary — version 3

**Status:** version-3 context-lifecycle and host-GL-identity interface implemented; the inherited
OpenGL/WGL provider now verifies native make-current/unbind results and binds its startup
identity query to the emulator's main GLFW/WGL context. This is not a Vulkan/Direct3D backend and
does not yet abstract the renderer's resource or presentation model.

## Why this seam is deliberately narrow

The inspected Express path has separate execution roles:

- GL/EGL guest calls execute on worker contexts.
- The context model supports a WGL shared-pbuffer context and an optional
  independent GLFW child-window context.
- Graphic buffers, textures, FBOs and GL sync objects are owned and used by
  the existing decoder/resource implementation.
- A separate GLFW/WGL main-window thread composites graphic buffers and
  calls `glfwSwapBuffers()`.

A generic window or swap function would not abstract those roles. Version 2
extracts native context lifecycle and host identity diagnostics. It leaves GL
command translation and resource bookkeeping on the legacy path.

## Source files

| Path | Responsibility |
| --- | --- |
| `include/express-gpu/express_gpu_backend.h` | Public C99-compatible opaque-handle vtable, context-mode enum and bounded identity record |
| `hw/express-gpu/express_gpu_backend.c` | Backend validation and lifecycle dispatch |
| `hw/express-gpu/express_gpu_backend_gl.c` | Current OpenGL/WGL implementation and bounded host `glGetString` query |
| `include/express-gpu/express_gpu_gl_capabilities.h`, `hw/express-gpu/express_gpu_gl_capabilities.c` | QEMU-independent version parsing and separate ARB/core versus EXT DSA capability evaluation |
| `include/express-gpu/express_gpu_wgl_capabilities.h`, `hw/express-gpu/express_gpu_wgl_capabilities.c` | WGL procedure-sentinel validation and exact extension-token parsing used by runtime bootstrap |
| `include/express-gpu/express_gpu_render_startup.h`, `hw/express-gpu/express_gpu_render_startup.c` | QEMU-independent STOPPED/STARTING/READY/FAILED renderer startup-state transition policy |
| `tools/ff-gpu/protocol-contract/renderer_backend_contract_tests.c` | Mock-backend ABI and dispatch tests |
| `tools/ff-gpu/protocol-contract/gl_capability_contract_tests.c` | Version-token, extension-name and DSA fallback tests |
| `tools/ff-gpu/protocol-contract/wgl_capability_contract_tests.c` | WGL procedure-sentinel and exact extension-token tests |
| `hw/express-gpu/Makefile.objs` | Registers dispatcher and GL implementation |

## Version-3 contract

The public vtable carries ABI version and struct size, a stable backend name,
initialization of the main native window and sync context, context creation
for two context modes, make-current/explicit unbind, context destruction, and
a bounded host identity query. All native handles are opaque `void *` values.
Existing `independ_mode` state is mapped to the typed context-mode enum.

### Context modes

| Mode | Existing implementation | Expected operations |
| --- | --- | --- |
| `EXPRESS_GPU_CONTEXT_SHARED_PBUFFER` | WGL pbuffer + shared WGL context | `egl_createContext`, `egl_makeCurrent`, `egl_destroyContext` |
| `EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW` | Hidden GLFW child window sharing main context | `glfwCreateWindow`, `glfwMakeContextCurrent`, `glfwDestroyWindow` |

The main GLFW window, callbacks/input, independent-window resize/show/hide
policy and `glfwSwapBuffers()` remain in the existing presenter. Version 2 does not abstract those presentation responsibilities.

## Current backend selection

`express_gpu_backend_current()` currently returns the legacy OpenGL/WGL
backend unconditionally. The vtable is an architectural boundary, not a user
selectable backend registry. During initialization the provider verifies that
the main GLFW window, its native WGL context and a non-null current WGL device
context agree. The startup identity query repeats the main-window/current-
context check before calling `glGetString`; it refuses to report identity from
an unrelated or stale worker context. The renderer then emits a labelled
`[FF-GPU] host GL context identity` record containing `GL_VENDOR`,
`GL_RENDERER`, `GL_VERSION` and `GL_SHADING_LANGUAGE_VERSION`. No DXGI LUID is
passed into WGL creation and no adapter selection is performed.

GL strings identify the implementation exposed by the current GL context.
They may represent a vendor driver, translation layer, software renderer or
other implementation; they are not a stable DXGI adapter key and do not prove
which physical GPU or display adapter is active. Correlate them separately
with DXGI inventory and Windows GPU-engine telemetry.

## Host OpenGL capability and DSA fallback contract (Chunk 49)

The legacy renderer now parses the numeric major/minor pair from the host
`GL_VERSION` string rather than assuming one-character version components.
A malformed or unavailable version leaves both optional DSA paths disabled.

The renderer distinguishes two different extension families:

| Capability | Enables | Does not enable |
| --- | --- | --- |
| OpenGL 4.5+ core or exact `GL_ARB_direct_state_access` token | Core-named DSA functions such as `glNamedBufferData`, `glCreateBuffers` and `glTextureSubImage*` | EXT-suffixed texture image-definition functions |
| Exact `GL_EXT_direct_state_access` token and all nine renderer-used GLAD entry points loaded | The four EXT texture image-definition functions plus `glVertexArrayVertexAttribOffsetEXT`, `glVertexArrayVertexAttribIOffsetEXT`, `glVertexArrayVertexAttribDivisorEXT`, `glEnableVertexArrayAttribEXT` and `glDisableVertexArrayAttribEXT` | Core/ARB named-object DSA functions |
| Neither supported path, missing function pointer or unknown version | Existing bind-to-edit OpenGL calls | No optimistic DSA enablement |

The old single DSA bit was incorrect for this call set: the EXT extension has
EXT-suffixed entry points, while the host also uses core/ARB named-object
entry points. The runtime now records these decisions separately as
`DSA_enable` and `DSA_EXT_enable`. The EXT path is enabled only when every
EXT function used by the inherited renderer is loaded; this prevents core
4.5/ARB support alone from entering EXT-only vertex-array calls. The small
legacy draw-texture helper uses its mixed core-plus-EXT fast path only when
both families are available. Attribute pointer operations fall back to
bind-to-edit calls when the EXT family is unavailable, including explicitly
binding the backing array buffer when the upload path used core named-buffer
mapping. All former fixed-version branches in the translation dispatcher now
use the evaluated core/ARB capability so ARB DSA is not accidentally
restricted to OpenGL 4.5+. These flags report entry-point capability only;
they do not identify a GPU, select an adapter, change guest GLES/extension
strings or prove visible rendering.

The parser and token evaluator are QEMU-independent and covered by a C99
contract test, including overflow, malformed strings, prefix/suffix token
near-matches and EXT-only versus ARB-only cases.

## Host GL identity record

The backend returns four bounded, NUL-terminated strings from the verified
main compositor WGL context: `GL_VENDOR`, `GL_RENDERER`, `GL_VERSION` and
`GL_SHADING_LANGUAGE_VERSION`. The shared-pbuffer make-current path now returns
success only when `wglMakeCurrent` succeeds and both `wglGetCurrentContext()`
and `wglGetCurrentDC()` match the requested handles. Explicit unbind similarly
returns success only when WGL reports no current context or DC. These results
are propagated through the backend instead of logging a failure and claiming
success. A query/bind failure is reported explicitly instead of emitting
uninitialised or unrelated identity data. The record does not alter the guest's
synthesized ARM/Mali GLES identity or advertised extensions.

Startup writes the GL identity and HDC-association records directly to
stdout and calls `fflush(stdout)`. This is intentional: the inherited
`express_printf` macro may compile to a no-op when debug logging is disabled,
which would otherwise make the diagnostic impossible to collect from a normal
QEMU process log.

## WGL runtime bootstrap capability contract (Chunk 50)

The runtime validates the main WGL HDC/HGLRC pair before loading optional
procedures. Both inherited WGL extension loaders reject the documented
`wglGetProcAddress` failure sentinels `1`, `2`, `3` and `-1`; the
pbuffer loader also checks `opengl32.dll` exports as a fallback. A non-NULL
result alone is not treated as a callable function.

The bootstrap queries `wglGetExtensionsStringARB` and falls back to
`wglGetExtensionsStringEXT`. Extension names are matched as exact,
case-sensitive, whitespace-delimited tokens. Shared-pbuffer startup requires
an available extension string, either `WGL_ARB_pixel_format` or
`WGL_EXT_pixel_format`, either `WGL_ARB_pbuffer` or
`WGL_EXT_pbuffer`, a valid pixel-format chooser and all four pbuffer
entry points. Missing mandatory capabilities now produce an explicit
initialization failure instead of calling a null/sentinel pointer or
terminating the process with `exit(-1)`.

`WGL_ARB_create_context` plus its loaded function pointer enables
attribute-based context creation. Otherwise the runtime explicitly falls
back to `wglCreateContext` plus `wglShareLists`; the same legacy fallback
is attempted when attribute-based creation fails. Swap control is optional
and is reported only when `WGL_EXT_swap_control` and its function pointer
are both available.

Startup emits a labelled `[FF-GPU] WGL runtime capabilities` record,
including the extension-string source, required extension states, pointer
group completeness, optional fallbacks and startup-ready decision. This is
capability evidence only: it does not identify a GPU, select an adapter or
prove that every driver can create a pbuffer or shared context. The QEMU-independent C99 contract tests cover sentinel rejection and exact
extension-token matching. Chunk 51 extracts the WGL bootstrap policy into
the same platform-independent helper. Extension advertisement is tri-state
(present/absent/unknown), while the required pixel-format chooser and pbuffer
entry-point group are evaluated independently. Startup requires an available
extension string, both mandatory extension families and both mandatory
entry-point groups. The ARB context-attrib and swap-control paths remain
optional and cannot make startup fail. A table-driven C99 matrix covers
missing required extensions, missing required pointers, unavailable
extension strings, malformed capability states and each optional fallback.

## Renderer startup failure handshake (Chunk 52)

The native-window startup handshake uses four explicit states: STOPPED,
STARTING, READY and FAILED. Only STOPPED can begin startup, only STARTING can
publish READY or FAILED, and only READY can return to STOPPED after normal
shutdown. FAILED is terminal for the current emulator process; a startup
failure requires an emulator restart rather than silently retrying a partially
initialized GLFW/WGL stack.

The thread publishes failure when GLFW initialization, native-window creation
or renderer-backend initialization fails. The caller polls only while the
state is STARTING and returns with an explicit diagnostic for every
non-READY terminal result, instead of waiting forever for READY after the
worker has already returned. A partially created sync context and main GLFW
window are released on backend initialization failure. EGL display/config
initialization now completes before the worker thread is launched, so the
worker cannot publish READY against a display object that is still being
initialized. READY is published only after the main context and GL startup
preparation complete.

The transition policy is isolated in a QEMU-independent C99 helper and its
host contract tests exercise legal transitions, rejected late transitions,
terminal failure and normal shutdown. This does not exercise GLFW failure
injection or physical WGL drivers, and it does not establish startup success
on a laptop GPU.

## WGL display/config initialization failure propagation (Chunk 53)

The WGL display bootstrap now returns explicit status from `init_display()`,
`init_wgl_extension()` and `init_configs()`. Display initialization sets
`is_init` only after the extension bootstrap and config enumeration have
completed. The renderer context initializer starts the native-window worker
only after display initialization succeeds; a failure transitions the
independent renderer startup state to FAILED so callers do not wait for a
worker that was never launched.

The dummy-window paths validate module/class registration, native window and
DC acquisition, pixel-format selection/assignment, WGL context creation and
make-current. The extension bootstrap restores the prior WGL context before
deleting its temporary context. Failure paths release acquired DCs/windows,
the temporary GL context and the loaded `opengl32.dll` handle. Config parsing
now frees failed candidates and retains a heap-owned pixel-format descriptor,
rather than storing a pointer to a reused stack variable.

The WGL pixel-format attribute query remains optional for the config
enumeration fallback: simple EGL configs are still synthesized when that
optional query entry point is unavailable. This is not a GPU-selection change
or evidence of physical WGL driver compatibility. CI will compile the Windows
integration, but it does not inject Win32 failures or replace physical
Intel/AMD/NVIDIA WGL and hybrid-display testing.

## EGL config pixel-format ownership (Chunk 54)

Each retained native WGL config owns its own heap copy of the associated
`PIXELFORMATDESCRIPTOR`. The window-independent variants generated for
depth, stencil and sample-count alternatives deep-copy that opaque payload
instead of inheriting the source config's pointer. The display failure cleanup
can therefore free every config and its pixel-format payload exactly once.

The pixel-format payload copy is a small QEMU-independent C99 helper. Its
contract test verifies rejection of null/zero-size inputs, byte-for-byte copy,
distinct storage and source independence. Config-table duplicate detection
also releases the temporary GLib values list on both match and no-match paths.

This is allocation/ownership hardening only. It does not change pixel-format
selection, EGL matching policy, GPU choice or physical WGL compatibility.

## Main WGL HDC adapter association

The provider optionally resolves `D3DKMTOpenAdapterFromHdc` and
`D3DKMTCloseAdapter` from the already loaded `gdi32.dll`. It passes the exact
current HDC of the verified main compositor WGL context to the documented
D3DKMT mapping call, captures the returned adapter LUID and VidPN source ID,
and closes the temporary adapter handle. API absence or mapping failure leaves
the GL identity query valid and records the mapping as unavailable with its
NTSTATUS value when available.

This record is deliberately named `context_dc_adapter`, not `render_adapter`.
The documented API maps an HDC to the adapter and output associated with that
device context. That is useful for correlating the main window's native DC with
DXGI/display topology, but it does not prove which physical GPU's GL execution
engine processed guest draw calls on a hybrid system. The runtime continues to
emit `render_adapter_luid=unresolved`; no adapter is selected or inferred from
the HDC mapping. The LUID is a system-local identifier and should be joined to
DXGI inventory captured during the same host session.

## Explicitly outside version 3

- Adapter enumeration, adapter preference, DXGI LUID selection or render /
  presentation adapter identity.
- Guest EGL display/config/surface creation and surface swap behaviour.
- GL buffers, textures, shaders, programs, renderbuffers, FBOs, queries,
  vertex state and resource-ID mapping.
- EGLImage / graphic-buffer import-export, multisample resolve and readback.
- Fence creation/wait, cross-context/thread or cross-queue synchronization.
- Composition, swapchain/presentation and display topology.
- Capability translation and guest-visible GLES/extension reporting.
- Any change to the direct-express VirtIO transport, guest function IDs or
  guest ABI assumptions.

Those responsibilities must be modelled and tested before another graphics
API can replace the GL implementation. A Vulkan backend cannot be produced by
simply swapping the implementation behind `make_current()`.

## Validation

The C99 contract tests compile the generic dispatcher with a mock backend
and independently test host OpenGL version parsing, exact ARB/EXT extension
matching, WGL extension-token matching, invalid WGL procedure-address
sentinel rejection and DSA fallback selection. The renderer test verifies ABI/version
and vtable-size rejection, callback dispatch for both context modes, NULL-
context unbind, destruction, invalid-mode rejection, make-current and unbind
error propagation, optional HDC-adapter metadata dispatch and host-identity
record/error handling.

Windows CI passed the host contract workflow in [run 47092704524](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092704524): both CTest tests passed, including the ABI-v3 host-identity and HDC-adapter metadata dispatch cases. This validates the generic dispatcher and mock provider only. The full Windows QEMU CI build compiles the changed WGL provider and runtime logging path, but CI does not prove that a physical driver returns an HDC adapter LUID or that it matches the GL render GPU. Physical Intel/AMD/NVIDIA WGL and hybrid display-path tests remain unverified.

## Next engineering steps

1. Repair the inherited MSYS2 build dependencies and run the complete Windows
   QEMU/GL renderer build.
2. Run the host GL identity log on physical laptops, compare internal and
   external display routing, and correlate with DXGI/GPU-engine telemetry.
3. Document surface, graphic-buffer ownership and sync contracts at the
   implementation level before changing those paths.
4. Extend the vtable only when a real consumer and mock/implementation tests
   require a new operation; preserve the C ABI and explicit error semantics.
5. Evaluate translation-layer, Vulkan and Direct3D candidates against the
   actual guest EGL/GLES requirements and buffer/synchronization model.

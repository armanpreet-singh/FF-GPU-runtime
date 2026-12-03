# Host renderer backend boundary — version 1

**Status:** initial context-lifecycle seam implemented; only the inherited
OpenGL/WGL backend is connected. This is not a Vulkan/Direct3D backend and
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

A generic window or swap function would not abstract those roles. Version 1
therefore extracts only initialization and native context lifecycle. It
leaves GL command translation and resource bookkeeping on the legacy path.

## Source files

| Path | Responsibility |
| --- | --- |
| `include/express-gpu/express_gpu_backend.h` | Public C99-compatible opaque-handle vtable and context-mode enum |
| `hw/express-gpu/express_gpu_backend.c` | Backend validation and lifecycle dispatch |
| `hw/express-gpu/express_gpu_backend_gl.c` | Current OpenGL/WGL implementation |
| `tools/ff-gpu/protocol-contract/renderer_backend_contract_tests.c` | Mock-backend ABI and dispatch tests |
| `hw/express-gpu/Makefile.objs` | Registers dispatcher and GL implementation |

## Version-1 contract

The public vtable carries ABI version and struct size, a stable backend name,
initialization of the main native window and sync context, context creation
for two context modes, make-current/explicit unbind, and context destruction.
All native handles are opaque `void *` values. Existing `independ_mode` state
is mapped to the typed context-mode enum at the call site.

### Context modes

| Mode | Existing implementation | Expected operations |
| --- | --- | --- |
| `EXPRESS_GPU_CONTEXT_SHARED_PBUFFER` | WGL pbuffer + shared WGL context | `egl_createContext`, `egl_makeCurrent`, `egl_destroyContext` |
| `EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW` | Hidden GLFW child window sharing main context | `glfwCreateWindow`, `glfwMakeContextCurrent`, `glfwDestroyWindow` |

The main GLFW window, callbacks/input, independent-window resize/show/hide
policy and `glfwSwapBuffers()` remain in the existing presenter. Version 1
does not abstract those presentation responsibilities.

## Current backend selection

`express_gpu_backend_current()` currently returns the legacy OpenGL/WGL
backend unconditionally. The vtable is an architectural boundary, not a user
selectable backend registry. No DXGI LUID is passed into WGL creation, no
actual GPU identity is reported, and standalone Vulkan diagnostics remain
disconnected.

## Explicitly outside version 1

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

The C99 contract test compiles the generic dispatcher with a mock backend.
It verifies ABI/version and vtable-size rejection, callback dispatch for both
context modes, NULL-context unbind, destruction, invalid-mode rejection and
make-current error propagation.

Windows CI passed the standalone contracts in [run 47091289912](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47091289912); both CTest tests passed. It does not compile the entire inherited QEMU/GL renderer or prove a physical device/driver can create, share, switch or destroy WGL contexts. The local machine and physical
Intel/AMD/NVIDIA test matrix remain unverified.

## Next engineering steps

1. Run the new workflow and review the inherited Windows renderer build when
   the toolchain blocker is resolved.
2. Add truthful host GL renderer identity diagnostics after a real context is
   current; distinguish host GL strings from synthesized guest strings.
3. Document surface, graphic-buffer ownership and sync contracts at the
   implementation level before changing those paths.
4. Extend the vtable only when a real consumer and mock/implementation tests
   require a new operation; preserve the C ABI and explicit error semantics.
5. Evaluate translation-layer, Vulkan and Direct3D candidates against the
   actual guest EGL/GLES requirements and buffer/synchronization model.

# Windows WGL capability inventory

## Purpose

The inherited Express renderer uses a default WGL/OpenGL context. This diagnostic creates a separate hidden 1x1 Win32 window and a default WGL context, then reports the GL identity strings and whether the driver's WGL extension list advertises:

- `WGL_NV_gpu_affinity`
- `WGL_AMD_gpu_association`

These are capability flags only. The probe does not enumerate vendor-affinity GPU handles, create a context on a chosen adapter, alter process GPU preferences, or modify the emulator renderer.

## Build and run

From a Visual Studio Developer PowerShell or a shell with CMake and an x64 MSVC toolchain:

```powershell
cmake -S tools/ff-gpu/wgl-capability-probe -B build/ff-gpu-wgl-capability-probe -A x64
cmake --build build/ff-gpu-wgl-capability-probe --config Release
.\build\ff-gpu-wgl-capability-probe\Release\ff-gpu-wgl-capability-probe.exe
.\build\ff-gpu-wgl-capability-probe\Release\ff-gpu-wgl-capability-probe.exe --json
```

The `--self-test` mode tests exact WGL extension-token matching without opening a window.

A JSON report is emitted even when the host cannot create a WGL context; in that case `context_available` is false and `context_error` explains the failed stage. This keeps headless/virtual CI environments distinguishable from a driver that exposes no affinity extensions.

## Interpretation and limitations

- `gl_vendor`, `gl_renderer` and `gl_version` describe the diagnostic's default WGL context. They are useful driver strings, not a stable Windows adapter identifier.
- The report intentionally sets `adapter_selection.applied` to false and `render_adapter_luid` to null. The probe does not prove which DXGI adapter rendered the context.
- When `wgl_extension_string_available` is true, a false NVIDIA/AMD capability flag means the corresponding token was not advertised by this WGL context. When the extension string is unavailable, capability fields are `null` (unknown). Neither result proves whether another API or driver interface can select an adapter.
- An advertised extension is not proof that a particular GPU can be enumerated or successfully selected. A future vendor-specific implementation would need separate enumeration, context creation, rendering and physical-device validation.
- No extension is assumed for Intel. The default WGL path remains available as the inherited fallback.
- This probe does not identify the presentation adapter, infer internal/external display wiring, perform Vulkan matching, or validate guest rendering.

The Windows workflow compiles the utility, runs its extension-parser self-test and validates the JSON contract. Hosted CI does not substitute for physical laptop testing on Intel, AMD and NVIDIA systems.

# Architecture

## 1. Design objective

FF-GPU Runtime is a downstream Windows-hosted Android runtime project. The first engineering objective is not to replace the emulator core; it is to make the inherited graphics and guest-runtime path reproducible and observable, then add isolated project-specific components.

## 2. Inherited baseline

The current repository is based on the Trinity Emulator source tree and reports QEMU version 5.0.50.

| Existing subsystem | Inherited responsibility |
| --- | --- |
| QEMU core | Virtual machine, device model and guest execution |
| WHPX integration | Windows Hypervisor Platform acceleration path |
| `hw/direct-express` | Guest/host data-transfer device and dispatch path |
| `hw/express-gpu` | Host rendering integration and graphics-projection path |
| GLFW / OpenGL / WGL code | Host window and Windows OpenGL context integration |

The inspected Windows rendering implementation creates a GLFW/OpenGL host context and includes WGL-specific context/surface code. The host-side graphics call flow is now mapped in [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md): guest API calls are transported through a custom direct-express VirtIO queue, decoded as EGL/GL operations, rendered into host GL buffers/FBOs and composited by a separate GLFW/WGL thread. An explicit DXGI adapter-selection mechanism has not been identified in this path. The actual adapter used on a hybrid-graphics laptop remains a runtime question, not an assumption.

## 3. Runtime flow

Current inherited flow, at a high level:

```text
Windows host
  ├─ WHPX acceleration
  ├─ Windows display / hybrid-GPU routing
  └─ QEMU host process
       ├─ Android-x86 guest
       ├─ direct-express guest/host transport
       └─ express-gpu host renderer
             └─ GLFW / OpenGL / WGL context
```

The project must instrument the boundary between the host context and the physical GPU. Guest-side Android properties alone cannot prove which physical GPU performed host rendering. The inherited renderer also synthesizes guest-facing GL vendor/renderer strings; those strings must not be treated as physical-host adapter telemetry. See [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md) for the source trace and integration constraints.

## 4. Proposed FF-GPU-specific components

The following is a proposed separation of concerns. These components are **not yet implemented**.

| Proposed area | Responsibility |
| --- | --- |
| `ff-runtime/gpu` | Adapter/renderer diagnostics, capability reporting and GPU-selection experiments |
| `ff-runtime/monitoring` | FPS, frame-time percentiles, CPU/GPU activity, VRAM and thermal/power telemetry |
| `ff-runtime/input` | Host input capture and translation to supported guest input events |
| `ff-runtime/keymapping` | Rebindable keyboard/mouse/controller mappings and coordinate transforms |
| `ff-runtime/config` | Versioned JSON schemas, validation, profiles, import/export and migration |
| `ff-runtime/updater` | Runtime update orchestration, separate from Android application updates |
| `tools/benchmark` | Repeatable benchmark capture, environment metadata and result summaries |
| Desktop editor | Visual mapping editor and runtime controls; UI technology remains an implementation decision |

New components should have narrow interfaces and avoid invasive changes to QEMU core code. Existing QEMU device code remains in C unless an integration decision is documented; any new C++ component must be compatible with the inherited build and linking model.

## 5. GPU-selection and diagnostics strategy

The initial GPU work should establish evidence before changing selection behaviour:

1. At context creation, record `GL_VENDOR`, `GL_RENDERER` and `GL_VERSION`.
2. Record the QEMU executable path, driver version, Windows build, laptop power mode and attached display topology.
3. Correlate the renderer string with Windows Task Manager GPU-engine reporting and NVIDIA telemetry.
4. Compare the internal display path with an external-monitor path while holding workload, resolution, refresh rate and frame cap constant.
5. Only then evaluate Windows high-performance application preferences or more explicit adapter-selection mechanisms.

An application preference cannot override laptop firmware/MUX wiring. A discrete GPU need not show 100% utilization to be correctly selected; workload and CPU limits must be considered.

## 6. Input and configuration strategy

The planned input layer should separate physical input capture from guest event delivery and mapping configuration.

A proposed mapping profile should include:

- Schema version and profile metadata.
- Normalized guest coordinates so layouts are not tied to one window size.
- Key/button bindings and action types such as tap, hold and directional movement.
- Sensitivity and dead-zone settings where relevant.
- Validation, backup and migration behaviour.

Input delivery should use a stable supported device/protocol rather than issuing a shell command for every mouse movement. This is a design objective, not an implemented capability. Any input tool must be assessed against applicable game rules.

## 7. Update and integrity boundaries

The emulator/runtime and Android applications are separate update domains. The runtime updater must not patch or repackage a game APK. Target applications should be obtained and updated through their official distribution channels. No anti-cheat bypass, process injection or game-integrity evasion is in scope.

## 8. Engineering constraints

- Preserve upstream attribution, file headers and component licenses.
- Keep the current baseline buildable before attempting a broad QEMU upgrade.
- Prefer instrumentation and small adapters before invasive renderer rewrites.
- Store benchmark conditions with every result.
- Mark proposed behaviour as planned until code and tests demonstrate it.

## Protocol ABI availability

The host-side call identifier and guest-memory header expectations are documented in [PROTOCOL_CONTRACT.md](PROTOCOL_CONTRACT.md) and extracted to a small standalone header. The official Trinity project website says the guest-side implementation is proprietary and not published in the public source release. Consequently, the guest-side producer ABI remains unverified. The host-contract fixture checks only the host definitions; it is not an end-to-end transport test.


## 9. First renderer backend boundary

A versioned C99 interface now separates the existing host context lifecycle
from the Express EGL/GL decoder. Version 1 covers main-backend initialization,
the shared WGL-pbuffer and independent GLFW-window context modes,
make-current/unbind, and context destruction. The current provider is still
the inherited OpenGL/WGL implementation only.

This boundary does not abstract surfaces, GL resources, graphic-buffer
transfer/import, FBOs, sync, readback, composition or window presentation.
It does not select a DXGI/Vulkan adapter. The direct-express transport and
guest ABI are unchanged. See [RENDERER_BACKEND.md](RENDERER_BACKEND.md).

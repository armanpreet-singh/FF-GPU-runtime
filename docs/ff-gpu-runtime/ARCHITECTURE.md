# Architecture

## 1. Design objective

FF-GPU Runtime is a downstream Windows-hosted Android runtime project. Its GPU objective is vendor-neutral: use a compatible NVIDIA, AMD or Intel laptop GPU as the actual rendering device where the selected graphics backend and host driver support explicit selection. The project must distinguish the render adapter from the display/presentation adapter.

The first engineering objective is not to replace the emulator core. It is to make the inherited graphics and guest-runtime path reproducible and observable, then add isolated project-specific components.

## 2. Inherited baseline

The current repository is based on the Trinity Emulator source tree and reports QEMU version 5.0.50.

| Existing subsystem | Inherited responsibility |
| --- | --- |
| QEMU core | Virtual machine, device model and guest execution |
| WHPX integration | Windows Hypervisor Platform acceleration path |
| `hw/direct-express` | Guest/host data-transfer device and dispatch path |
| `hw/express-gpu` | Host rendering integration and graphics-projection path |
| GLFW / OpenGL / WGL code | Host window and Windows OpenGL context integration |

The inspected Windows rendering implementation creates a GLFW/OpenGL host context and includes WGL-specific context/surface code. A generic, vendor-neutral explicit adapter selector has not yet been established in this path. The runtime must measure the selected adapter before claiming acceleration by any vendor.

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

The proposed multi-adapter flow is:

```text
FF-GPU adapter service
  ├─ enumerate adapters (DXGI / backend APIs)
  ├─ identify vendor, device, LUID and capabilities
  ├─ apply user-selected adapter preference
  └─ validate backend support
       └─ rendering backend (Vulkan / D3D / OpenGL where supported)
            ├─ render on selected adapter
            └─ present or transfer frames to display path
```

This is an architectural target, not implemented functionality.

## 4. Proposed FF-GPU-specific components

The following is a proposed separation of concerns. These components are **not yet implemented**.

| Proposed area | Responsibility |
| --- | --- |
| `ff-runtime/gpu` | Adapter discovery, stable device identifiers, capability reporting, user selection and backend initialization |
| `ff-runtime/monitoring` | FPS, frame-time percentiles, CPU/GPU activity, VRAM and thermal/power telemetry |
| `ff-runtime/input` | Host input capture and translation to supported guest input events |
| `ff-runtime/keymapping` | Rebindable keyboard/mouse/controller mappings and coordinate transforms |
| `ff-runtime/config` | Versioned JSON schemas, validation, profiles, import/export and migration |
| `ff-runtime/updater` | Runtime update orchestration, separate from Android application updates |
| `tools/benchmark` | Repeatable benchmark capture, environment metadata and result summaries |
| Desktop editor | Visual mapping editor and runtime controls; UI technology remains an implementation decision |

New components should have narrow interfaces and avoid invasive changes to QEMU core code. Existing QEMU device code remains in C unless an integration decision is documented; any new C++ component must be compatible with the inherited build and linking model.

## 5. Vendor-neutral GPU discovery and selection

### Discovery

Enumerate available adapters through Windows DXGI and the selected rendering backend. Record at minimum:

- Adapter name, vendor ID, device ID and stable adapter LUID where available.
- Dedicated/shared memory information when exposed by the API.
- Driver version and supported API/features.
- Whether the adapter is integrated, discrete or external where that classification is reliably available.
- Which device was selected for rendering and which adapter owns the presentation surface.

DXGI enumeration alone does not create an OpenGL context on a chosen adapter. Device creation and selection must be implemented by the renderer backend.

### Backend strategy

The existing implementation uses OpenGL/WGL. WGL context selection is associated with the Windows device context and display path, so it must not be advertised as a universal direct-selection mechanism across vendors.

The project will evaluate an explicitly selectable backend such as Vulkan (physical-device enumeration and device creation) or Direct3D (DXGI adapter selection), and determine whether the existing OpenGL path can be safely retained as a fallback. The final backend decision must follow guest graphics compatibility, performance, driver availability and cross-adapter presentation tests—not assumptions about a single vendor.

### Selection policy

- Offer **Auto** and **Prefer this adapter** modes, with an adapter list populated from actual runtime discovery.
- Persist a stable device identifier plus a fallback policy; do not rely only on a GPU marketing name.
- Check required features before device creation.
- If the selected adapter is unavailable or unsupported, report the reason and offer a documented fallback rather than silently claiming it was used.
- Log the actual render device after context/device creation.
- Keep adapter enumeration, device creation, rendering and display presentation as distinct steps.

### Hybrid graphics and physical limits

A laptop may render on a discrete GPU and copy/present through an integrated GPU, or may route an external connector directly to the discrete GPU. Windows graphics preferences, vendor drivers, firmware and a physical MUX influence these paths.

The runtime can request a supported adapter and choose an API/device; it cannot override a hardware MUX, change the laptop's physical display wiring, or guarantee zero-copy presentation across different adapters. Cross-adapter copies can affect performance and must be measured.

The goal is broad support across compatible Intel, AMD and NVIDIA laptop GPUs—not a guarantee that every legacy adapter or driver combination is supported.

## 6. Performance and display-path diagnosis

For each test, record:

- Selected render adapter (vendor/device ID and renderer string).
- Presentation/display adapter where it can be identified.
- Graphics backend and API version.
- Driver and Windows version.
- Internal panel/external display connection and refresh rate.
- Resolution, frame cap, guest scene and host power profile.
- Frame-time percentiles, CPU per-core activity, GPU engine activity and memory use.

A low GPU-utilization reading is not, by itself, proof of a GPU-selection failure. CPU limits, frame caps, synchronization, driver scheduling and workload intensity must also be considered.

## 7. Input and configuration strategy

The planned input layer should separate physical input capture from guest event delivery and mapping configuration.

A proposed mapping profile should include:

- Schema version and profile metadata.
- Normalized guest coordinates so layouts are not tied to one window size.
- Key/button bindings and action types such as tap, hold and directional movement.
- Sensitivity and dead-zone settings where relevant.
- Validation, backup and migration behaviour.

Input delivery should use a stable supported device/protocol rather than issuing a shell command for every mouse movement. This is a design objective, not an implemented capability. Any input tool must be assessed against applicable game rules.

## 8. Update and integrity boundaries

The emulator/runtime and Android applications are separate update domains. The runtime updater must not patch or repackage a game APK. Target applications should be obtained and updated through their official distribution channels. No anti-cheat bypass, process injection or game-integrity evasion is in scope.

## 9. Engineering constraints

- Preserve upstream attribution, file headers and component licenses.
- Keep the current baseline buildable before attempting a broad QEMU upgrade.
- Prefer instrumentation and small adapters before invasive renderer rewrites.
- Store benchmark conditions with every result.
- Mark proposed behaviour as planned until code and tests demonstrate it.

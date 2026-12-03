# Project Status

**Status date:** 2026-12-03  
**Overall state:** source foundation imported; DXGI and Vulkan discovery tools implemented and their Windows CI build/smoke tests passed; DXGI/Vulkan matching utility implemented and its nine-test Windows CI suite passed; renderer integration and physical-device validation remain outstanding.

The target GPU scope is vendor-neutral: compatible NVIDIA, AMD and Intel laptop GPUs, including integrated, discrete and hybrid configurations. No vendor or specific model is currently certified.

## Verified baseline facts

- The repository contains a snapshot of the Trinity Emulator source tree.
- The root VERSION file reports 5.0.50.
- The inherited source includes hw/direct-express and hw/express-gpu.
- The inspected Windows renderer code uses GLFW/OpenGL and has WGL-specific EGL support.
- The current QEMU source path does not yet contain a verified, general-purpose adapter-selection service for NVIDIA, AMD and Intel.

## FF-GPU-specific implementation

| Component | State | Scope / limitation |
| --- | --- | --- |
| DXGI adapter probe | Implemented; Windows CI passed | Enumerates Windows adapters and emits text/JSON; not wired into renderer selection; physical laptop testing pending |
| Vulkan physical-device probe | Implemented; Windows CI passed | Enumerates physical devices and reports properties, queues, heaps and optional LUID; does not create a logical device or render |
| DXGI/Vulkan matcher | Implemented; Windows CI passed (9 tests) | Python standard-library tool matches exact normalized LUIDs and verifies vendor/device IDs; no name/index fallback |
| Runtime adapter preference | Not implemented | Requires a rendering backend that creates a device on the selected adapter |
| Render/presentation adapter diagnostics | Not implemented | Must distinguish actual render device from display routing |

## Workstream status

| Workstream | State | Evidence / next action |
| --- | --- | --- |
| Import source baseline | Complete | Source snapshot and submodule references are present |
| Reproducible Windows QEMU build | Not verified | Legacy MSYS2 package names prevent inherited workflow from reaching QEMU compilation |
| Android guest boot and ADB | Not verified | Boot selected image and capture guest properties |
| DXGI adapter inventory | Implemented | Windows GitHub Actions build and JSON smoke test passed |
| Vulkan physical-device inventory | Implemented | Windows GitHub Actions configure/build/CLI smoke test passed |
| DXGI/Vulkan adapter matching | Implemented; CI passed | Nine synthetic tests passed; next compare physical-device reports from real laptops |
| Explicit adapter/device selection | Not implemented | Requires selected-backend device creation and renderer integration |
| OpenGL/WGL vendor-neutral selection | Not established | Determine constraints of inherited GLFW/WGL path |
| Hybrid render/presentation path | Not implemented | Identify render and display adapters separately |
| Performance telemetry | Not implemented as FF-GPU feature | Define FPS, frame-time, CPU/GPU and VRAM collection |
| Free Fire MAX compatibility | Not verified | Test official install only; record guest API/ABI |
| Keymapping/input editor | Not implemented | Design policy-compliant input path and editor |
| Versioned keymapping profiles | Not implemented | Define JSON schema, validation and migration |
| Independent updater/release packaging | Not implemented | Design after runtime baseline and licensing review |

## Matching policy

- Only valid normalized Windows adapter LUIDs are used as cross-API identity.
- Vendor ID and device ID must also agree.
- Duplicate LUIDs are reported as ambiguous.
- Missing or invalid Vulkan LUIDs remain unmatched.
- Names and enumeration indices are never used as fallback identity.

## Immediate acceptance gates

### Gate 1 — Reproducible baseline

- Clean clone with required submodules initialised.
- Successful Windows x64 QEMU build using a maintained toolchain.
- Android guest reaches stable boot.
- ADB connection works and guest properties are recorded.

### Gate 2 — Multi-vendor adapter discovery and correlation

- DXGI and Vulkan probes build and run on Windows.
- Synthetic tests cover exact matches, missing LUIDs, duplicate LUIDs and vendor/device mismatches.
- Run both probes on physical Intel, AMD and NVIDIA laptops.
- Match by valid LUID and report unavailable/ambiguous identity without guessing.

### Gate 3 — Actual render-device selection

- User can request Auto or a listed compatible adapter.
- Runtime logs confirm actual render device after context/device creation.
- Validate at least one Intel, one AMD and one NVIDIA configuration before claiming multi-vendor support.
- Identify presentation adapter separately where possible.
- Test fallback if a requested adapter cannot initialize.

### Gate 4 — Hybrid display path and guest compatibility

- Compare internal and external displays with fixed workload and power settings.
- Capture frame-time percentiles, CPU/GPU activity, memory, temperature and power where available.
- Record display wiring and MUX limitations.
- Record Android release, SDK/API, ABI and fingerprint.
- Test target applications only through official distribution; do not modify APKs or weaken game-integrity controls.

## Known risks

- The inherited QEMU 5.0.50 baseline and CI dependency names are old.
- OpenGL/WGL does not currently provide a proven generic explicit adapter-selection path in this codebase.
- Vulkan enumeration depends on a loader and a compatible vendor GPU driver/ICD.
- Vulkan LUID properties are optional and depend on physical-device/API support exposed by the driver.
- Vulkan enumeration and LUID matching do not prove successful device creation, rendering or presentation.
- Hybrid routing and cross-adapter copies are laptop/driver dependent.
- Low GPU utilization alone does not prove a GPU-selection failure.
- Android guest version and ABI translation can determine target-app compatibility.
- Third-party input tooling may be restricted by the game publisher.

## Release policy

Do not publish a stable version or multi-vendor compatibility claim until the acceptance gates, physical GPU matrix, licensing review and documented test matrix are complete. There is no validated FF-GPU Runtime release binary.

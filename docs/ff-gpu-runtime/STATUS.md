# Project Status

**Status date:** 2026-12-03  
**Overall state:** source foundation imported; first standalone GPU diagnostic utility implemented; baseline validation and renderer integration remain outstanding.

The target GPU scope is vendor-neutral: compatible NVIDIA, AMD and Intel laptop GPUs, including integrated, discrete and hybrid configurations. No vendor or specific model is currently certified.

## Verified baseline facts

- The repository contains a snapshot of the Trinity Emulator source tree.
- The root `VERSION` file reports `5.0.50`.
- The inherited source includes `hw/direct-express` and `hw/express-gpu`.
- The inspected Windows renderer code uses GLFW/OpenGL and has WGL-specific EGL support.
- The current source path does not yet contain a verified, general-purpose adapter-selection service for NVIDIA, AMD and Intel.
- The repository retains upstream QEMU license documents and a `.gitmodules` file for external components.

## FF-GPU-specific implementation

| Component | State | Scope / limitation |
| --- | --- | --- |
| DXGI adapter probe | Implemented; Windows CI build and JSON smoke test passed | Standalone Windows tool enumerates adapters and emits text/JSON; it is not yet wired into QEMU renderer selection; physical laptop testing remains pending |
| DXGI CI workflow | Passed | GitHub-hosted Windows runner compiled the utility and passed the JSON smoke test ([run](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47076341169)) |
| Vulkan physical-device discovery | Planned | Next implementation chunk |
| Runtime adapter preference | Planned | Requires a rendering backend that can create a device on the selected adapter |
| Render/presentation adapter diagnostics | Planned | Must distinguish actual render device from display routing |

## Workstream status

| Workstream | State | Evidence / next action |
| --- | --- | --- |
| Import source baseline | Complete | Source snapshot and submodule references are present in this repository |
| Project identity and documentation | Initialised | Documentation establishes scope, provenance and planned work |
| Reproducible Windows build | Not verified | Build from a clean clone using the documented MSYS2 environment |
| Android guest boot and ADB | Not verified | Boot the selected image and capture guest properties |
| Multi-vendor adapter inventory | First implementation | Build and run the DXGI probe on Windows with NVIDIA, AMD and Intel systems |
| Explicit adapter/device selection | Not implemented | Evaluate backend-specific device creation; do not equate DXGI enumeration with OpenGL context selection |
| OpenGL/WGL vendor-neutral selection | Not established | Determine constraints of current GLFW/WGL path and safe fallback behaviour |
| Hybrid render/presentation path | Not implemented | Identify render adapter and display adapter separately; measure cross-adapter copies |
| Performance telemetry | Not implemented as an FF-GPU feature | Define collection and reporting for FPS, frame times, CPU/GPU and VRAM |
| Free Fire MAX compatibility | Not verified | Test only an official installation; record guest API/ABI and observed behaviour |
| Keymapping/input editor | Not implemented | Design and test a policy-compliant input path and editor |
| Versioned keymapping profiles | Not implemented | Define a JSON schema, validation and migration policy |
| Independent updater/release packaging | Not implemented | Design only after runtime baseline and licensing review |

## Immediate acceptance gates

### Gate 1 — Reproducible baseline

- Clean clone with all required submodules initialised.
- Successful Windows x64 build using the documented toolchain.
- Android guest reaches a stable boot state.
- ADB connection works and guest properties are recorded.

### Gate 2 — Multi-vendor GPU discovery

- [x] Build and smoke-test the DXGI adapter probe on a GitHub-hosted Windows runner.
- [ ] Run the probe on physical Intel, AMD and NVIDIA laptop systems.
- Enumerate Intel, AMD and NVIDIA adapters exposed by the host.
- Record vendor/device IDs, adapter LUID where available, driver and supported API features.
- Show which adapters can create a device in the selected backend.
- Report unsupported devices clearly; do not infer compatibility from a display name.

### Gate 3 — Actual render-device selection

- User can request Auto or a listed compatible adapter.
- Runtime logs confirm the actual render device after context/device creation.
- Validate at least one Intel, one AMD and one NVIDIA configuration before claiming multi-vendor support.
- Identify display/presentation adapter separately where possible.
- Test fallback behaviour if a requested adapter disappears or cannot initialize.

### Gate 4 — Hybrid display-path comparison

- Internal-panel and external-monitor tests use the same guest image, scene, resolution, refresh rate, frame cap and power profile.
- Capture frame-time percentiles, CPU per-core activity, GPU engine activity, VRAM, temperature and power where available.
- Record whether the external output is physically routed to the dGPU; do not infer this from the connector label alone.
- Document copy/presentation behaviour when rendering and display are on different adapters.

### Gate 5 — Guest/application compatibility

- Record Android release, SDK/API level, ABI list and build fingerprint.
- Use only the official application distribution path.
- Record installation, launch, login and gameplay outcomes separately.
- Stop and document incompatibilities rather than modifying the APK or weakening game-integrity controls.

## Known risks

- The inherited QEMU 5.0.50 baseline is old and may require compatibility work with current host toolchains.
- The inherited Trinity/QEMU Windows CI workflow currently fails during MSYS2 setup because several legacy package names cannot be resolved; its QEMU build stage was not reached. This is separate from the passing DXGI utility workflow and needs a dedicated build-system maintenance task.
- OpenGL/WGL does not currently provide a proven generic explicit adapter-selection path in this codebase.
- Vulkan/Direct3D backends may have different feature support and performance across GPUs and drivers.
- Windows hybrid-graphics routing and laptop MUX wiring are platform dependent.
- Cross-adapter rendering/presentation may require copies and reduce performance.
- A low GPU-utilization reading is not, by itself, proof of a GPU-selection failure; CPU limits, frame caps, synchronization and workload intensity must also be ruled out.
- Android guest version and ABI translation can determine whether a target application installs or runs.
- Third-party input tooling may be restricted by the game publisher even when it does not modify the APK.

## Release policy

Do not publish a stable version or multi-vendor compatibility claim until the acceptance gates, licensing review and documented test matrix are complete. At this stage, there is no validated FF-GPU Runtime release binary.

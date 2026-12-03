# Project Status

**Status date:** 2026-12-03  
**Overall state:** source foundation imported; baseline validation and FF-GPU-specific implementation remain outstanding.

This page distinguishes verified repository facts from work that is planned or still needs testing. A source file being present in the imported tree does not mean the corresponding FF-GPU Runtime feature has been implemented.

## Verified baseline facts

- The repository contains a snapshot of the Trinity Emulator source tree.
- The root `VERSION` file reports `5.0.50`.
- The inherited source includes `hw/direct-express` and `hw/express-gpu`.
- The inspected Windows renderer code uses GLFW/OpenGL and has WGL-specific EGL support.
- The repository retains upstream QEMU license documents and a `.gitmodules` file for external components.

## Workstream status

| Workstream | State | Evidence / next action |
| --- | --- | --- |
| Import source baseline | Complete | Source snapshot and submodule references are present in this repository |
| Project identity and documentation | Initialised | This documentation set establishes scope, provenance and planned work |
| Reproducible Windows build | Not verified | Build from a clean clone using the documented MSYS2 environment |
| Android guest boot and ADB | Not verified | Boot the selected image and capture guest properties |
| Host GPU identification | Not implemented | Log GL_VENDOR, GL_RENDERER and GL_VERSION; correlate with Windows GPU engine activity |
| Hybrid-graphics comparison | Not run | Compare internal display and HDMI-connected display under controlled conditions |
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

### Gate 2 — GPU path is observable

- Host logs identify OpenGL vendor, renderer and version.
- The selected adapter is corroborated against Windows/NVIDIA process-level GPU telemetry.
- No claim of RTX 4050 acceleration is made until the renderer and adapter evidence agree.

### Gate 3 — Display-routing comparison

- Internal-panel and external-monitor tests use the same guest image, scene, resolution, refresh rate, frame cap and power profile.
- Capture frame-time percentiles, CPU per-core activity, GPU engine activity, VRAM, temperature and power where available.
- Record whether the external display is physically routed to the dGPU; do not infer this from the connector label alone.

### Gate 4 — Guest/application compatibility

- Record Android release, SDK/API level, ABI list and build fingerprint.
- Use only the official application distribution path.
- Record installation, launch, login and gameplay outcomes separately.
- Stop and document incompatibilities rather than modifying the APK or weakening game-integrity controls.

## Known risks

- The inherited QEMU 5.0.50 baseline is old and may require compatibility work with current host toolchains.
- Windows hybrid-graphics routing is platform and laptop-design dependent.
- A low GPU-utilization reading is not, by itself, proof of a GPU-selection failure; CPU limits, frame caps, synchronization and workload intensity must also be ruled out.
- Android guest version and ABI translation can determine whether a target application installs or runs.
- Third-party input tooling may be restricted by the game publisher even when it does not modify the APK.

## Release policy

Do not publish a stable version or performance claim until the baseline gates, licensing review and documented test matrix are complete. At this stage, there is no validated FF-GPU Runtime release binary.

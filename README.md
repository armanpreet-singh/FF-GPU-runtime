# FF-GPU Runtime

[![DXGI adapter probe CI](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-adapter-probe.yml/badge.svg)](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-adapter-probe.yml)

**A Windows-focused Android runtime engineering project for vendor-neutral laptop GPU discovery, explicit rendering-device selection, input tooling and reproducible performance analysis.**

FF-GPU Runtime is a downstream project built on the **Trinity Emulator / QEMU** source tree. Its goal is to develop a configurable and observable Android runtime that can use a compatible GPU available in a laptop—not just one NVIDIA model. The intended GPU scope includes NVIDIA GeForce, AMD Radeon and Intel graphics, including integrated, discrete and hybrid laptop configurations where the required APIs and drivers are available.

> **Development status:** the upstream source snapshot has been imported and the first standalone DXGI adapter-inventory utility has been added. Runtime GPU selection, Vulkan device discovery, renderer integration and target-device compatibility have not yet been implemented or validated. This repository is not currently a ready-to-use emulator release.

## Project goals

- **Vendor-neutral GPU support:** detect compatible NVIDIA, AMD and Intel adapters and expose their capabilities.
- **Explicit rendering-device selection:** select a compatible adapter through a backend that supports explicit device selection, rather than assuming the display-connected GPU is the desired renderer.
- **Hybrid-graphics awareness:** distinguish the GPU doing the rendering from the GPU driving/presenting to a display; document when Windows, driver policy or laptop MUX wiring controls the path.
- **Performance observability:** collect frame-time distributions, FPS, CPU/GPU activity, VRAM, temperature and power data where the host exposes them.
- **Input configuration:** develop a configurable mapping layer for keyboard, mouse and supported controllers, with editable, versioned profiles.
- **Android guest validation:** establish a reproducible guest boot, ADB and application-compatibility baseline before making performance claims.
- **Maintainable downstream development:** isolate project-specific work from the inherited emulator core and document changes so upstream updates can be evaluated deliberately.

## GPU compatibility direction

The target is **any compatible laptop GPU**, not a particular SKU.

| GPU class | Intended scope | Current status |
| --- | --- | --- |
| NVIDIA GeForce integrated/discrete laptop graphics | Adapter discovery and supported rendering backend | Not yet validated |
| AMD Radeon integrated graphics / APU | Adapter discovery and supported rendering backend | Not yet validated |
| AMD Radeon discrete laptop graphics | Adapter discovery and supported rendering backend | Not yet validated |
| Intel integrated graphics | Adapter discovery and supported rendering backend | Not yet validated |
| Hybrid iGPU + dGPU systems | Select render adapter where supported and handle presentation/copy paths | Not yet implemented |
| External GPUs | Consider where the host OS, connection and driver stack expose a usable adapter | Not yet validated |

“Direct GPU selection” means the runtime explicitly identifies and creates a rendering device on a selected compatible adapter when the chosen graphics API permits it. It does **not** mean bypassing Windows, replacing a hardware MUX, or forcing a GPU that the firmware, driver or graphics API cannot expose. GPU rendering and display presentation may occur on different adapters.

## First implementation: DXGI adapter probe

A standalone Windows diagnostic utility is available at [`tools/ff-gpu/adapter-probe`](tools/ff-gpu/adapter-probe/README.md). It enumerates adapters through DXGI and reports vendor/device IDs, adapter LUIDs, memory figures and attached desktop outputs. It supports readable text and versioned JSON output.

This is an inventory tool only. It does not create a rendering device, select QEMU's GPU or prove which adapter the inherited OpenGL renderer uses. Its Windows GitHub Actions build and JSON smoke test have passed on a GitHub-hosted Windows runner. Physical-device validation across Intel, AMD and NVIDIA laptops is still pending.

## Current baseline

| Area | Current state |
| --- | --- |
| Source foundation | Trinity Emulator source snapshot imported |
| Emulator core | QEMU-derived baseline; repository VERSION is 5.0.50 |
| Existing graphics path | Inherited Express GPU / OpenGL implementation |
| Windows acceleration target | WHPX |
| GPU vendor scope | NVIDIA, AMD and Intel compatible laptop adapters |
| DXGI adapter inventory | Standalone utility implemented; Windows CI build and JSON smoke test passed; physical-device matrix pending |
| Vulkan device discovery | Planned next implementation chunk |
| Explicit runtime adapter selection | Not implemented |
| Android guest | Android-x86 lineage inherited from upstream; exact image/API baseline still to be pinned |
| Free Fire MAX compatibility | Not yet verified |
| FF-GPU-specific runtime modules | In progress; most planned modules are not yet implemented |
| Release binaries | No FF-GPU Runtime release published |

See [Project status](docs/ff-gpu-runtime/STATUS.md), [Architecture](docs/ff-gpu-runtime/ARCHITECTURE.md), [GPU backend design](docs/ff-gpu-runtime/GPU_BACKENDS.md) and [Roadmap](docs/ff-gpu-runtime/ROADMAP.md).

## Architecture at a glance

The current source tree inherits two important Trinity components:

- `hw/direct-express` — guest/host data-transfer path.
- `hw/express-gpu` — host-side graphics projection and rendering integration.

The inherited Windows renderer path includes GLFW/OpenGL and WGL code. The actual adapter used by this context must be measured. The project will not assume that a laptop's discrete GPU is rendering merely because it is installed, nor that the display-connected iGPU must perform all rendering.

## Build and development

The inherited Windows build workflow uses **MSYS2 MinGW x64** and the QEMU-era configure/Make build system. Start with [Windows baseline build notes](docs/ff-gpu-runtime/BUILDING_WINDOWS.md).

The standalone DXGI probe has its own CMake build instructions in [the tool README](tools/ff-gpu/adapter-probe/README.md).

The implementation sequence is:

1. Reproduce a clean source build and Android guest boot.
2. Build and test DXGI adapter inventory.
3. Add Vulkan physical-device discovery and correlate it with DXGI adapter identities.
4. Implement explicit renderer-device selection through a suitable backend.
5. Compare hybrid-display routing under controlled conditions.
6. Establish Android guest and application compatibility.
7. Implement input/configuration and monitoring components incrementally.

## Scope and integrity

- The target Android application, including Free Fire MAX, must be installed and updated through its official distribution channel.
- This project does not patch application APKs, bypass anti-cheat, spoof game-integrity signals, or provide mechanisms to evade game restrictions.
- Any external input-mapping feature must be evaluated against the game publisher's rules before use.
- FF-GPU Runtime is an independent downstream engineering project. It is **not affiliated with or endorsed by Garena, NVIDIA, AMD, Intel, Microsoft, QEMU or the Trinity authors**.

## Upstream foundation and licensing

This repository contains substantial inherited code. It is not a clean-room implementation, and the initial snapshot commit does not imply authorship of the imported source.

The source foundation is [Trinity Emulator](https://github.com/TrinityEmulator/TrinityEmulator), the project described in *Trinity: High-Performance Mobile Emulation through Graphics Projection* (OSDI 2022). Original source headers, copyright statements, license files and third-party submodule notices must be preserved.

The repository includes QEMU licensing documents and components with their own licensing terms. Do not assume every file or submodule has identical terms; review the relevant file headers and notices before redistributing binaries or modified source. See [Upstream and licensing notes](docs/ff-gpu-runtime/UPSTREAM.md).

## Development workflow

Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a change. Project-specific work should be small, testable and clearly separated from bulk changes to inherited QEMU code. Benchmarks must include GPU vendor/model, driver, API/backend, guest, display topology and power configuration so results can be reproduced.

---

**Project direction:** measure the inherited Android runtime first, then build a vendor-neutral GPU adapter layer and the supporting input, configuration and monitoring tools.

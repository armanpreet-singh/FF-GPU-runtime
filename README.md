# FF-GPU Runtime

**A Windows-focused Android runtime engineering project for GPU-rendering diagnostics, input tooling and reproducible performance analysis.**

FF-GPU Runtime is a downstream project built on the **Trinity Emulator / QEMU** source tree. Its goal is to investigate and develop a more observable, configurable Android runtime for Windows laptops with hybrid graphics, with an initial validation target of an NVIDIA RTX 4050 Laptop GPU.

> **Development status:** upstream source snapshot imported; project-specific runtime features and target-device compatibility have not yet been implemented or validated. This repository is not currently a ready-to-use emulator release.

## Project goals

- **GPU selection and diagnostics:** identify which physical GPU actually backs the host rendering context, record renderer/driver information, and make hybrid-graphics behaviour measurable.
- **Performance observability:** collect frame-time distributions, FPS, CPU/GPU activity, VRAM, temperature and power data where the host exposes them.
- **Input configuration:** develop a configurable mapping layer for keyboard, mouse and supported controllers, with editable, versioned profiles.
- **Android guest validation:** establish a reproducible guest boot, ADB and application-compatibility baseline before making performance claims.
- **Maintainable downstream development:** isolate project-specific work from the inherited emulator core and document changes so upstream updates can be evaluated deliberately.

## Current baseline

| Area | Current state |
| --- | --- |
| Source foundation | Trinity Emulator source snapshot imported |
| Emulator core | QEMU-derived baseline; repository VERSION is 5.0.50 |
| Existing graphics path | Inherited Express GPU / OpenGL implementation |
| Windows acceleration target | WHPX |
| Initial GPU validation target | NVIDIA RTX 4050 Laptop GPU |
| Android guest | Android-x86 lineage inherited from the upstream project; exact image/API baseline still to be pinned |
| Free Fire MAX compatibility | Not yet verified |
| FF-GPU-specific runtime modules | Not yet implemented |
| Release binaries | No FF-GPU Runtime release published |

See [Project status](docs/ff-gpu-runtime/STATUS.md), [Architecture](docs/ff-gpu-runtime/ARCHITECTURE.md) and [Roadmap](docs/ff-gpu-runtime/ROADMAP.md) for the evidence-based status and planned implementation sequence.

## Architecture at a glance

The current source tree inherits two important Trinity components:

- `hw/direct-express` — guest/host data-transfer path.
- `hw/express-gpu` — host-side graphics projection and rendering integration.

The Windows renderer path includes GLFW/OpenGL and WGL code. The project will first instrument that existing path and measure the adapter actually selected by Windows; it will not assume that a dedicated GPU is in use merely because the machine has one.

Planned project-specific components are documented before implementation so that their responsibilities and acceptance criteria are reviewable. They are not represented as existing features.

## Build and development

The inherited Windows build workflow uses **MSYS2 MinGW x64** and the QEMU-era configure/Make build system. Start with [Windows baseline build notes](docs/ff-gpu-runtime/BUILDING_WINDOWS.md).

The initial development sequence is:

1. Reproduce a clean source build and Android guest boot.
2. Capture the OpenGL vendor, renderer and version, and correlate them with Windows/NVIDIA GPU activity.
3. Compare internal-panel and external-monitor behaviour under controlled conditions.
4. Establish Android guest and application compatibility.
5. Implement the input/configuration and monitoring components incrementally.

## Scope and integrity

- The target Android application, including Free Fire MAX, must be installed and updated through its official distribution channel.
- This project does not patch application APKs, bypass anti-cheat, spoof game-integrity signals, or provide mechanisms to evade game restrictions.
- Any external input-mapping feature must be evaluated against the game publisher's rules before use.
- FF-GPU Runtime is an independent downstream engineering project. It is **not affiliated with or endorsed by Garena, NVIDIA, Microsoft, QEMU or the Trinity authors**.

## Upstream foundation and licensing

This repository contains substantial inherited code. It is not a clean-room implementation, and the initial snapshot commit does not imply authorship of the imported source.

The source foundation is [Trinity Emulator](https://github.com/TrinityEmulator/TrinityEmulator), the project described in *Trinity: High-Performance Mobile Emulation through Graphics Projection* (OSDI 2022). Original source headers, copyright statements, license files and third-party submodule notices must be preserved.

The repository includes QEMU licensing documents and components with their own licensing terms. Do not assume every file or submodule has identical terms; review the relevant file headers and notices before redistributing binaries or modified source. See [Upstream and licensing notes](docs/ff-gpu-runtime/UPSTREAM.md).

## Development workflow

Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a change. Project-specific work should be small, testable and clearly separated from bulk changes to inherited QEMU code. Benchmarks must include hardware, driver, guest and display configuration so results can be reproduced.

---

**Project direction:** make the inherited Android runtime measurable first, then improve it through independently reviewable GPU, input, configuration and monitoring components.

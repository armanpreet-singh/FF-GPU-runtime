# FF-GPU Runtime

[![DXGI adapter probe CI](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-adapter-probe.yml/badge.svg)](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-adapter-probe.yml)

**A Windows-focused Android runtime engineering project for vendor-neutral laptop GPU discovery, explicit rendering-device selection, input tooling and reproducible performance analysis.**

FF-GPU Runtime is a downstream project built on the **Trinity Emulator / QEMU** source tree. It targets compatible laptop GPUs from NVIDIA, AMD and Intel, including integrated, discrete and hybrid configurations. This is not tied to one GPU model.

> **Development status:** the upstream source snapshot has been imported. The DXGI inventory utility has passed its Windows CI build and JSON smoke test. A Vulkan physical-device probe is now implemented in source with its own Windows CI workflow; that workflow has not yet been validated. Renderer selection and target-device compatibility remain unimplemented or unverified. This is not a ready-to-use emulator release.

## Project goals

- Discover compatible NVIDIA, AMD and Intel adapters.
- Separate adapter enumeration from actual render-device selection and display presentation.
- Select a compatible render adapter through a backend that supports explicit device selection.
- Measure frame times, FPS, CPU/GPU activity and memory.
- Develop configurable keyboard, mouse and controller mapping profiles.
- Establish a reproducible Android guest and application-compatibility baseline.

## GPU support direction

The target is any compatible laptop GPU, not a particular SKU. Planned validation covers NVIDIA GeForce, AMD Radeon and Intel graphics, including iGPU+dGPU systems. This is an intended scope, not a compatibility guarantee.

A laptop may render on one adapter and present through another. Windows, vendor drivers, firmware and physical MUX/display wiring influence this path; software cannot rewire a connector or bypass a hardware MUX.

## First GPU discovery tools

| Tool | Purpose | Current limitation |
| --- | --- | --- |
| [DXGI adapter probe](tools/ff-gpu/adapter-probe/README.md) | Windows adapter descriptions, vendor/device IDs, LUID, memory and attached outputs | Enumerates adapters; does not select QEMU's renderer |
| [Vulkan physical-device probe](tools/ff-gpu/vulkan-probe/README.md) | Vulkan physical devices, vendor/device IDs, type, API/driver, heaps, queues, UUIDs and optional Windows LUID | Enumerates devices; does not create a logical device or render |

The Vulkan probe is built using CMake and the vcpkg Vulkan package. The target machine must also have a Vulkan-capable GPU driver installed. The next chunk will correlate Vulkan and DXGI records using valid device LUIDs; matching by display name or enumeration index is not reliable.

## Current baseline

- Source foundation: Trinity Emulator snapshot.
- Emulator core: QEMU-derived, root VERSION reports 5.0.50.
- Existing renderer: inherited Express GPU / OpenGL / Windows WGL path.
- Windows acceleration target: WHPX.
- GPU vendor scope: compatible NVIDIA, AMD and Intel laptop adapters.
- Runtime GPU selection: not implemented.
- Free Fire MAX compatibility: not verified.
- Release binaries: none published.

See [Project status](docs/ff-gpu-runtime/STATUS.md), [Architecture](docs/ff-gpu-runtime/ARCHITECTURE.md), [GPU backend design](docs/ff-gpu-runtime/GPU_BACKENDS.md) and [Roadmap](docs/ff-gpu-runtime/ROADMAP.md).

## Build and development

The inherited Windows emulator build uses MSYS2 MinGW x64 and the QEMU-era configure/Make build system. See [Windows baseline build notes](docs/ff-gpu-runtime/BUILDING_WINDOWS.md).

The two GPU diagnostic tools have independent CMake build instructions in their respective tool READMEs. Read [CONTRIBUTING.md](CONTRIBUTING.md) before modifying code.

## Scope and integrity

- Install and update target Android applications through official distribution channels.
- No APK patching, anti-cheat bypass, game-integrity spoofing or evasion.
- Any input-mapping feature must be evaluated against the game publisher's rules.
- FF-GPU Runtime is not affiliated with or endorsed by Garena, NVIDIA, AMD, Intel, Microsoft, QEMU or the Trinity authors.

## Upstream foundation and licensing

This repository contains substantial inherited code. It is not a clean-room implementation, and the initial snapshot commit does not imply authorship of the imported source.

The source foundation is [Trinity Emulator](https://github.com/TrinityEmulator/TrinityEmulator), described in *Trinity: High-Performance Mobile Emulation through Graphics Projection* (OSDI 2022). Preserve original source headers, copyright statements, license files and third-party submodule notices. Review file-level and submodule licensing before redistribution. See [Upstream and licensing notes](docs/ff-gpu-runtime/UPSTREAM.md).

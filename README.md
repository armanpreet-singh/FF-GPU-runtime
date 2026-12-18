# FF-GPU Runtime

[![DXGI adapter probe CI](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-adapter-probe.yml/badge.svg)](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-adapter-probe.yml)
[![Vulkan probe CI](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-vulkan-probe.yml/badge.svg)](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-vulkan-probe.yml)
[![DXGI/Vulkan matcher CI](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-match-adapters.yml/badge.svg)](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-match-adapters.yml)
[![Express protocol contract CI](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-protocol-contract.yml/badge.svg)](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/workflows/ff-gpu-protocol-contract.yml)

**A Windows-focused Android runtime engineering project for vendor-neutral laptop GPU discovery, explicit rendering-device selection, input tooling and reproducible performance analysis.**

FF-GPU Runtime is a downstream project based on the Trinity Emulator / QEMU source tree. Its intended GPU scope includes compatible NVIDIA, AMD and Intel laptop graphics, including integrated, discrete and hybrid configurations.

> **Development status:** DXGI and Vulkan discovery utilities have passed their Windows CI build/smoke tests. A DXGI/Vulkan LUID-matching utility and nine synthetic unit tests have passed Windows CI. The emulator renderer is not yet connected to selected-device creation. This is not a ready-to-use emulator release.

## GPU discovery tools

| Tool | Purpose | Validation |
| --- | --- | --- |
| [DXGI adapter probe](tools/ff-gpu/adapter-probe/README.md) | Windows adapter description, vendor/device IDs, LUID, memory and attached outputs | Windows CI passed |
| [Vulkan device/presentation probes](tools/ff-gpu/vulkan-probe/README.md) | Vulkan inventory, LUID-directed logical-device creation, Win32 surface/swapchain and one-frame present diagnostic | Windows CI build/CLI validation passed; physical display validation pending |
| [Windows display topology probe](tools/ff-gpu/display-topology-probe/README.md) | Capture active Windows source-to-monitor paths and optionally map a supplied HWND/PID to its dominant monitor path | Windows build/API-JSON self-test passed in [run 47284325208](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325208); physical laptop validation pending |
| [DXGI/Vulkan matcher](tools/ff-gpu/match-adapters/README.md) | Correlate inventories by exact normalized LUID and verify vendor/device IDs | Windows CI passed; 9 tests |

The matcher does not guess from GPU names or enumeration order. If a driver does not expose a valid Vulkan device LUID, the record remains unmatched and is reported as such. The Vulkan probe can now accept an exact LUID, create a minimal logical device on the unique matching physical GPU, and verify a graphics queue; it still does not render or alter QEMU's renderer.

## Runtime development

The inherited renderer uses the Trinity Express GPU path with OpenGL/Windows WGL integration. A versioned C-compatible context-lifecycle seam dispatches initialization, both inherited native context modes, make-current/unbind and context destruction through the legacy OpenGL/WGL backend. It also logs the verified main host GL context vendor/renderer/version/GLSL strings and, when Windows exposes D3DKMT, the adapter LUID/VidPN source associated with that context's HDC. The HDC association is not proof of the physical GL render adapter, especially on hybrid laptops; the render-adapter LUID remains unresolved. The diagnostics are written directly to stdout and flushed so they can be captured without debug-only logging flags; the host-inventory assembler accepts the QEMU log as optional input for exact DXGI and display-source correlation. This is not a complete resource/surface/presentation abstraction and does not select the physical GPU. Adapter inventory and identity correlation do not themselves select the renderer's physical GPU. The standalone device probe creates a logical device on a unique LUID-matched Vulkan adapter. A second diagnostic now creates a Win32 surface/swapchain, clears one image and calls present on the selected GPU. It prefers transfer clear and falls back to a color-attachment render pass when surface and format capabilities permit; JSON identifies the selected path. Physical visual/display verification and QEMU integration remain outstanding.

Hybrid laptops may render on one GPU and present through another. Windows, drivers, firmware and physical MUX/display wiring constrain this behaviour; software cannot rewire a connector or bypass a hardware MUX.

## Current baseline

- Source foundation: Trinity Emulator snapshot.
- Emulator core: QEMU-derived; root VERSION reports 5.0.50.
- Existing renderer: inherited Express GPU / OpenGL / Windows WGL path.
- Windows acceleration target: WHPX.
- GPU vendor scope: compatible NVIDIA, AMD and Intel laptop adapters.
- Runtime GPU selection: not implemented.
- Free Fire MAX compatibility: not verified.
- FF-GPU Runtime release binaries: none.

The inherited host renderer is not a raw Vulkan path: the inspected source transports EGL/GL calls through a custom VirtIO device, translates them to host OpenGL and composites guest graphic buffers through GLFW/WGL. See the [graphics protocol map](docs/ff-gpu-runtime/GRAPHICS_PROTOCOL.md) and [host protocol contract status](docs/ff-gpu-runtime/PROTOCOL_CONTRACT.md) before changing renderer code.

See the [renderer backend boundary](docs/ff-gpu-runtime/RENDERER_BACKEND.md) for the version-1 lifecycle seam and its limits. See the [development handoff](docs/ff-gpu-runtime/DEVELOPMENT_HANDOFF.md) for the full roadmap, commit/CI history, local validation commands and new-chat continuation instructions. Also see the [17 December 2026 Android renderer runtime test](docs/ff-gpu-runtime/RENDERER_RUNTIME_TEST_2026-12-17.md), [project status](docs/ff-gpu-runtime/STATUS.md), [architecture](docs/ff-gpu-runtime/ARCHITECTURE.md), [graphics protocol map](docs/ff-gpu-runtime/GRAPHICS_PROTOCOL.md), [host protocol contract](docs/ff-gpu-runtime/PROTOCOL_CONTRACT.md), [GPU backend design](docs/ff-gpu-runtime/GPU_BACKENDS.md), [renderer backend boundary](docs/ff-gpu-runtime/RENDERER_BACKEND.md), [roadmap](docs/ff-gpu-runtime/ROADMAP.md) and [contributing guide](CONTRIBUTING.md).

## Build and development

The inherited Windows emulator build uses the MSYS2 UCRT64 toolchain and the QEMU-era configure/Make system. The CI workflow now uses current UCRT64 package names and validates package metadata before configuring WHPX/SDL. See [Windows baseline build notes](docs/ff-gpu-runtime/BUILDING_WINDOWS.md). Each GPU diagnostic tool has a separate build guide in its tool directory.

## Scope and integrity

Target applications must be installed and updated through official distribution channels. This project does not patch application APKs, bypass anti-cheat, spoof game-integrity signals or evade game restrictions. Any input-mapping feature must be checked against the game publisher's rules.

FF-GPU Runtime is not affiliated with or endorsed by Garena, NVIDIA, AMD, Intel, Microsoft, QEMU or the Trinity authors.

## Upstream foundation and licensing

This repository contains substantial inherited code; it is not a clean-room implementation. The source foundation is [Trinity Emulator](https://github.com/TrinityEmulator/TrinityEmulator), described in *Trinity: High-Performance Mobile Emulation through Graphics Projection* (OSDI 2022). Preserve upstream copyright headers, license files and third-party notices. Review file-level and submodule licensing before redistribution.

# GPU Backend and Adapter-Selection Design

## Purpose

FF-GPU Runtime is intended to work with **compatible laptop GPUs from NVIDIA, AMD and Intel**, rather than being tied to one model or vendor. This is a proposed engineering design; no multi-vendor selector or replacement renderer has been implemented yet.

“Use a GPU directly” means selecting that adapter as the rendering device through an API/driver path that supports it and verifying the device actually created. It does not mean bypassing the operating system or physical laptop hardware.

## Three identities that must not be confused

1. **Available adapter:** a GPU enumerated by Windows or a graphics API.
2. **Render adapter:** the GPU on which the emulator's graphics work is executed.
3. **Presentation adapter:** the GPU/display engine that ultimately presents the image to the laptop panel or external monitor.

On hybrid laptops, the render and presentation adapters may differ. Cross-adapter copies or synchronization may be required. An HDMI/USB-C connector's routing depends on the laptop design and cannot be changed by a software preference alone.

## Candidate discovery and backend approaches

| Mechanism | What it provides | Important limitation |
| --- | --- | --- |
| DXGI adapter enumeration | Windows adapter inventory, vendor/device IDs and adapter LUIDs | Enumeration alone does not create an OpenGL context on the selected adapter |
| Vulkan physical-device enumeration | Enumerate devices exposed by Vulkan and create a logical device for a chosen compatible physical device | Requires a Vulkan backend, compatible driver/features and a presentation strategy |
| Direct3D device creation with DXGI | Select a DXGI adapter for a D3D device | Requires a D3D rendering integration; not a drop-in replacement for the existing OpenGL renderer |
| Existing OpenGL/WGL path | Reuses the inherited Trinity renderer and Windows context path | WGL selection is coupled to the window/device context; a generic vendor-neutral explicit adapter selector has not been demonstrated in this codebase |

A Vulkan backend is a candidate for explicit multi-vendor selection, not a predetermined implementation choice. The project must compare guest graphics compatibility, required GLES translation/features, driver quality, performance and presentation costs before deciding. The current OpenGL path may remain useful as a fallback on systems where explicit backend support is unavailable.

## Target hardware matrix

| Adapter class | Planned support target | Validation required |
| --- | --- | --- |
| NVIDIA laptop dGPU | Yes | Adapter discovery, device creation, render proof and display presentation |
| NVIDIA integrated/hybrid graphics, where exposed | Yes | Driver/API feature support and selection behaviour |
| AMD Radeon laptop dGPU | Yes | Adapter discovery, device creation, render proof and display presentation |
| AMD integrated Radeon graphics/APU | Yes | Adapter discovery, device creation, render proof and display presentation |
| Intel integrated graphics | Yes | Adapter discovery, device creation, render proof and display presentation |
| Intel discrete laptop graphics, where exposed | Yes | Adapter discovery, device creation, render proof and display presentation |
| eGPU | Evaluate | Connection, hot-plug, driver, API and presentation-path behaviour |

“Planned support” does not mean every GPU generation or driver is guaranteed. The runtime should query required capabilities and provide a clear unsupported-device result.

## Proposed runtime behaviour

1. Enumerate adapters from DXGI and the chosen backend API.
2. Build a device record using vendor ID, device ID, adapter LUID where possible, driver version and capabilities.
3. Present an **Auto** option and a list of compatible adapters.
4. Allow a preference for a selected adapter without relying only on a marketing name.
5. Create the rendering device through the selected backend.
6. Query/log the actual device after creation; compare it with the requested device.
7. Establish a presentation path to the target window/display.
8. Record whether rendering and presentation use the same adapter.
9. Fall back only with a clear diagnostic message and an observable selected-device change.

## Hybrid graphics and MUX constraints

- Windows per-application graphics preference and vendor driver policy may influence adapter choice.
- Laptop firmware and physical MUX wiring determine which GPU is directly connected to some internal/external displays.
- A runtime may render on one adapter and present through another if the backend and driver support the transfer path.
- A runtime cannot use software to rewire a display connector or bypass a hardware MUX.
- “100% GPU utilization” is not a correctness criterion. Confirm the renderer/device identity and evaluate the workload, frame cap, CPU bottlenecks and synchronization.

## Acceptance tests

For each validated GPU configuration, record:

- Laptop make/model and CPU.
- GPU vendor, model, PCI vendor/device IDs and adapter LUID when available.
- Driver version and Windows build.
- Graphics API/backend and feature level/version.
- Requested adapter and actual render adapter.
- Presentation/display adapter and connector topology where known.
- Guest image, Android API level, ABI and workload.
- Resolution, refresh rate, frame cap, power mode and thermal state.
- FPS, frame-time percentiles, CPU per-core activity, GPU engine activity and memory use.

At minimum, the initial multi-vendor claim requires one Intel, one AMD and one NVIDIA test configuration. Hybrid configurations should be separately tested because a successful standalone discrete-GPU test does not prove correct hybrid presentation.

## Non-goals

- Bypassing Windows, vendor drivers or laptop firmware restrictions.
- Promising compatibility with every GPU ever made.
- Claiming the installed dGPU is used without runtime evidence.
- Treating GPU enumeration as proof of successful rendering.
- Modifying target application APKs or bypassing game integrity/anti-cheat systems.

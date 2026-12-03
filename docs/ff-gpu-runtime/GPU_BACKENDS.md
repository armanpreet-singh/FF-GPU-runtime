# GPU Backend and Adapter-Selection Design

## Purpose

FF-GPU Runtime targets compatible laptop GPUs from NVIDIA, AMD and Intel. The current implementation builds separate inventories from Windows DXGI and Vulkan before attempting device selection.

“Use a GPU directly” means selecting that adapter as the rendering device through an API/driver path that supports it and verifying the device actually created. It does not bypass the operating system or physical laptop hardware.

## Three identities that must not be confused

1. **Available adapter:** a GPU enumerated by Windows or a graphics API.
2. **Render adapter:** the GPU on which the emulator's graphics work is executed.
3. **Presentation adapter:** the GPU/display engine that ultimately presents the image to the laptop panel or external monitor.

On hybrid laptops, render and presentation adapters may differ. Cross-adapter copies or synchronization may be required. HDMI/USB-C routing depends on laptop design and cannot be changed by a software preference alone.

## Implemented discovery chunks

### Chunk 1 — DXGI inventory

The Windows utility at [`tools/ff-gpu/adapter-probe`](../../tools/ff-gpu/adapter-probe/README.md) uses DXGI `IDXGIFactory1::EnumAdapters1` to report adapter descriptions, vendor/device IDs, adapter LUIDs, memory figures and attached desktop outputs.

Its Windows CI build and JSON smoke test passed. Physical laptop testing remains pending.

### Chunk 2 — Vulkan physical-device inventory

The Windows utility at [`tools/ff-gpu/vulkan-probe`](../../tools/ff-gpu/vulkan-probe/README.md) uses the Vulkan loader to enumerate physical devices. It reports device names, vendor/device IDs, device type, API/driver versions, memory heaps and queue-family capabilities.

On Vulkan 1.1 devices, it also queries `VkPhysicalDeviceIDProperties` for device/driver UUIDs and the Windows device LUID when the driver marks that LUID valid. That LUID is intended for exact matching with the DXGI adapter LUID in the next chunk.

The utility does not create a logical device, render, or select QEMU's renderer. Its Windows CI workflow builds the code and runs a driver-independent CLI smoke test; actual adapter enumeration must be tested on physical machines with Vulkan-capable drivers.

## Discovery and backend approaches

| Mechanism | What it provides | Important limitation |
| --- | --- | --- |
| DXGI adapter enumeration | Windows adapter inventory, vendor/device IDs and adapter LUIDs | Enumeration alone does not create a rendering device |
| Vulkan physical-device enumeration | Devices visible through installed Vulkan ICDs, properties, queues, memory and optional LUID | Requires a Vulkan-capable driver; enumeration alone does not create a logical device |
| Vulkan device creation | Create a logical device for a selected compatible physical device | Requires renderer integration, features/extensions and a presentation strategy |
| Direct3D device creation with DXGI | Select a DXGI adapter for a D3D device | Requires a D3D renderer integration; not a drop-in replacement for inherited OpenGL |
| Existing OpenGL/WGL path | Reuses inherited Trinity renderer and Windows context path | Generic vendor-neutral explicit adapter selection is not demonstrated in this codebase |

A Vulkan backend is a candidate for explicit multi-vendor selection, not a predetermined implementation choice. Compare guest graphics compatibility, GLES translation/features, driver quality, performance and presentation costs before deciding. The current OpenGL path may remain useful as a fallback.

## Next integration chunk — match DXGI and Vulkan devices

When a Vulkan physical device reports `deviceLUIDValid = VK_TRUE`, its 8-byte device LUID can be compared with the DXGI adapter LUID. Match by LUID, not display name or enumeration order. If no valid LUID is exposed, vendor/device IDs are diagnostic hints but not unique identifiers when identical GPUs exist.

## Proposed runtime behaviour

1. Enumerate adapters from DXGI and the chosen backend API.
2. Build a device record using vendor/device IDs, stable adapter LUID/UUID where possible, driver version and capabilities.
3. Present Auto and user-preferred adapter options.
4. Create the rendering device through the selected backend.
5. Query/log the actual device after creation and compare it with the requested device.
6. Establish a presentation path to the target window/display.
7. Record whether rendering and presentation use the same adapter.
8. Fall back only with a clear diagnostic message and observable device change.

## Hybrid graphics and MUX constraints

- Windows graphics preference and vendor driver policy may influence adapter choice.
- Laptop firmware and physical MUX wiring determine which GPU directly drives some displays.
- Cross-adapter presentation may require copies and synchronization.
- Software cannot rewire a display connector or bypass a hardware MUX.
- 100% GPU utilization is not a correctness criterion; evaluate the workload, frame cap, CPU bottlenecks and synchronization.

## Acceptance tests

For each validated GPU configuration, record laptop/CPU, GPU vendor/model and IDs, driver, Windows build, graphics API/backend, requested and actual render adapter, presentation adapter, guest image, workload, resolution, refresh rate, power mode, thermal state, FPS, frame-time percentiles, CPU/GPU activity and memory use.

The initial multi-vendor claim requires at least one Intel, one AMD and one NVIDIA test configuration. Hybrid configurations need separate validation.

## Non-goals

- Bypassing Windows, vendor drivers or laptop firmware restrictions.
- Promising compatibility with every GPU ever made.
- Claiming the installed dGPU is used without runtime evidence.
- Treating enumeration as proof of successful rendering.
- Modifying target application APKs or bypassing game-integrity systems.

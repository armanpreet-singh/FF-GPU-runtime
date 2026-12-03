# FF-GPU Vulkan Device-Selection Probe

A Windows diagnostic utility that enumerates Vulkan physical devices and can create a minimal Vulkan logical device on a GPU selected by its Windows adapter LUID.

## What it reports

- Physical-device name and Vulkan vendor/device IDs.
- Vendor label for common NVIDIA, AMD, Intel and Microsoft IDs.
- Device type, API/driver versions and memory heap sizes.
- Queue-family count, graphics/compute/transfer capability and the first usable graphics queue-family index.
- Device UUID and driver UUID when Vulkan 1.1 device-property queries are available.
- Windows device LUID when the driver reports a valid Vulkan device LUID.

## Explicit device selection

Use a Windows LUID in the same `0xHIGH:0xLOW` form emitted by the DXGI inventory tool:

```powershell
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --select-luid 0x12345678:0x9ABCDEF0
```

The selection path requires Vulkan 1.1 identity properties and a valid LUID. It finds exactly one matching physical device, refuses missing or ambiguous identity without falling back to names or enumeration indices, chooses a graphics-capable queue family, calls `vkCreateDevice` with one queue and no optional device features/extensions, and verifies that `vkGetDeviceQueue` returns a non-null queue. The probe then destroys the logical device.

Use `--json` to include a machine-readable `selection` result. Failed device selection returns exit code 1; invalid command-line arguments return exit code 2.

This proves LUID-directed physical-device selection and minimal logical-device/queue initialization in the standalone probe. It does **not** create a Vulkan surface or swapchain, render a frame, choose the presentation adapter, or connect the device to QEMU.

## Dependencies

The adjacent vcpkg manifest installs the vcpkg Vulkan meta-package, providing Vulkan headers and loader dependencies for the build. A Vulkan-capable GPU driver must be installed on the test machine.

## Build with Visual Studio 2022

Install Visual Studio 2022 Build Tools with the Desktop development with C++ workload and CMake support. Install vcpkg and set VCPKG_ROOT (or VCPKG_INSTALLATION_ROOT) to its root.

From PowerShell at the repository root:

```powershell
cmake -S tools/ff-gpu/vulkan-probe -B build/ff-gpu-vulkan-probe -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/ff-gpu-vulkan-probe --config Release
```

If your machine uses VCPKG_INSTALLATION_ROOT instead:

```powershell
$env:VCPKG_ROOT = $env:VCPKG_INSTALLATION_ROOT
```

## Run

```powershell
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --json
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --select-luid 0x12345678:0x9ABCDEF0 --json
```

The JSON inventory uses schema version 1 and adds a `selection` property when requested. `--help` and invalid-LUID syntax validation do not require a Vulkan driver.

## Current limitations

- Windows/Vulkan only.
- Device selection requires Vulkan 1.1 identity properties and a valid Windows LUID from the driver.
- This probe creates and destroys a minimal logical device; it does not create a surface/swapchain or render.
- It does not select the GPU used by the inherited QEMU OpenGL/WGL renderer.
- Presentation/display-adapter routing is not tested.
- Build CI validates compilation and CLI parsing only. Physical laptop tests are required for real adapter matching and logical-device creation across Intel, AMD and NVIDIA GPUs.


## Win32 Vulkan presentation probe

A second executable, `ff-gpu-vulkan-present-probe.exe`, checks whether a selected Vulkan GPU can present to a Win32 desktop window:

```powershell
.\\build\\ff-gpu-vulkan-probe\\Release\\ff-gpu-vulkan-present-probe.exe --luid 0x12345678:0x9ABCDEF0 --json
```

It creates a Win32 window and Vulkan surface, matches the requested LUID, checks graphics-queue and surface-present support, creates a logical device with `VK_KHR_swapchain`, creates a swapchain and acquires one image. It prefers a transfer-destination clear when `VK_IMAGE_USAGE_TRANSFER_DST_BIT` is supported. Otherwise, it uses a Vulkan render pass with `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` when both the surface usage flags and the selected format's optimal-tiling features allow color attachment. If neither path is supported, it fails with a capability-specific diagnostic.

The probe submits the clear operation and calls queue present. Graphics and presentation queue-family indices are reported separately, including when they differ. JSON output includes `clear_method` with either `transfer_clear` or `color_attachment_render_pass`.

The window remains visible briefly after the presentation call. The `success` result means Vulkan accepted the submit/present operations and the presentation queue became idle; visual output and actual laptop display routing still need human verification.

Both executables are built by the same CMake project. The Windows workflow passed its configure/build and CLI smoke tests in [run 47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356). Hosted CI does not perform real window presentation because runners do not provide a guaranteed vendor Vulkan display environment. This remains a standalone WSI diagnostic, not a QEMU renderer integration.

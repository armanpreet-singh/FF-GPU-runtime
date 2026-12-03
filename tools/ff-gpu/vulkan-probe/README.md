# FF-GPU Vulkan Physical-Device Probe

A Windows diagnostic utility that enumerates physical devices exposed by the installed Vulkan loader and GPU drivers.

## What it reports

- Physical-device name and Vulkan vendor/device IDs.
- Vendor label for common NVIDIA, AMD, Intel and Microsoft IDs.
- Device type reported by the Vulkan driver.
- Device API version and raw driver-version value.
- Device-local and total memory heap sizes.
- Queue-family count and graphics/compute/transfer capability flags.
- Device UUID and driver UUID when Vulkan 1.1 device-property queries are available.
- Windows device LUID when the driver reports a valid Vulkan device LUID.

The Vulkan LUID is the key for a later DXGI-to-Vulkan match. It is reported only when the Vulkan implementation marks it valid. A missing LUID does not mean the device is unusable; it means a reliable LUID match is unavailable through this query.

## Dependencies

The adjacent vcpkg manifest installs the vcpkg Vulkan meta-package, which provides Vulkan headers and loader dependencies for the build. A Vulkan-capable GPU driver must also be installed on the machine where the probe is run.

## Build with Visual Studio 2022

Install Visual Studio 2022 Build Tools with the Desktop development with C++ workload and CMake support. Install vcpkg and set VCPKG_ROOT (or VCPKG_INSTALLATION_ROOT) to its root.

From PowerShell at the repository root:

\`\`\`powershell
cmake -S tools/ff-gpu/vulkan-probe -B build/ff-gpu-vulkan-probe -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/ff-gpu-vulkan-probe --config Release
\`\`\`

If your machine uses VCPKG_INSTALLATION_ROOT instead:

\`\`\`powershell
$env:VCPKG_ROOT = $env:VCPKG_INSTALLATION_ROOT
\`\`\`

## Run

\`\`\`powershell
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --json
\`\`\`

The JSON report uses schema version 1. --help prints usage without requiring a Vulkan driver.

## Current limitations

- Windows/Vulkan only.
- Enumerates physical devices; does not create a logical device or render.
- Does not select the GPU used by the inherited QEMU OpenGL/WGL renderer.
- Device LUID is populated only when exposed by Vulkan 1.1 properties.
- DXGI-to-Vulkan matching is the next integration chunk.
- Build CI proves compilation and command-line startup; a real laptop run is required to validate driver enumeration and device identifiers.

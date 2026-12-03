# FF-GPU DXGI Adapter Probe

A small Windows diagnostic utility that enumerates adapters visible through DXGI.

## What it reports

- Adapter description and enumeration index.
- PCI-style vendor/device identifiers as exposed by DXGI.
- Adapter LUID for correlating the adapter with other Windows diagnostics.
- Dedicated video/system memory and shared system memory figures.
- Number of outputs currently attached to the desktop.
- Vendor label for common NVIDIA, AMD, Intel and Microsoft IDs.

The tool deliberately does not guess whether a hardware adapter is integrated or discrete. It also does not claim that an enumerated adapter is the one used by the emulator renderer.

## Build with Visual Studio

Install Visual Studio 2022 Build Tools with the Desktop development with C++ workload and CMake support.

From a Developer PowerShell at the repository root:

\`\`\`powershell
cmake -S tools/ff-gpu/adapter-probe -B build/ff-gpu-adapter-probe -A x64
cmake --build build/ff-gpu-adapter-probe --config Release
\`\`\`

## Run

\`\`\`powershell
.\build\ff-gpu-adapter-probe\Release\ff-gpu-adapter-probe.exe
.\build\ff-gpu-adapter-probe\Release\ff-gpu-adapter-probe.exe --json
\`\`\`

The JSON output uses schema version 1 and is intended for later integration with FF-GPU Runtime diagnostics.

## Current limitations

- Windows/DXGI only.
- Enumerates adapters; does not create a rendering device.
- Does not select the adapter used by the inherited OpenGL/WGL renderer.
- Adapter classification (integrated vs discrete) is intentionally not inferred from memory size.
- Actual rendering and presentation adapter identities need separate runtime/backend instrumentation.

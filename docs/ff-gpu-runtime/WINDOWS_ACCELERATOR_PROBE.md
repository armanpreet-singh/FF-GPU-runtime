# QEMU Windows Accelerator Initialization Probe

This diagnostic separates "QEMU lists WHPX" from "QEMU can initialize a minimal machine using WHPX". It does not use an Android image, disk, firmware download, display window or game.

## Run

From PowerShell 7 at the repository root, with the same QEMU build used by the host preflight:

    git pull origin main

    pwsh -NoProfile -File .\scripts\windows\ff-gpu-accel-probe.ps1 -QemuPath .\x86_64-softmmu\qemu-system-x86_64.exe -Acceleration whpx -RuntimeLibraryDirectory C:\msys64\ucrt64\bin -OutputDirectory .\ff-gpu-whpx-probe

The runtime DLL directory is optional when QEMU's dependencies are already on PATH. Use the actual UCRT64 bin path if MSYS2 is installed elsewhere.

To run a control probe using software emulation:

    pwsh -NoProfile -File .\scripts\windows\ff-gpu-accel-probe.ps1 -QemuPath .\x86_64-softmmu\qemu-system-x86_64.exe -Acceleration tcg -RuntimeLibraryDirectory C:\msys64\ucrt64\bin -OutputDirectory .\ff-gpu-tcg-probe

## What the probe does

The script starts QEMU with a minimal q35 machine, the requested accelerator, no default devices, no display, paused CPU execution and QMP on standard I/O. It requires a valid QMP greeting, negotiates QMP capabilities, sends a clean quit request and checks QEMU's exit status. No guest disk is attached or modified.

Outputs:

- summary.json and summary.md
- qmp.log
- qemu.stderr.txt

A WHPX pass indicates the host and this QEMU build initialized WHPX far enough to create the minimal machine and complete QMP negotiation. A TCG pass is a control that verifies QEMU can create a minimal machine without hardware acceleration. Comparing the two reports helps distinguish host hypervisor/firmware/Windows configuration problems from general QEMU startup problems.

## Interpreting failures

- WHPX unavailable or disabled: verify Windows virtualization features, firmware virtualization settings, host policy and the QEMU error in qemu.stderr.txt. Do not assume that enabling a Windows feature alone proves WHPX works.
- QEMU binary/DLL failure: inspect the loader error and runtime DLL path.
- QMP timeout: inspect qemu.stderr.txt and qmp.log; the process may have failed before a monitor was ready.
- TCG also fails: investigate general QEMU runtime startup before attributing the issue to WHPX.

Run the WHPX probe on the physical Windows laptop whose acceleration support is being evaluated. GitHub-hosted CI only parses and validates the probe contract; it does not claim hosted-runner WHPX availability.

## Limits

This is a virtualization/accelerator initialization test, not a graphics test. It cannot identify the physical GPU that renders frames, prove OpenGL/Vulkan/Direct3D acceleration, validate display routing or establish Android/Free Fire MAX compatibility. Keep renderer and presentation adapter identities separate from the WHPX result.

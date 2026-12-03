# Windows Runtime Preflight

This procedure checks a built QEMU binary on Windows without requiring an Android image. It is a host preflight only; it does not boot Android, prove EGL/GLES rendering, or prove which physical GPU receives rendering work.

## Requirements

- Windows 10/11 x64.
- PowerShell 7 recommended.
- A built qemu-system-x86_64.exe; use qemu-img.exe from the same build when available.

## Run against the local build

From the repository root:

\`\`\`powershell
git pull origin main
pwsh -NoProfile -File .\\scripts\\windows\\ff-gpu-preflight.ps1 -QemuPath .\\x86_64-softmmu\\qemu-system-x86_64.exe -QemuImgPath .\\qemu-img.exe -OutputDirectory .\\ff-gpu-preflight
\`\`\`

If the QEMU binaries were extracted from the GitHub Actions diagnostic artifact, point the parameters at their extracted locations instead. The artifact is retained for seven days and is not a complete release bundle.

## Output

The script writes summary.json (machine-readable), summary.md (shareable), and combined plus separate stdout/stderr logs for QEMU version, machine types, accelerator help, display help, and qemu-img version when provided. Native process output is captured directly so normal stderr output is not mistaken for a PowerShell exception; each probe is judged by the executable's actual exit code.

The required probes are QEMU --version, QEMU -machine help, and qemu-img --version when a qemu-img path is supplied. Accelerator and display help are diagnostic probes; a non-zero exit from either is reported but does not fail the required preflight.

## Reading the report correctly

- WhpxListedByQemu means the QEMU binary advertises WHPX in its accelerator help output. It does not prove WHPX initializes on the current Windows installation.
- The WMI display-adapter inventory is hardware/driver metadata only. It does not prove which adapter renders or presents a frame.
- A successful preflight verifies executable loading and command-line introspection. It is not an Android guest boot test, ADB test, performance benchmark, or GPU-rendering test.
- Do not infer vendor-neutral GPU support from this report alone. Physical Intel, AMD, and NVIDIA validation remains necessary.

## Next runtime gate

After the host preflight is clean, select and record an Android x86_64 guest image with a known source, version, license, API level, and boot configuration. The guest image must not be silently downloaded or bundled by this script. Then add a separate boot/ADB validation using that pinned image.

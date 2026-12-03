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


## Runtime DLL search path

QEMU built with MSYS2 UCRT64 is dynamically linked against runtime libraries. Run the preflight from an MSYS2 UCRT64 shell so its child QEMU processes inherit the UCRT64 PATH, or explicitly prepend the UCRT64 `bin` directory when launching from PowerShell:

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
pwsh -NoProfile -File .\scripts\windows\ff-gpu-preflight.ps1 -QemuPath .\x86_64-softmmu\qemu-system-x86_64.exe -QemuImgPath .\qemu-img.exe -RuntimeLibraryDirectory C:\msys64\ucrt64\bin
```

Replace `C:\msys64\ucrt64\bin` with the actual UCRT64 binary directory when MSYS2 is installed elsewhere. Windows status `0xC0000135` means the loader could not locate a dependent DLL; it is distinct from QEMU returning an error for a supported command-line option.


## CI shell detail

The GitHub Actions Windows runner installs PowerShell 7 at `C:\Program Files\PowerShell\7\pwsh.exe`. The preflight CI step runs from the MSYS2 UCRT64 shell to preserve the build's runtime DLL path, but calls PowerShell through its absolute executable path because MSYS2's minimal PATH may not contain the PowerShell installation directory.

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

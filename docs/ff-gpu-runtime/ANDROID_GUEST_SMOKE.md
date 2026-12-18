# Android Guest Boot and ADB Smoke Test

This is the runtime gate after the Windows QEMU host preflight. It accepts a caller-supplied, already installed Android x86_64 bootable disk image and performs a headless boot followed by ADB-over-TCP property checks. It never downloads an image.

## Current guest-image status

No Android guest image is currently pinned or redistributed by FF-GPU Runtime. The manifest example is deliberately incomplete. Do not run the smoke script until a specific image has been selected, its source and license are reviewed, and its exact SHA-256, Android release, API level and x86_64 ABI are recorded.

The script does not boot installation ISOs. Convert/install an image into a bootable raw or qcow2 disk through a documented, licensed process first. The image must already have ADB configured to listen on the TCP port declared by the manifest (example: 5555). An Android image that only exposes USB ADB is not yet supported by this first harness.

## 1. Complete the guest manifest

Copy GUEST_IMAGE_MANIFEST.example.json to a separate local file and replace every placeholder with facts from the selected image's official source and release documentation.

Required fields:

| Field | Meaning |
| --- | --- |
| schemaVersion | Must be 1 |
| name, version | Exact image identity and release/version |
| sourceUrl | Official HTTPS source or release page |
| license | Applicable license and required notice information |
| androidRelease, apiLevel | Expected Android release and SDK/API level |
| abi | Must be x86_64 for this QEMU target |
| imageFormat | raw or qcow2 |
| diskInterface | ide or virtio, matching the image's boot support |
| sha256 | Exact 64-character SHA-256 of the disk image |
| adbTcpPort | TCP port where the guest's adbd listens |
| bootMode | Must be disk |

The harness verifies the image hash before launch and checks the guest's actual Android release, API level, ABI and build fingerprint through ADB.

## 2. Run on a Windows host

Use QEMU, qemu-img and ADB binaries that match the local environment. From PowerShell 7 at the repository root:

    git pull origin main

    pwsh -NoProfile -File .\scripts\windows\ff-gpu-guest-smoke.ps1 -QemuPath .\x86_64-softmmu\qemu-system-x86_64.exe -QemuImgPath .\qemu-img.exe -GuestDiskPath D:\Android\guest-disk.qcow2 -GuestManifestPath D:\Android\guest-manifest.json -AdbPath C:\Android\platform-tools\adb.exe -RuntimeLibraryDirectory C:\msys64\ucrt64\bin -Acceleration whpx -OutputDirectory .\ff-gpu-guest-smoke

Change paths and runtime DLL directory to match the local installation. Use -Acceleration tcg only as a slow compatibility/diagnostic fallback; a TCG boot does not validate WHPX acceleration.

The default machine is q35, memory is 4 GiB and vCPU count is 4. Disk interface is selected in the manifest. The harness uses an emulated Intel E1000 network device and forwards the selected host loopback port to the guest ADB TCP port. The host-side ADB endpoint binds to 127.0.0.1 only and is not exposed to the LAN.

## 3. Guest ADB requirement

Configure the selected guest build so adbd listens on the manifest's adbTcpPort. For production/user builds, this generally needs to be part of the image's supported init/build configuration; a runtime setprop command is not assumed to persist across boots. The harness waits for the forwarded port, retries adb connect, waits for the device state, and then polls sys.boot_completed.

A port-forward listener alone is not proof that Android or ADB is ready. The final success condition requires adb devices to report the endpoint as device, sys.boot_completed to equal 1, and the guest's reported release/API/ABI to match the manifest.

## 4. Data safety and outputs

The original guest disk is not opened writable. The harness first verifies its SHA-256, then creates a timestamped disposable qcow2 overlay with the original disk as its backing file. QEMU writes to the overlay. Delete the generated overlay to discard guest changes; preserve it when investigating a boot failure.

The output directory contains:

- summary.json and summary.md — image identity, checksums, QEMU configuration, ADB status and Android properties.
- guest-serial.log — guest serial output.
- qemu.stdout.txt and qemu.stderr.txt — QEMU process output.
- qemu-img-overlay.log — overlay creation output.
- adb.log — ADB commands and captured output.
- guest-overlay-*.qcow2 — disposable writable overlay.

The QEMU process is stopped after the test. A failed test returns exit code 1 and preserves diagnostics.

## 5. Scope and limitations

This harness validates only the supplied guest's x86_64 disk boot and ADB property reporting. It does not prove WHPX initialization beyond QEMU accepting the requested accelerator, actual OpenGL/Vulkan rendering, physical GPU selection, display routing, Free Fire MAX compatibility or anti-cheat compatibility.

The GitHub Actions validation only parses the PowerShell script and checks the manifest shape. CI intentionally does not download or boot a guest because no image has been selected, licensed and pinned yet. A real guest boot/ADB pass must be run on a physical Windows host with the completed manifest and supplied disk image.


## Separate manual renderer test — 17 December 2026

A separate manual WHPX/SDL run used the local Trinity Android x86_64 disk and
installation ISO with `-device direct-express-pci`. The QEMU process launched and
shut down normally. The V2 runtime log recorded zero missing-GBuffer bind errors
and zero `SYNC_MISSING` entries, but it also recorded seven GBuffer writer-release
timeouts. The screenshot still showed missing text and white/grey blank surfaces.

This manual test is not a pass of the manifest-driven smoke harness above: it did
not verify a pinned disk checksum, Android fingerprint/release/API/ABI through ADB,
or `sys.boot_completed`. See the [renderer runtime test report](RENDERER_RUNTIME_TEST_2026-12-17.md)
for the exact environment, counters, limitations and next investigation.

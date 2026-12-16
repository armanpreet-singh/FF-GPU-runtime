# Physical Android Guest Testing Report

**Test date:** 2026-12-16  
**Report status:** Guest boot blocked; investigation in progress  
**Test type:** Manual local validation on a physical Windows host using the repository-built QEMU emulator  
**Scope:** QEMU host startup, WHPX initialization, Android-x86 installation, guest boot, early Android services and ADB reachability

> This report records the results actually observed during the first local emulator test. It is not a passing end-to-end FF-GPU Runtime test. In particular, Android framework startup, ADB validation, Express graphics transport, physical GPU selection and rendered-frame presentation have **not** passed.

## 1. Executive summary

The Windows host preflight completed successfully. QEMU 5.0.50 starts, its command-line probes pass, and a real WHPX launch prints `Windows Hypervisor Platform accelerator is operational`. The Android-x86 9.0-r2 ISO was downloaded and checksum-verified. A 16 GiB QCOW2 virtual disk was created, partitioned, formatted as ext4, and Android-x86 reported that installation completed successfully. GRUB was installed and the disk-only boot path reached the Android-x86 GRUB menu.

The guest does not complete Android startup. In the normal WHPX boot, the Android logo remained displayed, `sys.boot_completed` stayed empty, and guest crash output included a Zygote `SIGSEGV` (signal 11, `SI_KERNEL`, fault address `0x0`). In subsequent process inspection, Zygote and `system_server` were absent while SurfaceFlinger was present. A TCG diagnostic boot displayed a black screen initially; selecting the GRUB `Debug nomodeset` entry reached the Android-x86 MiniBSD early shell and continued into userspace messages, but it still did not reach the Android desktop. The latest TCG process check still did not show Zygote or `system_server`.

ADB-over-TCP has not been established. The host's `adb connect 127.0.0.1:5555` attempt failed and the endpoint appeared as `offline`. The guest image has not yet been configured or verified to start `adbd` listening on that port.

**Current conclusion:** QEMU host startup and WHPX initialization are demonstrated. Android installation and GRUB disk boot are demonstrated. Android framework boot is blocked by a guest-side startup failure that is not yet root-caused. The custom FF-GPU graphics path has not been exercised.

## 2. Test environment

| Item | Observed value |
|---|---|
| Host OS | Windows 10, version/build string reported by ADB: `10.0.19045` |
| Shell | Windows PowerShell; PowerShell 7 was installed and used for the repository preflight script |
| QEMU version | `5.0.50 (-dirty)` |
| QEMU image tool | `qemu-img version 5.0.50` |
| Runtime DLL path | `C:\\msys64\\ucrt64\\bin` |
| QEMU target executable | `x86_64-softmmu\\qemu-system-x86_64.exe` |
| Machine type | `q35` |
| Memory / vCPUs | 4096 MiB / 4 |
| Guest display | SDL with standard VGA |
| Guest NIC | E1000 with QEMU user networking |
| Guest disk interface | IDE |
| Guest disk format / capacity | QCOW2 / 16 GiB virtual size |
| Android guest | Android-x86 9.0-r2, x86_64 ISO |
| Guest ADB endpoint attempted | Host loopback `127.0.0.1:5555` forwarded to guest TCP 5555 |

The exact local Git commit used to build the QEMU executable, the host CPU model, physical GPU model(s), graphics driver versions, and laptop display topology were not captured during this test. QEMU's `-dirty` version suffix also means this executable should not be described as a clean reproducible build until the local Git state is recorded.

## 3. Host preflight

The repository's Windows preflight script completed with:

- QEMU SHA-256: `7787FB4E24A3AFC1C609FDB33F93C13FD3C8A552A4067DDD2CAEAF42CBB70028`
- WHPX listed by QEMU: `True`
- Required probes: QEMU version, machine help and qemu-img version all passed.
- Optional accelerator-help and display-help probes also returned exit code 0.

The preflight report explicitly says it verifies executable startup and command-line introspection only. It does not prove WHPX initialization, Android boot or rendering.

A subsequent real QEMU launch printed:

```text
Windows Hypervisor Platform accelerator is operational
QEMU 5.0.50 monitor - type 'help' for more information
```

**Result: PASS** for host preflight.  
**Result: PASS** for actual WHPX initialization on this host.

The first VM launch then failed to locate `bios-256k.bin`. This was resolved by supplying the repository firmware directory with QEMU's `-L C:\\dev\\FF-GPU-runtime\\pc-bios` option. The local firmware check found `pc-bios\\bios-256k.bin` (262,144 bytes) and confirmed that `vgabios-stdvga.bin` exists.

## 4. Android image and disk preparation

### 4.1 Guest ISO

- Image: `android-x86_64-9.0-r2.iso`
- Source used: Android-x86 9.0 release download hosted on SourceForge.
- SHA-256 expected and verified by the local PowerShell check:

```text
F7EB8FC56F29AD5432335DC054183ACF086C539F3990F0B6E9FF58BD6DF4604E
```

The first download attempt saved a small HTML response (about 0.13 MB) and failed checksum verification. That file was not booted. A later `curl.exe -L --fail --retry 3` download completed and the checksum check printed `Verified Android ISO successfully.`

### 4.2 Virtual disk

- Base disk: `C:\\Android\\Guests\\android-x86_64-9.0-r2.qcow2`
- Format: QCOW2
- Virtual size: 16 GiB (17,179,869,184 bytes)
- `qemu-img info` reported `corrupt: false`.
- Android installer created `/dev/sda1`, approximately 17,174 MB, Primary, Boot flag set.
- Partition was formatted as ext4.
- GRUB installation was accepted.
- Installer displayed: `Android-x86 is installed successfully.`

The guest reported `/data` on `/dev/sda1` with approximately 16 GiB total, 2.4 GiB used and 13 GiB available at the time of inspection.

The initial disk-only boot reached the Trusted GRUB menu and displayed the `Android-x86 9.0-r2` entry. This proves that the installed disk is bootable to GRUB; it does not prove Android framework startup.

## 5. Test results

| Test | Result | Evidence / notes |
|---|---|---|
| QEMU executable and CLI preflight | **PASS** | Required preflight probes exited 0. |
| QEMU firmware lookup | **PASS after correction** | Added explicit `-L pc-bios`; Android-x86 boot menu appeared. |
| WHPX initialization | **PASS** | QEMU printed `Windows Hypervisor Platform accelerator is operational`. |
| Android ISO verification | **PASS** | SHA-256 matched the expected 9.0-r2 ISO digest. |
| QCOW2 virtual disk creation | **PASS** | `qemu-img create` returned exit code 0; image reports not corrupt. |
| Android-x86 installation | **PASS** | Installer confirmed successful installation; ext4 and GRUB were selected. |
| Disk-only boot to GRUB | **PASS** | GRUB menu appeared from the installed QCOW2 disk without attaching the ISO. |
| Normal Android boot under WHPX | **FAIL / BLOCKED** | Android logo persisted; `sys.boot_completed` remained empty. Guest output recorded Zygote fatal signal 11 (`SIGSEGV`), `SI_KERNEL`, fault address `0x0`. |
| WHPX guest process state | **FAIL / BLOCKED** | A later guest process inspection did not show Zygote or `system_server`; SurfaceFlinger was running. Earlier service-property output had reported Zygote as running, so the service appears to have crashed or its state changed during boot. |
| TCG normal boot | **INCONCLUSIVE / BLOCKED** | Initial display was black. QEMU remained responsive, but CPU time increased only 0.91 seconds over one 15-second sample; this alone does not establish guest progress. |
| TCG Debug nomodeset boot | **PARTIAL / BLOCKED** | Reached `Running MiniBSD Korn Shell` and an early shell prompt. After `exit`, the guest emitted SELinux AVC denial messages but did not reach the Android desktop. |
| TCG guest process state | **FAIL / BLOCKED** | `ps w` showed SurfaceFlinger (PID 2245) and other vendor services. `pidof zygote` and `pidof system_server` returned no PID. `pidof surfaceflinger` returned 2245. |
| Zygote init configuration | **OPEN** | `ro.zygote` and `init.svc.zygote` were blank in the latest captured TCG shell. `app_process`, `app_process32` and `app_process64` were present. The exact init import/service configuration has not yet been verified. |
| ADB over TCP | **FAIL / NOT VALIDATED** | `adb connect 127.0.0.1:5555` failed; `adb devices -l` showed `127.0.0.1:5555 offline` and `emulator-5554 offline`. Guest `adbd` TCP-listener configuration is not confirmed. |
| Repository guest smoke script | **NOT RUN** | The smoke harness requires a booted guest, configured ADB-over-TCP and a completed manifest. |
| FF-GPU Express graphics transport | **NOT TESTED** | Android application framework has not booted; compatible guest-side Express producer/driver has not been demonstrated. |
| Physical GPU selection / frame presentation | **NOT TESTED** | No DXGI/Vulkan/WGL evidence pack or guest-rendered frame was captured. QEMU's SDL window appearing is not proof of which physical GPU rendered or presented it. |

## 6. Key logs and observations

### 6.1 Zygote crash during normal WHPX boot

The captured guest crash output included:

```text
Fatal signal 11 (SIGSEGV)
code 128 (SI_KERNEL)
fault addr 0x0
name: zygote
```

A preceding kernel message also included:

```text
ReferenceQueuedD[...] bad frame in 32bit sigreturn
```

These records establish a Zygote crash and a 32-bit signal-return warning in the observed boot. They do **not**, by themselves, establish whether the cause is a guest runtime bug, CPU-feature/ABI mismatch, emulator behavior, or another configuration issue.

### 6.2 TCG debug boot

Selecting the GRUB entry `Android-x86 9.0-r2 (Debug nomodeset)` reached:

```text
Running MiniBSD Korn Shell...
Type 'exit' to continue booting...
/android #
```

After continuing, the console showed multiple SELinux `avc: denied` records, including denials involving vendor filesystem objects. These messages are observations, not a confirmed root cause. Attempts to execute/read `logcat` from the shell also produced AVC denials and `logcat read failure`, so the available logcat capture is incomplete.

The QEMU monitor's `sendkey alt-f2` successfully switched to an Android text console. Attempts to return to the GUI with `Alt+F7` or `sendkey alt-f7` did not visibly restore a desktop.

### 6.3 ADB

Host ADB installed as version `1.0.41`, package version `37.0.3-16887417`. The local ADB server started successfully on TCP 5037, but the guest endpoint did not transition to the `device` state. A QEMU host-forward rule does not, by itself, enable the Android guest's `adbd` daemon.

## 7. Current diagnosis

The best-supported current diagnosis is:

1. QEMU starts and initializes WHPX.
2. The installed Android disk and GRUB boot chain work.
3. The Android kernel and early userspace run far enough to mount the filesystem, start SurfaceFlinger and launch vendor services.
4. The Android application runtime is not stable. Normal WHPX boot recorded a Zygote segmentation fault. In the latest TCG debug process snapshot, Zygote and `system_server` were absent even though `app_process*` binaries were present.
5. Android never reported `sys.boot_completed=1`, and no home screen was reached.
6. ADB and FF-GPU guest graphics validation therefore remain blocked.

The evidence does **not** yet identify a definitive root cause. Do not treat SELinux AVC messages, the empty serial log, or the blank `ro.zygote` property alone as a proven cause.

## 8. Next diagnostic actions

Perform these in order and record the output before changing the guest image or repository code.

1. **Finish Zygote init inspection in the guest.** Capture the exact values of `ro.zygote`, `ro.product.cpu.abi`, and `ro.product.cpu.abilist`. Inspect the contents and imports of `/init.rc`, `/system/etc/init/hw/init.rc` (if present), and the relevant `init.zygote*.rc` files. Use targeted `ls` commands rather than unrestricted `find /`, which generated large volumes of AVC output.
2. **Capture the actual Zygote failure.** Inspect available tombstones under `/data/tombstones`, relevant `dmesg` output and init service state. The current `logcat` attempt was denied, so do not rely on it until the access path is understood.
3. **Keep acceleration comparisons isolated.** Use distinct QCOW2 overlays for WHPX and TCG tests, always retaining the original base disk. Record the exact QEMU arguments, boot menu entry and elapsed time for each run.
4. **Test display-only options separately.** Compare normal boot, `Debug nomodeset`, and the documented VESA fallback without simultaneously changing CPU, memory, machine type and disk settings.
5. **Validate ADB only after Android framework boot.** Configure the selected guest build to start `adbd` on TCP 5555 using a supported guest init/build configuration. Confirm `adb devices` reports `device` and `sys.boot_completed` equals `1` before running `scripts/windows/ff-gpu-guest-smoke.ps1`.
6. **Record host hardware identity.** Capture CPU model, Windows build, GPU names, driver versions, DXGI/Vulkan adapter LUIDs and display topology. This is required before making any physical GPU-selection or presentation claim.
7. **Only then test FF-GPU rendering.** A successful Android desktop and ADB smoke test are prerequisites, not proof, for the Express graphics path. Use a compatible guest-side Express driver/client and capture actual renderer/adapter evidence.

## 9. Data preservation and safety

- Preserve the base image `C:\\Android\\Guests\\android-x86_64-9.0-r2.qcow2`.
- Preserve the separate WHPX, TCG and debug-test overlays while investigation is active.
- Do not recreate, truncate or delete the base disk as part of diagnosis.
- Do not attach a physical Windows disk to QEMU for this Android install.
- Do not disable SELinux or manually set `sys.boot_completed` to make the guest appear healthy.
- If a test overlay is discarded later, first confirm it is not the only copy of a needed guest change.

## 10. Related project documentation

- [Windows baseline build](BUILDING_WINDOWS.md)
- [Windows runtime preflight](WINDOWS_RUNTIME_PREFLIGHT.md)
- [Android guest boot and ADB smoke test](ANDROID_GUEST_SMOKE.md)
- [GPU backend and adapter-selection design](GPU_BACKENDS.md)
- [Project status](STATUS.md)
- [Development handoff](DEVELOPMENT_HANDOFF.md)

---

**Acceptance gate remains blocked:** Android must reach a stable desktop, report `sys.boot_completed=1`, and pass ADB-over-TCP checks before this run can be considered a successful Android guest smoke test. FF-GPU Express rendering and physical GPU presentation require separate evidence.

## 11. Upstream Trinity guest-package and launch-contract investigation (2026-12-16)

A follow-up inspection of the official upstream Trinity sources identified a major compatibility gap in the first physical test. The earlier local test used a stock Android-x86 9.0-r2 ISO and a newly created QCOW2 disk, but it did **not** follow the launch configuration documented by Trinity.

### 11.1 Official guest package exists, but guest source remains proprietary

The official Trinity project website states that its guest-side implementation is proprietary, while the guest OS images are distributed. The official `Trinity-Release` GitHub release provides a `Trinity.zip` package containing the emulator executable and guest image pair named `Android_x86_64.iso` and `hda.img`.

Release metadata observed from GitHub:

- Release tag: `Trinity-Release`
- Asset: `Trinity.zip`
- Asset size: 1,046,698,644 bytes (about 998 MiB)
- Asset last updated: 2024-03-22
- Download URL: https://github.com/TrinityEmulator/TrinityEmulator/releases/download/Trinity-Release/Trinity.zip
- Release page: https://github.com/TrinityEmulator/TrinityEmulator/releases/tag/Trinity-Release

The release metadata does not publish a SHA-256 digest for this asset. If downloaded, record a locally calculated SHA-256 and the exact source URL, but do not describe that hash as publisher-verified.

The public guest driver/producer source still has no discoverable repository or versioned ABI specification. The official binary guest images are therefore the practical upstream compatibility artifact; they are not a substitute for guest source code or a public ABI contract.

### 11.2 The documented upstream QEMU launch command

The official Trinity README documents the following Hyper-V/WHPX command-line contract (paths and host-forward bind address can be adapted for local use):

```text
x86_64-softmmu/qemu-system-x86_64.exe
  -accel whpx
  -cpu android64
  -m 4096
  -smp 4
  -machine usb=on
  -device usb-kbd
  -device usb-tablet
  -boot menu=on
  -soundhw hda
  -net nic
  -net user,hostfwd=tcp::5555-:5555
  -device direct-express-pci
  -display sdl
  -hda hda.img
  -cdrom Android_x86_64.iso
```

The first physical test omitted or differed from several important parts of this command:

| Upstream setting | First local test |
| --- | --- |
| `-cpu android64` | No explicit CPU model was selected |
| `-device direct-express-pci` | Custom Direct-Express PCI device was omitted |
| `-machine usb=on` | Used `-machine q35` |
| `-device usb-kbd` and `usb-tablet` | Omitted |
| `-soundhw hda` | Omitted |
| `Android_x86_64.iso` from Trinity release | Used stock Android-x86 9.0-r2 ISO |
| Paired `hda.img` from Trinity release | Created a new 16 GiB QCOW2 disk |

### 11.3 Why the CPU model matters

The local source contains the `android64` CPU model in `target/i386/cpu.c`. Its source comment explicitly says it is a qemu64 variant that exposes the additional SSSE3, SSE4.1 and SSE4.2 instruction sets required for Android's x86_64 ABI. The first test did not request this CPU model.

This is a plausible contributor to the observed Android runtime/Zygote failure, but it has not yet been proven to be the root cause. It must be tested with the official guest image and the documented CPU model before drawing a conclusion.

### 11.4 Why the Direct-Express device matters

The local source registers `direct-express-pci` as a VirtIO PCI wrapper around the `direct-express` VirtIO device. The host device realizes a VirtIO queue and dispatches guest descriptors to the Express transport worker. The official Trinity command includes this device. The first test omitted it, so it did not expose the intended custom guest-to-host transport even if Android booted.

The omission does not by itself prove why Zygote crashed, but it makes that run unsuitable as an end-to-end Express graphics test.

### 11.5 Upstream installation workflow correction

The official Trinity Guest OS Installation Guide says to use GPT in the partition editor, create/write the partition, format ext4, and answer Yes to the installer's boot-option prompts. It recommends rebooting after installation rather than selecting immediate run, because immediate run can initially have a low display resolution.

The earlier local instructions selected No when asked about GPT and created a legacy MBR-style primary partition. That diverged from the official Trinity guide. This is recorded as a procedure deviation, not asserted as the cause of the runtime failure.

### 11.6 Relevant upstream boot-stall report

Official upstream issue [#1, “Stuck at android screen”](https://github.com/TrinityEmulator/TrinityEmulator/issues/1) documents another Windows/Hyper-V Android splash-screen stall. A Trinity maintainer replied that the reported issue might be Hyper-V-related and asked the reporter to try the latest release, noting that the issue had been fixed. The maintainer also discussed reducing guest RAM on a 16 GiB host in that reporter's specific hardware context.

This history shows that guest splash stalls have occurred in the upstream project. It does not prove the same root cause applies to this host.

### 11.7 Revised next test

Before more Android init, SELinux or graphics-console debugging:

1. Check that the local QEMU binary exposes both `android64` in `-cpu help` and `direct-express-pci` in `-device help`.
2. Download the official `Trinity.zip` release asset and inspect its archive entries and uncompressed sizes before extracting. Keep the existing stock ISO, base disk and overlays unchanged.
3. Use the official `Android_x86_64.iso` and matching `hda.img` together. Do not substitute the stock Android-x86 ISO or the locally created generic disk for this compatibility test.
4. Launch the local FF-GPU QEMU binary using the documented upstream device/CPU/machine settings, adding the already validated `-L <repo>\\pc-bios` firmware search path and keeping ADB forwarded to host loopback only.
5. Record whether the official guest reaches its desktop, whether Zygote and `system_server` remain alive, and whether ADB transitions to `device`.
6. Only after basic guest boot succeeds, validate the Express transport and renderer. A visible desktop by itself does not prove guest/host graphics commands are flowing.

This revised test is a compatibility-baseline experiment. It must not overwrite the original guest disk or be presented as a passing FF-GPU end-to-end test until the guest and Express path are actually exercised.

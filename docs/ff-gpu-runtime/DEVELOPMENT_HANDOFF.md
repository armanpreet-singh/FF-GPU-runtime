# FF-GPU Runtime — Development Handoff

**Last updated:** 2026-12-03  
**Repository:** https://github.com/armanpreet-singh/FF-GPU-runtime  
**Active branch:** `main`  
**Latest implementation commit before this handoff update:** `3c7c3c153db3b348f83cd5c87ec90358cf204f53`  
**Project state:** active engineering prototype; no validated FF-GPU Runtime release binary.

This document is the durable continuation record for work on FF-GPU Runtime. Read it at the start of a new chat before proposing or implementing the next chunk. Update it whenever implementation state, commit SHA, CI evidence, blockers or roadmap priorities change.

## 1. Project objective and scope

Build an independent downstream Windows Android runtime based on the imported Trinity Emulator / QEMU source snapshot, with the longer-term target of running Android applications including Garena Free Fire MAX.

GPU support must be vendor-neutral for compatible laptop hardware: NVIDIA, AMD and Intel, including integrated, discrete, hybrid-switchable and (where Windows/driver support permits) external GPUs. An RTX 4050 is one possible test device, not the project boundary.

Long-term goals:

- Explicit and observable selection of the actual render GPU.
- Separate identification of render adapter and presentation/display adapter.
- A robust hybrid-graphics and external-monitor presentation path.
- Reproducible performance instrumentation: FPS, frame-time percentiles/1% lows, CPU/GPU activity, VRAM, temperature and power where available.
- Keyboard, mouse and supported controller input tooling, with a visual mapping editor and versioned JSON profiles, subject to application/publisher rules.
- A maintainable desktop control/editor application.
- Reproducible Windows builds, packaging, updates, rollback and a GPU/OS/driver/guest compatibility matrix.

**Non-goals:** modifying game APKs, bypassing anti-cheat/game-integrity controls, spoofing game signals, evading publisher restrictions, or promising that software can override a laptop's physical MUX, display wiring or firmware limitations.

## 2. Repository and development environment

- GitHub repository: [armanpreet-singh/FF-GPU-runtime](https://github.com/armanpreet-singh/FF-GPU-runtime)
- Main branch: `main`
- Last confirmed main commit before this handoff update: `3c7c3c153db3b348f83cd5c87ec90358cf204f53`
- User's current Windows clone path: `C:\Users\ARMAN-DEV\Downloads\FF-GPU-runtime`
- Host target: Windows x64. The inherited Trinity build uses MSYS2 MinGW x64 and WHPX; the independent GPU diagnostic probes use Visual Studio 2022/CMake/vcpkg.
- New FF-GPU-specific modules should generally use C++20; original imported Trinity/QEMU code remains in its upstream language/style. Python tools should prefer the standard library unless a dependency is justified.
- The project source is a Trinity Emulator/QEMU snapshot, not a clean-room implementation. Preserve upstream copyright headers, license files, submodule references and third-party notices.

**After any GitHub-side commit:** synchronize the user's local clone with:

```powershell
git pull origin main
```

Work has been committed directly to GitHub through the connected GitHub integration. Do not assume the user's local clone contains the latest remote commits until they pull.

## 3. Current technical baseline

### Upstream/runtime foundation

- Imported source: Trinity Emulator / QEMU.
- Root `VERSION` file: `5.0.50`.
- Relevant inherited source areas: `hw/direct-express` and `hw/express-gpu`.
- Inspected Windows renderer path uses GLFW/OpenGL and WGL-specific EGL support.
- No verified general-purpose NVIDIA/AMD/Intel explicit adapter-selection service exists in the inherited QEMU renderer path.
- Windows acceleration target in the inherited build instructions: WHPX.
- Clean/reproducible QEMU build, guest boot and ADB are not yet verified.

### Implemented FF-GPU tools

| Component | Implementation | Current proof / limitation |
| --- | --- | --- |
| DXGI adapter probe | `tools/ff-gpu/adapter-probe/` | Enumerates Windows adapters; reports IDs, LUID, memory and attached outputs. Windows CI build/JSON smoke test passed. Physical laptop tests pending. |
| Vulkan probe | `tools/ff-gpu/vulkan-probe/` | Enumerates Vulkan physical devices, capabilities, heaps, UUIDs and optional Windows LUID. Windows CI build/CLI checks passed. |
| DXGI/Vulkan matcher | `tools/ff-gpu/match-adapters/` | Python standard-library matcher; exact normalized LUID plus vendor/device ID consistency; nine synthetic unit tests passed. No name/index fallback. |
| Vulkan logical-device selection probe | `tools/ff-gpu/vulkan-probe/vulkan_probe.cpp` | `--select-luid HIGH:LOW` selects a unique physical device, creates a minimal `VkDevice`, obtains a graphics queue and destroys the device. Windows CI compilation and CLI/invalid-argument checks passed; physical GPU execution is pending. |
| Vulkan surface/presentation probe | `tools/ff-gpu/vulkan-probe/vulkan_present_probe.cpp` | Creates a Win32 surface/swapchain and submits/presents a one-frame clear. Chunk 6 adds capability-driven transfer-clear or color-attachment render-pass paths; Windows CI passed in run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356), while physical display validation is pending. |

### Explicitly not implemented yet

- A standalone Win32 Vulkan surface/swapchain diagnostic is implemented. Chunk 6 adds a color-attachment render-pass fallback when transfer-destination usage is unavailable but the surface and chosen format support color attachments. Windows CI passed in run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356); physical display verification remains outstanding.
- No Vulkan renderer integrated into QEMU/Trinity.
- No runtime GPU preference UI or Auto/fallback policy.
- No demonstrated actual render-adapter or presentation-adapter telemetry.
- No multi-vendor physical test matrix.
- No validated Free Fire MAX boot/gameplay compatibility.
- No FF-GPU keymapping editor, profile engine, performance HUD or release package.

Do not describe the current code as a working GPU-accelerated Free Fire emulator. CI build/CLI success for the standalone Win32 presentation probe does not establish visual output or physical adapter/display routing. QEMU integration remains unimplemented.

## 4. Completed development chunks and evidence

### Repository foundation and project identity

- `deba20f` — imported source snapshot/orphan-branch baseline.
- `eb0a721` — restored original ignore rules.
- `cac74cf` — FF-GPU project identity, architecture/status/roadmap/build/upstream docs, contribution guidance and GitHub templates.
- `79cd1cd` — broadened GPU scope to compatible Intel, AMD and NVIDIA laptop GPUs; added backend design notes.

### GPU discovery, correlation and selection

1. **Chunk 1 — DXGI adapter inventory**
   - `b041097` — first DXGI adapter probe and Windows CI workflow.
   - `d0ea1bf` — portability/include and compile-definition cleanup.
   - `7f74a07` — corrected remaining RTX-only wording and made scope vendor-neutral.
   - `12dd7c8` — documented successful DXGI CI.
   - CI run: [47076341169](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47076341169).

2. **Chunk 2 — Vulkan physical-device inventory**
   - `c340a50` — Vulkan physical-device probe, CMake/vcpkg setup and Windows CI.
   - Reports device identity/properties, API/driver version, type, memory heaps, queues, UUIDs and optional Windows LUID.
   - CI run: [47077979459](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47077979459).

3. **Chunk 3 — DXGI/Vulkan LUID matcher**
   - `d913305` — Python standard-library matcher, nine unit tests and Windows CI.
   - `3fc1788` — documented successful matcher CI and updated status/roadmap/README.
   - CI run: [47078838344](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47078838344).
   - Matching policy: require a valid normalized 64-bit Windows LUID and agreeing vendor/device IDs. Missing/invalid LUIDs, duplicate identities and conflicts are reported. Never infer identity from names or list order.

4. **Chunk 4 — LUID-directed Vulkan logical-device creation**
   - `3fcbb7a` — added `--select-luid HIGH:LOW`, exact unique LUID selection, graphics queue family selection, minimal `vkCreateDevice`, `vkGetDeviceQueue` validation and JSON/text result reporting.
   - `367fe55` — updated project README, status, roadmap and backend notes.
   - `f9fdd8e` — fixed the Windows workflow smoke-test exit handling and guarded Windows macro definitions.
   - Successful CI run: [47080438909](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47080438909).
   - Build, `--help` and invalid-LUID syntax/exit-code smoke tests passed.
   - An earlier attempt failed in the PowerShell smoke-test wrapper after the C++ build succeeded; the wrapper was corrected and the later run passed.

5. **Chunk 5 — Win32 Vulkan surface/swapchain diagnostic present**
   - Added `tools/ff-gpu/vulkan-probe/vulkan_present_probe.cpp` and `ff-gpu-vulkan-present-probe.exe`.
   - `--luid HIGH:LOW` selects exactly one physical device with the requested valid Windows LUID.
   - Creates a Win32 window and `VK_KHR_win32_surface` surface; requires `VK_KHR_surface` and `VK_KHR_swapchain`.
   - Queries graphics and surface-present support independently, prefers one queue family supporting both, and requests two queue families with concurrent swapchain sharing if needed.
   - Creates a FIFO swapchain and acquires one image. Chunk 6 makes the clear path capability-driven: transfer destination is preferred, while a color-attachment render-pass clear is used when the surface and selected format support it.
   - Reports surface/swapchain/submit/present stages, queue-family indices, image count and extent.
   - JSON reports `clear_method` as `transfer_clear` or `color_attachment_render_pass`; neither path has been physically tested here.
   - Initial CI run [47082939737](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47082939737) built both executables and passed CLI help/invalid-LUID checks. The capability-fallback update passed Windows CI run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356), including CMake configure, both executable builds and CLI smoke tests.
   - Physical display and visual confirmation remain pending.

6. **Chunk 6 — Vulkan swapchain usage fallback**
   - `3c7c3c1` — added capability-driven swapchain clear selection to `vulkan_present_probe.cpp`.
   - Prefer `VK_IMAGE_USAGE_TRANSFER_DST_BIT` and the existing transfer clear.
   - If transfer destination is unavailable, require `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` on the surface and `VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT` for the selected format's optimal tiling, then create a render pass, image view and framebuffer and clear through the render-pass load operation.
   - JSON reports `clear_method`: `transfer_clear` or `color_attachment_render_pass`.
   - Cleanup destroys framebuffer, image view and render pass before swapchain/device destruction.
   - CI run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356) is in progress; this is build/CLI coverage only, not physical GPU validation.
   - Physical testing must verify the selected clear method and visible output on available hardware.

### Known inherited CI failure

The separate inherited Trinity/QEMU CI job has failed during MSYS2 environment setup, before QEMU compilation. Previous logs identified legacy package names unavailable in the current MSYS2 repositories (including `mingw-w64-x86_64-tools-git`, `mingw-w64-x86_64-winstorecompat-git`, `mingw-w64-x86_64-libmangle-git` and `mingw-w64-x86_64-glfw`). Do not confuse this old upstream build-system/environment failure with the passing FF-GPU diagnostic tool workflows. The QEMU build must be repaired or migrated as a separate engineering task.

## 5. Current local validation procedure

After syncing `main`, from PowerShell at the repository root:

### Build the DXGI probe

```powershell
cmake -S tools/ff-gpu/adapter-probe -B build/ff-gpu-adapter-probe -A x64
cmake --build build/ff-gpu-adapter-probe --config Release
```

### Build the Vulkan probe

Set `VCPKG_ROOT` to your vcpkg installation if not already set:

```powershell
cmake -S tools/ff-gpu/vulkan-probe -B build/ff-gpu-vulkan-probe -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/ff-gpu-vulkan-probe --config Release
```

### Run the Win32 Vulkan presentation probe

Use the exact LUID from the matched report:

```powershell
.\\build\\ff-gpu-vulkan-probe\\Release\\ff-gpu-vulkan-present-probe.exe --luid 0x12345678:0x9ABCDEF0 --json
```

The command opens a temporary Win32 window and attempts one clear-and-present frame. A zero exit code means Vulkan accepted the submit/present operations; visually confirm the clear frame appeared on the intended screen. Repeat with internal and external displays separately.

### Capture same-session inventories and match adapters

```powershell
.\build\ff-gpu-adapter-probe\Release\ff-gpu-adapter-probe.exe --json > dxgi-report.json
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --json > vulkan-report.json
python tools/ff-gpu/match-adapters/match_adapters.py --dxgi dxgi-report.json --vulkan vulkan-report.json --output gpu-match-report.json
```

Add `--strict` to the matcher to return non-zero if any record is unmatched, ambiguous or identity-conflicting.

### Test logical-device creation on a matched adapter

Copy the exact LUID from a unique matched record in the two JSON reports:

```powershell
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --select-luid 0x12345678:0x9ABCDEF0 --json
```

Replace the sample LUID. A successful output means the selected Vulkan physical device created a minimal logical device and returned a non-null graphics queue; it still does not prove surface/swapchain support or rendering.

### Run matcher unit tests

```powershell
python -m unittest discover -s tools/ff-gpu/match-adapters/tests -v
```

### Physical test data to record

Capture and retain (remove personal paths/account details before sharing):

- DXGI JSON report, Vulkan JSON report and matcher JSON output.
- The result of `--select-luid` for each uniquely matched hardware adapter.
- GPU model/vendor/device IDs, driver version, Windows build and laptop power mode.
- Whether each display is internal or external, which port is used, and whether the observed render/presentation path changes.
- Any Vulkan error/result and the full relevant console output.

Run on available Intel, AMD and NVIDIA hardware before making a multi-vendor support claim. If only one machine is available, record that honestly and do not extrapolate.

## 6. Full project roadmap

The roadmap is split into engineering phases. Completion must be evidence-based; a CI build is not equivalent to physical hardware validation.

### Phase 0 — Establish the inherited baseline

- [x] Import the Trinity/QEMU source snapshot into the FF-GPU Runtime repository.
- [x] Preserve upstream license and source files in the imported tree.
- [ ] Verify submodule checkout from a clean clone.
- [ ] Reproduce the Windows MSYS2 MinGW x64 build.
- [ ] Boot the Android guest and establish ADB access.
- [ ] Record the exact guest image, API level, ABI list and fingerprint.

**Exit criteria:** reproducible Windows build and stable guest boot, with setup steps/logs recorded.

### Phase 1 — Multi-vendor GPU discovery and backend decision

- [x] Add standalone DXGI adapter inventory with text and JSON output.
- [x] Pass Windows DXGI utility build/JSON smoke-test workflow.
- [x] Add standalone Vulkan physical-device inventory with text and JSON output.
- [x] Pass Windows Vulkan configure/build/CLI smoke-test workflow.
- [x] Add LUID-directed Vulkan logical-device creation and graphics-queue retrieval to the diagnostic probe; Windows CI build/CLI checks passed, physical GPU test pending.
- [x] Implement DXGI/Vulkan LUID matcher with nine synthetic tests; Windows CI passed.
- [ ] Validate matcher against physical NVIDIA, AMD and Intel laptop reports.
- [ ] Record device IDs, stable LUID/UUID values, drivers, memory and supported features.
- [ ] Validate logical-device creation on physical Intel, AMD and NVIDIA GPUs.
- [x] Add a standalone Win32 Vulkan surface/swapchain clear-and-present diagnostic to the probe project (CI build/CLI validation pending; physical display test pending).
- [ ] Evaluate full rendering-device integration with Vulkan and/or Direct3D.
- [ ] Document inherited OpenGL/WGL constraints and determine fallback support.
- [ ] Define Auto and user-preferred adapter policies with clear fallback/error reporting.
- [ ] Separate render-device identity from presentation/display-device identity.

**Exit criteria:** enumerate adapters, correlate DXGI/Vulkan records where valid, create a renderer on a selected supported device, and log proof of the actual device. Do not claim broad vendor support until Intel, AMD and NVIDIA validation is complete.

### Phase 2 — Hybrid-graphics and display-path diagnosis

- [ ] Identify internal-panel and external-display routing on each test laptop.
- [ ] Measure render adapter versus presentation adapter.
- [ ] Test cross-adapter copy/presentation behaviour.
- [ ] Compare internal-panel and external-monitor runs under controlled conditions.
- [ ] Document physical MUX limitations and OS/vendor-driver dependencies.

**Exit criteria:** repeatable report showing which adapter renders, which adapter presents and how the display path affects performance.

### Phase 3 — Performance instrumentation

- [ ] Define timestamp and frame-sampling strategy.
- [ ] Report average FPS and frame-time percentiles, including 1% low methodology.
- [ ] Capture CPU per-core load, GPU engine activity and VRAM.
- [ ] Capture temperature and power where supported by hardware/driver.
- [ ] Export machine-readable benchmark results with environment metadata.

**Exit criteria:** comparable benchmark runs with documented settings; do not infer health/performance from one utilization number.

### Phase 4 — Android and target-application compatibility

- [ ] Pin a supported guest image and its version/API/ABI.
- [ ] Validate guest boot, graphics, networking and ADB.
- [ ] Test official application installation, launch, login and gameplay as separate checks.
- [ ] Record failures and compatibility limits without modifying application packages or game-integrity mechanisms.

**Exit criteria:** documented compatibility matrix. Android boot alone does not prove target application compatibility.

### Phase 5 — Input engine and mapping profiles

- [ ] Define host-to-guest input event contract.
- [ ] Implement keyboard, mouse and supported controller bindings.
- [ ] Define normalized coordinate and window-scaling behaviour.
- [ ] Specify versioned JSON profile schema and validation.
- [ ] Add profile backup, import/export and schema migration tests.

**Exit criteria:** repeatable input across supported window sizes and profiles, subject to applicable game rules.

### Phase 6 — Editor and runtime controls

- [ ] Choose desktop UI technology after input/configuration interfaces stabilise.
- [ ] Add visual mapping editor with drag/drop placement.
- [ ] Add rebind, tap/hold, sensitivity and profile controls.
- [ ] Display runtime and performance diagnostics.
- [ ] Test persistence and recovery from invalid profile files.

**Exit criteria:** users can edit, validate, save and restore profiles without manually editing JSON.

### Phase 7 — Packaging and maintenance

- [ ] Complete file-level and submodule license inventory.
- [ ] Define independent runtime and guest-application update policies.
- [ ] Add reproducible packaging and release checks.
- [ ] Establish compatibility matrix across GPU vendors, host OS, drivers and guest images.
- [ ] Evaluate newer QEMU base in a separate branch after inherited baseline is reproducible.

**Exit criteria:** documented installation, update, rollback and support procedures.

## 7. Immediate priorities and recommended next chunk

Keep these two tracks distinct:

**First: hardware evidence.** Run the DXGI and Vulkan inventories on the user's laptop, match them by LUID, and test `--select-luid` on each compatible adapter. This is the next highest-value validation because GitHub-hosted CI cannot prove the local GPU driver will create a device. Test on more than one vendor when hardware is available.

**Next validation chunk: run the existing diagnostics on real Windows hardware.** Generate DXGI/Vulkan inventories and a LUID match report, then run logical-device selection and the presentation probe with each unique LUID. Record the JSON output including `clear_method`, visual confirmation, internal/external display connection, GPU driver and Windows build. GitHub CI is not physical Vulkan WSI evidence. Where hardware exposes both usage paths, test both; otherwise record the capabilities returned by the driver.

After physical WSI validation, inspect Trinity's guest/host graphics protocol, resource-transfer path and synchronization model. Define a narrow backend integration boundary before attempting QEMU renderer changes; do not assume Vulkan can replace the inherited OpenGL/WGL renderer as a drop-in. Keep requested render adapter separate from the adapter that presents to the target display.

After the smoke renderer, evaluate a narrow FF-GPU Vulkan backend integration boundary around the inherited guest graphics protocol. Do not assume that replacing host OpenGL calls with Vulkan is a drop-in change; inspect the guest/host graphics protocol, resource transfer, synchronization and feature requirements first.

## 8. Design constraints and implementation guardrails

- Match Windows adapters to Vulkan devices by exact valid LUID. Verify vendor/device IDs as an additional consistency check.
- No fallback to names or enumeration indices for cross-API identity.
- Treat absent/invalid LUID, duplicate identity or ID disagreement as an explicit diagnostic, not a guessed match.
- Keep render adapter and presentation adapter as separate identities.
- Device creation is not the same as surface/swapchain creation, rendering, presentation or QEMU integration; state exactly which gate has passed.
- Do not claim Intel/AMD/NVIDIA compatibility without tests on those devices.
- Keep the project vendor-neutral; avoid RTX 4050-only code paths or assumptions.
- Respect physical MUX/display routing and driver limitations; no software promise can rewire laptop display outputs.
- Keep official app distribution and game integrity intact. Input tools must be reviewed against publisher policy.
- Preserve Trinity/QEMU and third-party licensing notices.

## 9. Chat continuation instructions

When continuing this project in a new chat:

1. Open this handoff file first: [DEVELOPMENT_HANDOFF.md](DEVELOPMENT_HANDOFF.md).
2. Check the current GitHub `main` branch head; do not assume the SHA in this document is still the latest after future work.
3. Read the current README, STATUS, ROADMAP and GPU_BACKENDS docs, plus the README for the component being modified.
4. Inspect existing code before editing. Preserve upstream changes and avoid rewriting files wholesale without need.
5. Continue chunk by chunk. Make real repository commits and update CI/docs/handoff together. Do not merely provide hypothetical code when direct repository tools are available.
6. After each commit, report the commit SHA, files changed, test outcome, CI run and any unverified hardware behaviour.
7. Ask the user to run `git pull origin main` after remote commits.
8. Never say local hardware tests passed unless the user has supplied evidence. Keep incomplete work clearly marked.
9. Update this handoff after every meaningful milestone, including the new main SHA, commit history, CI results, completed checklist items, blockers and next step.

### Chunk 5 follow-up and acceptance

- [x] Confirm the Windows CI build and CLI smoke tests for the presentation executable pass (run 47082939737).
- [ ] Run the presentation probe with a matched LUID on a physical Windows laptop.
- [ ] Visually verify that the diagnostic clear frame is displayed.
- [ ] Repeat on internal and external displays and record routing differences.
- [x] Implement capability-driven color-attachment render-pass fallback (Windows CI passed in run 47084440356).
- [ ] Exercise transfer-clear and color-attachment paths on physical hardware where each is supported.
- [ ] Validate at least one Intel, one AMD and one NVIDIA system before making a vendor-neutral support claim.

### Chunk 6 follow-up and acceptance

- [x] Select transfer clear when surface advertises `VK_IMAGE_USAGE_TRANSFER_DST_BIT`.
- [x] Fall back to a render-pass clear only when surface advertises `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and the format supports optimal-tiling color attachment.
- [x] Report the selected `clear_method` in JSON.
- [x] Add destruction of render-pass fallback objects in dependency-safe order.
- [x] Pass updated Windows CI build/CLI workflow (run 47084440356).
- [ ] Physically validate swapchain creation, clear submission, presentation and visible output.
- [ ] Confirm no Vulkan validation-layer errors for both clear paths on representative GPUs.

### Ready-to-paste prompt for a new chat

```text
Continue my FF-GPU Runtime project from the GitHub repository
armanpreet-singh/FF-GPU-runtime.

First read docs/ff-gpu-runtime/DEVELOPMENT_HANDOFF.md, then inspect the
current main branch head and the linked README, STATUS, ROADMAP and
GPU_BACKENDS documents. Treat the handoff as the continuity record, but
verify current repository state before making changes.

Continue chunk by chunk and commit implementation directly to my connected
GitHub repository. Keep support vendor-neutral for compatible NVIDIA, AMD
and Intel laptop GPUs (integrated/discrete/hybrid), do not assume RTX 4050
only. Preserve Trinity/QEMU attribution/licensing. Do not claim features or
hardware tests that are not proven.

Current recorded state: DXGI inventory, Vulkan inventory, LUID matcher
(9 passing tests), LUID-directed Vulkan logical-device/graphics-queue probe,
and standalone Win32 Vulkan presentation probe are implemented in source.
The presentation probe supports a transfer-destination clear and a guarded
color-attachment render-pass fallback, with `clear_method` in JSON. Device-
selection CI passed in run 47080438909 and the initial presentation-probe CI
passed in run 47082939737. The fallback update passed Windows CI run 47084440356; physical GPU/display validation is still outstanding. No physical GPU/display
test, QEMU renderer integration, Android guest boot or Free Fire MAX
compatibility has been proven.

Recommended next work: confirm the fallback CI result, then run DXGI/Vulkan
inventory, LUID matching, logical-device selection and presentation on a
physical Windows laptop. Visually confirm the clear frame, record selected
`clear_method`, and compare internal/external displays. Afterwards inspect
the inherited guest/host graphics protocol before planning QEMU renderer
integration. Update docs, tests, CI and this handoff after each milestone. Report commit SHAs and ask me to run git pull origin
main after remote commits.
```

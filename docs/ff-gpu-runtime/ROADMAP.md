# Development Roadmap

This roadmap is a sequence of engineering gates, not a list of completed features. Items move to **Done** only after implementation and evidence are recorded. GPU support is vendor-neutral; an RTX 4050 is one possible test device, not a project requirement.

## Phase 0 — Establish the inherited baseline

**Status: source snapshot imported; runtime validation pending.**

- [x] Import the Trinity/QEMU source snapshot into the FF-GPU Runtime repository.
- [x] Preserve upstream license and source files in the imported tree.
- [ ] Verify submodule checkout from a clean clone.
- [ ] Reproduce the Windows MSYS2 MinGW x64 build.
- [ ] Boot the Android guest and establish ADB access.
- [ ] Record the exact guest image, API level, ABI list and fingerprint.

**Exit criteria:** a reproducible build and stable guest boot, with setup steps and logs recorded.

## Phase 1 — Multi-vendor GPU discovery and backend decision

- [x] Add a standalone DXGI adapter inventory utility with text and JSON output.
- [x] Add a Windows CI workflow that compiled and smoke-tested the DXGI utility.
- [x] Add a standalone Vulkan physical-device inventory utility with text and JSON output.
- [ ] Build and validate the Vulkan utility in GitHub Actions.
- [ ] Run DXGI and Vulkan probes on physical NVIDIA, AMD and Intel laptops.
- [ ] Match devices by valid DXGI/Vulkan adapter LUIDs.
- [ ] Record device IDs, stable LUID/UUID values, drivers, memory and supported features.
- [ ] Evaluate explicit rendering-device selection with Vulkan and/or Direct3D.
- [ ] Document constraints of inherited OpenGL/WGL and determine fallback support.
- [ ] Define Auto and user-preferred adapter policies with clear fallback/error reporting.
- [ ] Separate render-device identity from presentation/display-device identity.

**Exit criteria:** enumerate available adapters, correlate DXGI and Vulkan records where valid, create a renderer on a selected supported device, and log proof of the actual device. Do not claim broad vendor support until Intel, AMD and NVIDIA validation is complete.

## Phase 2 — Hybrid-graphics and display-path diagnosis

- [ ] Identify internal-panel and external-display routing on each test laptop.
- [ ] Measure render adapter versus presentation adapter.
- [ ] Test cross-adapter copy/presentation behaviour.
- [ ] Compare internal-panel and external-monitor runs under controlled conditions.
- [ ] Document physical MUX limitations and OS/vendor-driver dependencies.

**Exit criteria:** a repeatable report explains which adapter renders, which adapter presents, and how the display path affects performance.

## Phase 3 — Performance instrumentation

- [ ] Define a timestamp and frame-sampling strategy.
- [ ] Report average FPS and frame-time percentiles, including 1% low methodology.
- [ ] Capture CPU per-core load, GPU engine activity and VRAM.
- [ ] Capture temperature and power where supported by the hardware/driver.
- [ ] Export machine-readable benchmark results with environment metadata.

**Exit criteria:** comparable benchmark runs with documented settings and no reliance on a single utilization percentage.

## Phase 4 — Android and target-application compatibility

- [ ] Pin a supported guest image and its version/API/ABI.
- [ ] Validate guest boot, graphics, networking and ADB.
- [ ] Test official application installation, launch, login and gameplay as separate checks.
- [ ] Record failures and compatibility limitations without modifying application packages or game-integrity mechanisms.

**Exit criteria:** a documented compatibility matrix. Compatibility is not assumed from Android boot alone.

## Phase 5 — Input engine and mapping profiles

- [ ] Define the host-to-guest input event contract.
- [ ] Implement keyboard, mouse and supported controller bindings.
- [ ] Define normalized coordinate and window-scaling behaviour.
- [ ] Specify a versioned JSON profile schema and validation.
- [ ] Add profile backup, import/export and schema migration tests.

**Exit criteria:** repeatable input behaviour across supported window sizes and profiles, subject to applicable game rules.

## Phase 6 — Editor and runtime controls

- [ ] Choose the desktop UI technology after the input/configuration interfaces stabilise.
- [ ] Add a visual mapping editor with drag/drop placement.
- [ ] Add rebind, tap/hold, sensitivity and profile controls.
- [ ] Display runtime and performance diagnostics.
- [ ] Test persistence and recovery from invalid profile files.

**Exit criteria:** users can edit, validate, save and restore profiles without manually editing JSON.

## Phase 7 — Packaging and maintenance

- [ ] Complete a file-level and submodule license inventory.
- [ ] Define independent runtime and guest-application update policies.
- [ ] Add reproducible packaging and release checks.
- [ ] Establish a compatibility matrix across GPU vendors, host OS, drivers and guest images.
- [ ] Evaluate a newer QEMU base in a separate branch after the inherited baseline is reproducible.

**Exit criteria:** documented installation, update, rollback and support procedures.

## Priority rule

First make baseline runtime builds reproducible, then validate the two GPU inventories and their device correlation. Only after those facts are reliable should the project change the actual rendering backend or add runtime adapter preferences.

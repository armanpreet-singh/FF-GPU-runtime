# Development Roadmap

This roadmap is a sequence of engineering gates, not a list of completed features. Items move to **Done** only after implementation and evidence are recorded.

## Phase 0 — Establish the inherited baseline

**Status: source snapshot imported; runtime validation pending.**

- [x] Import the Trinity/QEMU source snapshot into the FF-GPU Runtime repository.
- [x] Preserve upstream license and source files in the imported tree.
- [ ] Verify submodule checkout from a clean clone.
- [ ] Reproduce the Windows MSYS2 MinGW x64 build.
- [ ] Boot the Android guest and establish ADB access.
- [ ] Record the exact guest image, API level, ABI list and fingerprint.

**Exit criteria:** a reproducible build and stable guest boot, with setup steps and logs recorded.

## Phase 1 — GPU visibility and display-path diagnosis

- [ ] Add host OpenGL vendor, renderer and version logging.
- [ ] Record NVIDIA driver, Windows version and host executable identity.
- [ ] Correlate renderer selection with Windows GPU-engine telemetry.
- [ ] Document laptop display routing and whether the external output is connected to the dGPU.
- [ ] Run internal-panel versus external-display comparisons under controlled conditions.

**Exit criteria:** a repeatable report that identifies the actual rendering adapter and quantifies display-path differences.

## Phase 2 — Performance instrumentation

- [ ] Define a timestamp and frame-sampling strategy.
- [ ] Report average FPS and frame-time percentiles, including 1% low methodology.
- [ ] Capture CPU per-core load, GPU engine activity and VRAM.
- [ ] Capture temperature and power where supported by the hardware/driver.
- [ ] Export machine-readable benchmark results with environment metadata.

**Exit criteria:** comparable benchmark runs with documented settings and no reliance on a single utilization percentage.

## Phase 3 — Android and target-application compatibility

- [ ] Pin a supported guest image and its version/API/ABI.
- [ ] Validate guest boot, graphics, networking and ADB.
- [ ] Test official application installation, launch, login and gameplay as separate checks.
- [ ] Record failures and compatibility limitations without modifying application packages or game-integrity mechanisms.

**Exit criteria:** a documented compatibility matrix. Compatibility is not assumed from Android boot alone.

## Phase 4 — Input engine and mapping profiles

- [ ] Define the host-to-guest input event contract.
- [ ] Implement keyboard, mouse and supported controller bindings.
- [ ] Define normalized coordinate and window-scaling behaviour.
- [ ] Specify a versioned JSON profile schema and validation.
- [ ] Add profile backup, import/export and schema migration tests.

**Exit criteria:** repeatable input behaviour across supported window sizes and profiles, subject to applicable game rules.

## Phase 5 — Editor and runtime controls

- [ ] Choose the desktop UI technology after the input/configuration interfaces stabilise.
- [ ] Add a visual mapping editor with drag/drop placement.
- [ ] Add rebind, tap/hold, sensitivity and profile controls.
- [ ] Display runtime and performance diagnostics.
- [ ] Test persistence and recovery from invalid profile files.

**Exit criteria:** users can edit, validate, save and restore profiles without manually editing JSON.

## Phase 6 — Packaging and maintenance

- [ ] Complete a file-level and submodule license inventory.
- [ ] Define independent runtime and guest-application update policies.
- [ ] Add reproducible packaging and release checks.
- [ ] Establish a compatibility matrix for host OS, GPU driver and guest image.
- [ ] Evaluate a newer QEMU base in a separate branch after the inherited baseline is reproducible.

**Exit criteria:** documented installation, update, rollback and support procedures.

## Priority rule

Do not build the editor or updater ahead of the baseline GPU and guest validation. First establish which code path is running, which GPU is rendering, and whether the Android guest is compatible with the target workload.

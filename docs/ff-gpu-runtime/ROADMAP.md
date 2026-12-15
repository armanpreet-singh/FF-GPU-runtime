# Development Roadmap

**Continuation record:** The [development handoff](DEVELOPMENT_HANDOFF.md) contains the complete project context, commit/CI history, current implementation boundaries and a ready-to-paste prompt for continuing in a new chat.

This roadmap is a sequence of engineering gates, not a list of completed features. Items move to Done only after implementation and evidence are recorded. GPU support is vendor-neutral; an RTX 4050 is one possible test device, not a project requirement.



## Current Express protocol hardening checkpoint

- Latest integrated main: Chunk 242, PR #197, merge commit `35d4fa9ca7db4e619429d0896be1a3b09cd70586`.
- Chunk 242 exact-head Express host-contract [49585359891](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49585359891), MergeGuard [49585359787](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49585359787), Windows Trinity/QEMU [49585359790](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49585359790), post-merge Express host-contract [49588435451](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49588435451) and post-merge Windows Trinity/QEMU [49588435659](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49588435659) all passed.
- Active unit: Chunk 243, branch `chunk-243-bounded-egl-client-wait-sync-payload`, hardening `FUNID_eglClientWaitSync` (function ID 10018). It decodes the fixed 28-byte display/sync/flags/timeout record with a C99 `memcpy` decoder and materializes only the required input prefix.
- Chunk 243 also validates the separate return descriptor for a complete four-byte `EGLint` output before making the backend call, then writes only that scalar result. This avoids the prior output-sized temporary allocation and full declared-length guest copy. Existing wait/timeout/result mapping remains unchanged.
- Its standalone contract passed 31 strict C99 and ASan/UBSan checks; local CMake/CTest passed 1/1. PR #198 exact-head MergeGuard [49593393160](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49593393160) passed; Express host-contract [49593393147](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49593393147) and Windows Trinity/QEMU [49593393164](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49593393164) are running. The PR is open and not merged.
- The guest-side producer ABI, Android runtime and physical GPU rendering remain unverified.

## Phase 0 — Establish the inherited baseline

**Status: clean Windows x64 QEMU build reproduced in CI; Android guest/runtime validation pending.**

- [x] Import the Trinity/QEMU source snapshot into the FF-GPU Runtime repository.
- [x] Preserve upstream license and source files in the imported tree.
- [x] Verify pinned libslirp submodule checkout and revision from a clean CI clone.
- [x] Reproduce the Windows MSYS2 UCRT64 build with current package names and confirm the full x86_64-softmmu compile/link in CI (run [47115884918](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47115884918)).
- [x] Run QEMU version, machine-list, and qemu-img CLI smoke checks and upload the seven-day diagnostic artifact (run [47118116320](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47118116320)).
- [ ] Pass the Chunk 24 local/CI Windows host preflight report.
- [ ] Boot the Android guest and establish ADB access.
- [ ] Record the exact guest image, API level, ABI list and fingerprint.

**Exit criteria:** a reproducible build and stable guest boot, with setup steps and logs recorded.

## Phase 1 — Multi-vendor GPU discovery and backend decision

- [x] Add a standalone DXGI adapter inventory utility with text and JSON output.
- [x] Add and pass the Windows DXGI utility build/JSON smoke-test workflow.
- [x] Add a standalone Vulkan physical-device inventory utility with text and JSON output.
- [x] Add and pass the Windows Vulkan utility configure/build/CLI smoke-test workflow.
- [x] Add LUID-directed Vulkan logical-device creation and graphics-queue retrieval to the diagnostic probe (Windows CI build/CLI validation passed; physical GPU test pending).
- [x] Implement a DXGI/Vulkan LUID matcher with synthetic tests (Windows CI passed; nine tests).
- [x] Add a read-only selection-readiness evaluator for explicit, exact-LUID Vulkan candidates; runtime selection remains unimplemented.
- [x] Add an opt-in LUID-bound runner that invokes the standalone Vulkan probe and verifies its selected device/queue report; mock-driven Windows CI passed in run [47164175894](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47164175894), physical GPU run outstanding.
- [ ] Validate the matcher against physical NVIDIA, AMD and Intel laptop reports.
- [ ] Record device IDs, stable LUID/UUID values, drivers, memory and supported features.
- [ ] Validate logical-device creation on physical Intel, AMD and NVIDIA GPUs.
- [x] Add standalone Win32 Vulkan surface/swapchain diagnostic that clears and presents one swapchain image (Windows CI build/CLI checks passed; physical display validation pending).
- [x] Add an opt-in LUID-bound wrapper for the native Win32 Vulkan presentation probe; mock-driven Windows CI passed in run [47169091840](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47169091840) (18 new tests; 32 combined runner tests), while physical visual/display verification remains outstanding.
- [x] Add a cross-report Vulkan evidence-pack validator that joins inventory, readiness, device-creation and presentation evidence by exact hashes, LUID and PCI IDs; 16 new tests and all 48 combined Vulkan validation tests passed in [run 47265703454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703454).
- [x] Add a one-command host capture runner that invokes DXGI, Vulkan, WGL and optional display-topology probes with one session ID, validates returned metadata and assembles a per-session report (Chunk 45 implementation committed; Windows CI validation pending).
- [x] Add an integrity/provenance capture manifest beside each one-command host inventory: executable and report SHA-256, QEMU-log hash, aggregate hash, UTC capture boundaries and monotonic elapsed durations (Chunk 46 fully passed host-inventory run [47317389665](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389665) and full Windows Trinity/QEMU run [47317389845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389845)).
- [x] Add an offline capture-manifest verifier for stored artifact hashes, probe/aggregate provenance cross-checks and optional external executable/QEMU-log re-hashing (Chunk 47 implementation committed; validation pending).
- [ ] Run the Win32 Vulkan presentation probe on physical Intel, AMD and NVIDIA display configurations.
- [x] Add a color-attachment render-pass fallback when the surface and chosen format support color attachments (Windows CI build/CLI validation passed in run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356); physical validation pending).
- [x] Inspect and document the imported host-side Express graphics call flow and backend constraints ([GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md)); matching guest-side producer ABI remains to be located.
- [ ] Locate and pin the guest-side Express driver/client ABI and compare its function IDs/structures with the host implementation.
- [x] Define a versioned C99 context-lifecycle boundary while preserving the existing guest protocol (legacy OpenGL/WGL provider only; full renderer abstraction remains pending).
- [ ] Evaluate a Vulkan/Direct3D or GL-to-explicit-API strategy against the required EGL/GLES extensions, graphic-buffer sharing and synchronization.
- [x] Separate the inherited renderer's core/ARB DSA, complete EXT entry-point and bind-to-edit fallback gates; validate GL version parsing, exact extension tokens, missing-entry-point rejection and the core-only fallback (Chunk 49 merged and fully validated).
- [x] Guard WGL bootstrap against invalid `wglGetProcAddress` sentinel values, require exact pixel-format/pbuffer extension and entry-point prerequisites, report the runtime capability snapshot, and preserve explicit legacy context fallback (Chunk 50 merged; PR host-contract and full Windows build/smoke/runtime-preflight passed).
- [x] Extract the WGL bootstrap capability policy into a QEMU-independent C99 evaluator with tri-state extension evidence and a table-driven matrix for required and optional extension/function groups (Chunk 51 merged through PR #4; host-contract and full Windows build/smoke/runtime-preflight passed).
- [x] Add explicit renderer-thread startup states and make GLFW/window/backend bootstrap failures terminate the waiting context initializer instead of leaving it in an unbounded wait; validate the pure C99 transition contract (Chunk 52 merged through PR #5; host-contract and full Windows Trinity/QEMU PR workflows passed).
- [x] Make WGL display/config initialization return explicit status, validate dummy-window/DC/pixel-format/context prerequisites, clean partial initialization resources and propagate WGL display failure into the startup handshake (Chunk 53 implementation submitted; CI pending).
- [ ] Document constraints of inherited OpenGL/WGL and determine fallback support.
- [ ] Define Auto and user-preferred adapter policies with clear fallback/error reporting.
- [ ] Separate render-device identity from presentation/display-device identity.

**Exit criteria:** enumerate available adapters, correlate DXGI and Vulkan records where valid, create a renderer on a selected supported device, and log proof of the actual device. Do not claim broad vendor support until Intel, AMD and NVIDIA validation is complete.

**Selection policy checkpoint:** the read-only evaluator can identify a candidate for the standalone Vulkan probe only. It does not define a runtime Auto policy, choose a default GPU, select the inherited WGL renderer, or resolve presentation routing.

## Phase 2 — Hybrid-graphics and display-path diagnosis

- [x] Capture active Windows desktop source-to-target display paths using QueryDisplayConfig and correlate source/target adapter LUIDs to DXGI inventory (Chunk 36; native MSVC/JSON CI passed in [47268339642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268339642), host-inventory Python CI passed in [47268225355](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268225355); physical laptop validation pending).
- [x] Map a supplied HWND or PID's selected window to its dominant Windows monitor, then correlate the monitor GDI source name to active display paths and DXGI LUIDs (Chunk 37; native Windows build/API-JSON self-test passed in [47284325208](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325208); 22 host-inventory tests passed in [47284325254](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325254)).
- [ ] Identify internal-panel and external-display routing on each test laptop, including connector/topology changes under hybrid/MUX modes.
- [ ] Measure the actual emulator HWND render adapter versus its presentation adapter; window-to-monitor mapping identifies the OS display source path, not the GL/Vulkan render adapter or queue.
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

First validate DXGI/Vulkan identity correlation on actual laptops. Only then should the project add a GPU preference UI or change the emulator's rendering backend.

## Counted program-uniform float-vector payload hardening (Chunk 200)

- [x] Inventory the existing `glProgramUniform1fv` through `4fv` host
  handlers and confirm their 12-byte program/location/count header.
- [x] Add QEMU-independent C99 sizing and layout validators for counted
  float vectors with one through four components, checked size arithmetic
  and exact meaningful-payload sizing.
- [x] Replace the `glProgramUniform1fv` unaligned header/value casts and
  descriptor-sized fallback allocation with bounded materialization and an
  aligned float copy.
- [x] Add portable regression coverage for unaligned input, count handling,
  truncation, descriptor tails and float bit-pattern preservation.
- [ ] Pass exact-head Express host-contract, MergeGuard and full Windows
  Trinity/QEMU CI, then verify post-merge workflows.
- [ ] Apply the shared helper to the remaining `2fv`, `3fv` and `4fv`
  handlers in separate reviewable chunks.

The host decoder remains the only ABI evidence currently available. This
work does not establish the proprietary Android guest producer layout or
runtime compatibility.


## Counted program-uniform vec2 payload hardening (Chunk 201)

- [x] Reuse the shared C99 checked sizing/layout helpers introduced in
  Chunk 200 for two-component float-vector payloads.
- [x] Replace the `glProgramUniform2fv` unaligned guest casts and
  descriptor-sized fallback allocation with exact bounded materialization
  and aligned float storage.
- [x] Add portable regression coverage for vec2 count sizing, unaligned
  input, signed location, float bit patterns, descriptor tails and truncation.
- [ ] Pass exact-head Express host-contract, MergeGuard and full Windows
  Trinity/QEMU CI, then verify post-merge workflows.
- [ ] Apply the same helper to `glProgramUniform3fv` and `4fv` in separate
  reviewable chunks.

This host-side work does not establish the proprietary Android guest ABI or
runtime compatibility.


## Counted program-uniform vec3 payload hardening (Chunk 202)

- [x] Reuse the shared C99 checked sizing/layout helpers introduced in
  Chunk 200 for three-component float-vector payloads.
- [x] Replace the `glProgramUniform3fv` unaligned guest casts and
  descriptor-sized fallback allocation with exact bounded materialization
  and aligned float storage.
- [x] Add portable regression coverage for vec3 count sizing, unaligned
  input, signed location, float bit patterns, descriptor tails and truncation.
- [ ] Pass exact-head Express host-contract, MergeGuard and full Windows
  Trinity/QEMU CI, then verify post-merge workflows.
- [ ] Apply the same helper to `glProgramUniform4fv` in the next chunk.

This host-side work does not establish the proprietary Android guest ABI or
runtime compatibility.


## Counted program-uniform vec4 payload hardening (Chunk 203)

- [x] Reuse the shared C99 checked sizing/layout helpers introduced in
  Chunk 200 for four-component float-vector payloads.
- [x] Replace the `glProgramUniform4fv` unaligned guest casts and
  descriptor-sized fallback allocation with exact bounded materialization
  and aligned float storage.
- [x] Add portable regression coverage for vec4 count sizing, unaligned
  input, signed location, float bit patterns, descriptor tails and truncation.
- [x] Pass exact-head Express host-contract [48780063207], MergeGuard
  [48780063115] and full Windows Trinity/QEMU [48780063109] checks; merge as
  PR #157 at `2a9f12603cacbae7e24eab2620fdad05b59b3b00`.
- [x] Pass post-merge Express host-contract [48782076956]. Post-merge Windows
  Trinity/QEMU [48782076959] was still running at the Chunk 204 start check.
- [x] Complete the counted float-vector hardening sequence for
  `glProgramUniform1fv`, `2fv`, `3fv` and `4fv` on their respective
  reviewed chunks.

This host-side work does not establish the proprietary Android guest ABI or
runtime compatibility.


## Bounded glProgramUniformMatrix2fv payload (Chunk 204)

- [x] Confirm the observed function ID 349 and the legacy 16-byte header:
  program, signed location, signed count and the first-byte transpose flag
  in a four-byte slot.
- [x] Add a matrix-specific C99 two-stage size/layout contract with checked
  `count * components * sizeof(GLfloat)` sizing and exact full-record bounds.
- [x] Replace the Matrix2fv handler's unaligned casts, unchecked count
  multiplication and direct guest float pointer with exact materialization
  and aligned float storage.
- [x] Add regression tests for unaligned input, transpose, signed location,
  float bit patterns, descriptor tails, truncation, negative/zero counts and
  output clearing.
- [x] Pass exact-head Express host-contract [48782721946], MergeGuard
  [48782721882] and full Windows Trinity/QEMU [48782722011], then merge
  through PR #158 at
  `c03184048c8c5caf8d4e7c261fe0a38198db0837`.
- [x] Pass post-merge Express host-contract [48784939756] and full Windows
  Trinity/QEMU [48784939765].

The handler preserves the existing function ID, parameter guard, field
order, four-byte transpose slot, program translation, GL dispatch and
transport. The guest producer ABI remains unverified.


## Bounded glProgramUniformMatrix3fv payload (Chunk 205)

- [x] Reuse the Chunk 204 matrix-specific C99 fixed-header sizing and
  full-record layout helpers with component width nine.
- [x] Replace the Matrix3fv handler's unaligned casts, unchecked count
  multiplication, direct guest float-pointer aliasing and descriptor-sized
  fallback allocation with exact bounded materialization and aligned
  float storage.
- [x] Add regression coverage for unaligned input, exact nine-float matrix
  sizing, signed location, transpose slot, float bit patterns, descriptor
  tails, truncation, negative/zero counts and output clearing.
- [x] Pass exact-head Express host-contract [48792327618], MergeGuard
  [48792327855] and full Windows Trinity/QEMU [48792327689], then merge
  through PR #159 at `f3ffee4e0bcc66387b8c5613b72b0e807190e818`.
- [x] Pass post-merge Express host-contract [48793757653]. Post-merge
  Windows Trinity/QEMU [48793757648] remains under verification at the
  Chunk 206 start checkpoint.

The change preserves function ID 350, parameter guard, header layout,
transpose slot, program translation, existing GL dispatch and transport.
Host-side validation does not establish the proprietary Android guest ABI.


## Bounded glProgramUniformMatrix4fv payload (Chunk 206)

- [x] Reuse the Chunk 204 matrix-specific C99 fixed-header sizing and
  full-record layout helpers with component width sixteen.
- [x] Replace Matrix4fv's unaligned casts, unchecked count multiplication,
  direct guest float-pointer aliasing and descriptor-sized fallback
  allocation with bounded exact materialization and aligned float storage.
- [x] Add regression coverage for unaligned input, exact sixteen-float
  sizing, signed location, transpose slot, raw float bit patterns,
  descriptor tails, truncation, negative/zero counts and output clearing.
- [x] Pass exact-head Express host-contract [48795479299], MergeGuard
  [48795479188] and full Windows Trinity/QEMU [48795479310], then merge
  through PR #160 at `df65a2f4c19424f12930ee1db0278d6a1c4b3005`.
- [x] Pass post-merge Express host-contract [48797772206]. Post-merge
  Windows Trinity/QEMU [48797772147] remains under verification at the
  Chunk 207 start checkpoint.

The change preserves function ID 351, parameter guard, header layout,
transpose slot, program translation, existing GL dispatch and transport.
Host-side validation does not establish the proprietary Android guest ABI.


## Bounded glProgramUniformMatrix2x3fv payload (Chunk 207)

- [x] Reuse the Chunk 204 matrix-specific C99 fixed-header sizing and
  full-record layout helpers with component width six.
- [x] Replace Matrix2x3fv's unaligned casts, unchecked count multiplication,
  direct guest float-pointer aliasing and descriptor-sized fallback
  allocation with bounded exact materialization and aligned float storage.
- [x] Add regression coverage for unaligned input, exact six-float matrix
  sizing, signed location, transpose slot, raw float bit patterns,
  descriptor tails, truncation, negative/zero counts and output clearing.
- [ ] Pass exact-head Express host-contract, MergeGuard and full Windows
  Trinity/QEMU CI, then verify post-merge workflows.

The change preserves function ID 352, parameter guard, header layout,
transpose slot, program translation, existing GL dispatch and transport.
Host-side validation does not establish the proprietary Android guest ABI.


## Protocol-contract addendum

- [x] Check the official Trinity project documentation and public repositories for guest-side Express producer/driver source; the official project website identifies the guest implementation as proprietary and unpublished.
- [x] Pin the public host reference snapshot at commit a570269885e296d22e58b14a4a8b100775679b9b and compare the key host protocol files with the imported tree.
- [x] Extract host function-ID macros and the host-declared Direct_Express_Flag_Buf layout into a QEMU-independent header.
- [x] Add standalone C++20 tests for host field size/alignment/offsets and ID bitfield extraction (Windows GitHub Actions passed in [run 47087563234](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47087563234)).
- [ ] Obtain an author-provided guest source revision or versioned protocol specification and verify the guest structure, descriptor, function-ID and synchronization ABI.
- [ ] Add end-to-end guest/host protocol fixtures after the matching guest ABI is available.

A passing host-contract test is not guest compatibility evidence. Do not change guest transport structures or claim ABI compatibility until the missing guest-side source/specification or a controlled, versioned end-to-end test is available.


## Renderer-boundary addendum (Chunk 9)

- [x] Add a QEMU-independent, versioned C99 backend vtable with opaque handles and ABI/size validation.
- [x] Wrap existing OpenGL/WGL initialization and the two inherited context modes without changing the guest transport/function IDs.
- [x] Route Express context creation, make-current/unbind and destruction call sites through the boundary.
- [x] Add C99 mock-backend tests for dispatch, invalid modes, ABI/version/size rejection and error propagation.
- [x] Pass the expanded Windows GitHub Actions build/CTest workflow (CMake/build and both CTest tests passed; run [47091289912](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47091289912)).
- [ ] Build the complete inherited Windows QEMU/GL renderer with a maintained toolchain.
- [ ] Run actual shared and independent WGL context creation/switch/destruction on physical Intel, AMD and NVIDIA systems.
- [x] Add host GL context identity query/log output through the versioned backend boundary (C99 mock-dispatch test; physical validation remains pending).
- [ ] Correlate the host GL identity with DXGI inventory and Windows GPU-engine telemetry on physical laptops.
- [ ] Abstract and test guest surfaces, GL resources, graphic-buffer transfer, readback and synchronization before considering another graphics API.


## Host GL identity addendum (Chunk 10)

- [x] Extend the versioned C99 backend contract with a bounded host GL identity record and bump its ABI version to 2.
- [x] Query the active context's vendor, renderer, GL version and GLSL version in the OpenGL/WGL provider.
- [x] Emit a labelled host-context diagnostic separate from the inherited guest ARM/Mali identity strings.
- [x] Extend C99 mock-backend tests for identity dispatch, cleared output on failure and error propagation (Windows CI passed in [run 47092704524](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092704524)).
- [ ] Run the complete QEMU/GL renderer build and confirm this path executes on a physical Windows laptop.
- [ ] Correlate the GL strings with DXGI LUID inventories, GPU-engine telemetry and internal/external display routing; GL strings alone do not prove a physical adapter.

- [ ] Repair the inherited MSYS2 dependency/package list and get the complete Windows QEMU/GL renderer build beyond setup (the separate job failed before compilation in [run 47092705144](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092705144)).


## Windows build environment repair (Chunk 11)

- [x] Read the failed MSYS2 setup job log and identify the four rejected package targets; the job did not reach configure.
- [x] Migrate the Windows workflow from deprecated MINGW64 to the UCRT64 GCC environment.
- [x] Replace old `-git` package target names and use the current UCRT64 GLFW package.
- [x] Add a package/compiler/pkg-config preflight before configure.
- [x] Verify UCRT64 dependency installation, compiler/pkg-config preflight, binutils aliases, pinned libslirp checkout and configure with SDL/WHPX enabled (run [47095298731](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47095298731)).
- [x] Identify the first compile blocker: missing GLFW native Win32/WGL declarations because the corresponding exposure macros were not defined before `glfw3native.h`.
- [ ] Re-run Windows CI after the GLFW header fix and complete the full QEMU/Trinity compile and link; do not treat configure or partial compilation as build proof.


## libslirp submodule repair addendum (Chunk 11)

- [x] Identify missing `slirp` gitlink in the downstream root tree while retaining the corresponding `.gitmodules` declaration.
- [x] Restore the upstream-pinned libslirp gitlink at `2faae0f778f818fadc873308f983289df697eb93`, matching Trinity upstream commit `a570269885e296d22e58b14a4a8b100775679b9b`.
- [x] Switch the submodule URL to the QEMU-maintained GitHub mirror without changing the submodule commit.
- [x] Add CI assertions that `slirp/Makefile` exists and the checked-out SHA matches the pin.
- [ ] Re-run the Windows QEMU build and resolve any subsequent compile/link issues.

- [x] Verify CI cloned the exact libslirp submodule; adjust the checkout-time assertion to use PowerShell before MSYS2 setup.
- [x] Confirm the corrected checkout assertion and advance the Windows QEMU build beyond the `slirp/all` prerequisite in run [47095298731](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47095298731).


## GLFW native API declarations (Chunk 12)

- [x] Use the Windows CI log to isolate the first QEMU compile failure to missing `glfwGetWin32Window` and `glfwGetWGLContext` declarations.
- [x] Confirm GLFW requires `GLFW_EXPOSE_NATIVE_WIN32` and `GLFW_EXPOSE_NATIVE_WGL` before including `glfw3native.h`.
- [x] Add the two guarded macro definitions to the legacy Win32/WGL backend translation unit without changing guest protocol or renderer selection.
- [ ] Pass a complete Windows compile/link CI run after the GLFW header fix and subsequent renderer fixes.
- [ ] After the build passes, validate Android guest boot/ADB separately from the build result.


## Express renderer compile errors (Chunk 13)

- [x] Capture the completed Windows build log for run [47097084861](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47097084861).
- [x] Advance past the GLFW native-header failure from Chunk 12.
- [x] Add a static forward declaration and static definition for the file-local graphic-buffer removal helper.
- [x] Correct four `glGetIntegerv` array arguments to pass `GLint *` rather than pointer-to-array values.
- [x] Correct integer-valued GHashTable storage/retrieval with `GINT_TO_POINTER` and `GPOINTER_TO_INT`.
- [ ] Pass the complete Windows QEMU/Trinity compile and link after these changes.


## Express translator compile errors (Chunk 14)

- [x] Inspect completed Windows UCRT64 build log [47098603891](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603891) and confirm setup/configure passed before the compile failure.
- [x] Include `glv3_program.h` in the translation unit using the declared special program/shader helper functions.
- [x] Make OpenGL string pointer arrays const-correct for `glTestString`, `glGetUniformIndices`, shader-source, shader-program and transform-feedback calls.
- [x] Change the `glTestPointer3` diagnostic helper contract to use `Guest_Mem *` scatter/gather descriptors instead of misrepresenting them as raw GL arrays.
- [x] Add descriptor-length validation and release the temporary buffer in the diagnostic helper.
- [ ] Pass a complete Windows UCRT64 QEMU compile and link after Chunk 14.


## Shared sync-context policy (Chunk 15)

- [x] Inspect Windows build log [47100756677](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47100756677) and isolate the compile-stopping undeclared sync-context-mode macro.
- [x] Move the existing WGL-versus-pbuffer context mode policy into the shared backend header as `express_gpu_sync_context_mode()`.
- [x] Replace all local macro call sites in EGL sync and texture readback with the shared helper.
- [x] Correct the texture-binding query output type to `GLint` for `glGetIntegerv`.
- [ ] Pass a complete Windows UCRT64 QEMU compile and link after Chunk 15.

## OpenGL buffer-offset compile repair (Chunk 16)

- [x] Inspect Windows build run [47102344094](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47102344094) and isolate ten pointer/integer errors in glv3_vertex.c.
- [x] Confirm the affected legacy GL calls receive byte offsets while the internal array/element buffer is bound.
- [x] Add a pointer-width-safe GLintptr to pointer-shaped GL argument helper using uintptr_t.
- [x] Preserve direct GLintptr arguments on DSA entry points and retain existing buffer binding/offset arithmetic.
- [x] Const-qualify the read-only set_indices_data descriptor argument in its declaration and definition.
- [ ] Pass a complete Windows UCRT64 QEMU compile and link after Chunk 16.
- [ ] Validate Android guest boot/ADB separately after the full build passes.
## Express resource/program compile repair (Chunk 17)

- [x] Inspect Windows build [47104927226](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47104927226) and isolate the resource/program translation-unit compile errors.
- [x] Include the existing glv3_program.h declaration for init_program_data in glv3_resource.c.
- [x] Match the vao_point_data foreach callback to GLib GHFunc's void signature.
- [x] Box/unbox GLuint direct-hash keys and callback user data with GLib pointer macros.
- [x] Store and retrieve the external-program flag using GINT_TO_POINTER/GPOINTER_TO_INT.
- [x] Explicitly cast the packed GLchar metadata cursor when accessing int fields.
- [ ] Pass a complete Windows UCRT64 QEMU compile and link after Chunk 17.
- [ ] Validate Android guest boot/ADB separately after the full build passes.
## EGL translator type repair (Chunk 18)

- [x] Inspect Windows build [47106788635](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47106788635) and isolate five EGL translator type errors.
- [x] Use pointer-width EGLAttrib storage for eglGetSyncAttrib result values.
- [x] Parse eglCreateSync EGLAttrib lists with bounds checks and alignment-safe reads/copying.
- [x] Type the internal queue-buffer helper's Graphic_Buffer ID as uint64_t.
- [x] Correct d_eglSwapBuffers output parameters to Guest_Mem descriptors and validate the descriptor lengths before dispatch.
- [ ] Pass a complete Windows UCRT64 QEMU compile and link after Chunk 18.
- [ ] Validate Android guest boot/ADB separately after the full build passes.

## EGL surface return and GL query type repair (Chunk 19)

- [x] Inspect Windows build [47108729672](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729672) and isolate the non-void `d_eglCreateImage()` bare-return error in `egl_surface.c`.
- [x] Return the existing `-1` failure sentinel when the requested shared GL context is missing.
- [x] Use `GLint` storage for `glGetIntegerv` binding queries and cast at the corresponding `GLuint` binding calls.
- [x] Confirm the independent host-contract workflow [47108729340](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729340) passed.
- [ ] Pass a fresh complete Windows UCRT64 QEMU compile and link after Chunk 19.
- [ ] Validate Android guest boot/ADB separately after the full build passes.


## WGL display base-pointer and config const-correctness repair (Chunk 20)

- [x] Inspect Windows build [47110503483](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503483) and isolate the incompatible `Egl_Display_WGL *` / `Egl_Display *` assignments and call arguments.
- [x] Use the address of the embedded `Egl_Display` member as the base display pointer returned by `init_display()`.
- [x] Pass the base `Egl_Display *` to `init_wgl_extension()` from pixel-format parsing.
- [x] Const-qualify the read-only candidate-value parameter in the display config helper declaration and definition.
- [x] Confirm the independent host-contract workflow [47110503549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503549) passed.
- [ ] Pass a fresh complete Windows UCRT64 QEMU compile and link after Chunk 20.
- [ ] Validate Android guest boot/ADB separately after the full build passes.


## GLES1 texture-rectangle GL type repair (Chunk 21)

- [x] Inspect Windows build [47111689565](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689565) and isolate the `glv1.c` pointer-offset and shader-source type errors.
- [x] Add a `uintptr_t`-based conversion for the VBO byte offset passed to `glVertexAttribPointer()`.
- [x] Use `GLint` outputs for `glGetIntegerv()` and cast at GL object-binding restoration calls.
- [x] Declare the GLSL source strings as `const GLchar *` to match `glShaderSource()`.
- [x] Correct the `prepare_draw_texi` declaration to a proper `(void)` prototype.
- [x] Confirm the independent host-contract workflow [47111689333](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689333) passed.
- [ ] Pass a fresh complete Windows UCRT64 QEMU compile and link after Chunk 21.
- [ ] Validate Android guest boot/ADB separately after the full build passes.


## WGL procedure loader compile repair (Chunk 22)

- [x] Inspect Windows build [47113631014](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47113631014) and isolate fatal diagnostics in `egl_window_wgl.c`.
- [x] Include standard declarations for `printf` and `exit`.
- [x] Align generic WGL procedure storage type with Windows' `FARPROC`.
- [x] Call imported `wglGetProcAddress()` directly and retain the `GetProcAddress()` fallback for OpenGL 1.1 exports.
- [x] Use strict no-argument function prototypes and correct pointer/Windows error-code format strings.
- [x] Confirm independent host-contract workflow [47113631002](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47113631002) passed.
- [ ] Pass a fresh complete Windows UCRT64 QEMU compile and link after Chunk 22.
- [ ] Validate Android guest boot/ADB separately after the full build passes.


## Windows QEMU CLI smoke tests and diagnostic artifact (Chunk 23)

- [x] Verify from CI logs that the full x86_64-softmmu Windows build links and generates `qemu-system-x86_64.exe` (run [47115884918](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47115884918)).
- [x] Confirm host Express protocol-contract tests pass independently (run [47115884785](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47115884785)).
- [x] Add CI checks for both generated QEMU executable variants, QEMU version output, machine-list output and qemu-img version output.
- [x] Add a seven-day GitHub Actions diagnostic artifact with binaries, smoke-test outputs and a build manifest; it is explicitly not a self-contained release package.
- [ ] Pass the new Windows CLI smoke tests and artifact upload on the Chunk 23 commit.
- [ ] Validate launching QEMU on a physical Windows laptop with its runtime DLLs and firmware assets.
- [ ] Boot a pinned Android guest and establish ADB.
- [ ] Correlate actual renderer identity with DXGI/Vulkan adapter inventory; no GPU-render proof is established by this build.


## Windows host runtime preflight (Chunk 24)

- [x] Add a Windows-only PowerShell preflight that accepts explicit QEMU/qemu-img paths and writes JSON and Markdown reports.
- [x] Record QEMU SHA-256, OS/CPU details, WMI display-adapter inventory, and raw version/machine/accelerator/display command outputs.
- [x] Treat QEMU version and machine help as required probes; record accelerator/display help as optional diagnostics.
- [x] Clarify that WHPX advertisement and WMI device enumeration do not prove initialized acceleration or actual rendered-GPU identity.
- [x] Integrate the preflight into Windows CI and add the report to the seven-day diagnostic artifact.
- [ ] Pass the Chunk 24 Windows PowerShell preflight CI step.
- [ ] Run the preflight on a physical Windows laptop and retain its report.
- [ ] Select and pin a legal Android x86_64 guest image before implementing guest boot/ADB tests.
- [ ] Boot the pinned guest and verify ADB; do not infer GPU rendering from guest boot alone.


## PowerShell native-process exit-code handling (Chunk 25)

- [x] Inspect Windows run [47121290338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47121290338): full QEMU build and earlier CLI smoke checks passed; only the PowerShell preflight failed.
- [x] Capture native stdout and stderr independently with System.Diagnostics.Process rather than merging stderr into PowerShell's error stream.
- [x] Drain both streams asynchronously and use the real native process ExitCode.
- [x] Preserve combined and per-stream logs for each probe.
- [x] Keep QEMU diagnostic artifact upload running on failure where possible, with missing paths treated as warnings.
- [ ] Pass the Chunk 25 Windows preflight step and artifact upload.
- [ ] Run the preflight on a physical Windows laptop.
- [ ] Pin an explicitly sourced/licensed Android x86_64 guest image and implement boot/ADB validation.


## UCRT64 preflight runtime DLL path (Chunk 26)

- [x] Inspect failed Windows preflight run [47124064670](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47124064670) and retrieve its diagnostic artifact.
- [x] Identify Windows loader status 0xC0000135 (STATUS_DLL_NOT_FOUND) across the child QEMU probes; build and shell smoke checks had already passed.
- [x] Launch the PowerShell preflight from the MSYS2 UCRT64 shell so child QEMU processes inherit the build runtime PATH.
- [x] Add an optional runtime DLL directory parameter and a diagnostic hint for missing dependent DLLs.
- [ ] Pass a fresh Windows CI build, preflight and diagnostic artifact upload after Chunk 26.
- [ ] Run the host preflight on a physical Windows laptop and retain the report.
- [ ] Pin a sourced/licensed Android x86_64 guest image before boot/ADB automation.


## PowerShell executable lookup in UCRT64 preflight step (Chunk 27)

- [x] Inspect failed run [47126867537](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47126867537): build and CLI checks passed; preflight failed before execution with `pwsh: command not found` (exit 127).
- [x] Keep the preflight step in UCRT64 to inherit runtime DLL paths for QEMU child processes.
- [x] Invoke PowerShell 7 using the hosted Windows runner's absolute executable path and fail early with a clear diagnostic if it moves.
- [ ] Pass a fresh Windows build, preflight and artifact upload after Chunk 27.
- [ ] Run host preflight on a physical Windows laptop.
- [ ] Pin a sourced/licensed Android x86_64 guest image before boot/ADB automation.


## Android x86_64 guest boot and ADB smoke harness (Chunk 28)

- [x] Confirm the Chunk 27 Windows build, CLI smoke tests, host preflight and artifact upload passed in [run 47137358393](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47137358393).
- [x] Add a Windows-only guest smoke script requiring explicit QEMU, qemu-img, Android disk, manifest and ADB paths.
- [x] Require image source/version/license, SHA-256, Android release/API, x86_64 ABI, disk format/interface and ADB TCP port in the guest manifest.
- [x] Verify the supplied image hash and create a disposable qcow2 overlay so the source image remains unchanged.
- [x] Add headless QEMU launch, loopback-only ADB port forwarding, Android boot-complete/property checks and diagnostic report/log output.
- [x] Add PowerShell parser/manifest validation to Windows CI without downloading or booting a guest image.
- [x] Pass Windows CI guest-harness parser/schema validation, full build, CLI smoke, host preflight and artifact upload in [run 47142082351](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47142082351).
- [ ] Select and pin a legally sourced Android x86_64 disk image, complete its manifest and test boot/ADB on a physical Windows laptop.
- [ ] Verify the guest-side Trinity Express ABI from a documented source/specification before claiming graphics protocol compatibility.
- [ ] Validate actual renderer identity and presentation on physical Intel, AMD and NVIDIA systems.


## QEMU WHPX initialization diagnostic (Chunk 29)

- [x] Confirm Chunk 28 CI completed successfully, including guest smoke script parser/manifest check and the full QEMU build/host preflight (run [47142082351](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47142082351)).
- [x] Add an opt-in QEMU accelerator probe for WHPX and TCG using a minimal q35 machine without a disk or guest.
- [x] Require a QMP greeting, successful qmp_capabilities negotiation, a QMP quit command and clean QEMU process exit.
- [x] Capture QEMU SHA-256, selected accelerator, QMP transcript, stderr, exit code and machine-readable/Markdown reports.
- [x] Add PowerShell parser/contract validation to Windows CI without assuming nested virtualization is available on hosted runners.
- [x] Pass Windows CI parser, full-build, host-preflight and artifact run after Chunk 29 ([run 47145038688](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47145038688)).
- [ ] Run the WHPX probe on a physical Windows host and retain the report; optionally run TCG as a control.
- [ ] Complete guest boot/ADB validation with a legally sourced, hash-pinned Android x86_64 disk.
- [ ] Validate actual renderer identity and presentation on physical Intel, AMD and NVIDIA systems.


## WGL driver capability inventory (Chunk 30)

- [x] Add a standalone hidden-window WGL probe that records the default context's GL vendor/renderer/version strings.
- [x] Detect exact advertisement of `WGL_NV_gpu_affinity` and `WGL_AMD_gpu_association` from the context's WGL extension string, with ARB/EXT extension-string entry-point fallback.
- [x] Add exact-token parsing self-tests and a Windows CMake/CI workflow that validates the JSON schema.
- [x] Keep this probe diagnostic-only: it does not choose an adapter, enumerate vendor-specific GPU handles or claim a DXGI LUID.
- [x] Distinguish an unavailable WGL extension string from a complete extension list that does not advertise an affinity token; hosted CI exposed this ambiguity and the report now carries an explicit availability flag and uses JSON `null` for unknown capability values.
- [x] Pass the Windows WGL capability-probe workflow, including its tri-state extension report contract ([run 47150441250](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47150441250)).
- [ ] Run the report on physical Intel, AMD and NVIDIA laptop configurations and compare with DXGI/Vulkan inventory.
- [ ] Implement any vendor-specific adapter path only after extension availability, adapter enumeration, context creation and actual rendering are independently validated.


## Consolidated host graphics inventory (Chunk 31)

- [x] Add a standard-library report assembler for DXGI, Vulkan and WGL diagnostic JSON.
- [x] Reuse the existing exact-LUID matcher; preserve matches, unmatched devices, ambiguous LUIDs and identity conflicts.
- [x] Record source report filenames and SHA-256 hashes in the aggregate for provenance.
- [x] Keep default WGL GL identity separate from DXGI/Vulkan identity; do not match by renderer name.
- [x] Report DXGI attached-output counts separately from the unresolved HWND presentation adapter.
- [x] Preserve unavailable WGL affinity data as unknown/null and Vulkan-unavailable state as a valid partial inventory.
- [x] Add Windows Python CI and synthetic tests for identity separation, conflicts, missing APIs and input provenance.
- [ ] Pass Chunk 31 assembler and matcher regression CI.
- [ ] Run all three probes on physical Intel, AMD and NVIDIA configurations and retain combined reports.


## Cross-report Vulkan evidence pack (Chunk 35)

- [x] Add tools/ff-gpu/vulkan-validation/assemble_evidence_pack.py to join the host inventory, candidate readiness, standalone Vulkan logical-device validation and Win32 presentation validation reports.
- [x] Require exact inventory and readiness SHA-256 agreement across both runner reports, matching normalized adapter LUID and PCI vendor/device IDs, successful runner verification maps and internally consistent result/probe metadata.
- [x] Retain explicit non-claims: no QEMU runtime adapter selection, no QEMU render/presentation LUID, no human-visible-output verification, and no resolved physical display route.
- [x] Add synthetic positive and negative tests for stale provenance, cross-report identity mismatches, failed runner checks, overclaimed runtime/visual/display status and inconsistent queue metadata.
- [x] Pass the new Windows Python workflow and confirm the combined Vulkan validation suite (run [47265703454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703454): compileall, 10 host-inventory, 9 matcher, 16 readiness and 48 combined Vulkan validation tests passed).
- [ ] Run both probes on physical Windows laptops and retain the original input captures plus the assembled report; physical visible-output and display-routing confirmation remain separate manual evidence.

The pack correlates separate captures; it does not establish a shared process/session or workload, and it does not integrate either Vulkan probe into QEMU.


## EGL config pixel-format ownership (Chunk 54)

- [x] Make window-independent EGL config variants own independent copies of their opaque native pixel-format payload.
- [x] Keep payload copying in a QEMU-independent C99 helper and add contract tests for independent storage and unchanged source bytes.
- [x] Free temporary GLib config-value lists during duplicate detection.
- [x] Pass the eight-target host-contract workflow and full Windows Trinity/QEMU PR workflow after Chunk 54 ([47355111075](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47355111075), [47355111502](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47355111502)).
- [ ] Exercise WGL display/config initialization on physical Intel, AMD and NVIDIA systems; CI does not replace driver testing.

The change only fixes allocation ownership. It does not alter EGL selection policy,
pixel-format capabilities, GPU selection, guest ABI or display routing.


## Bounded EGLint attribute-list parsing (Chunk 55)

- [x] Replace the unbounded EGLint terminator scan with a byte-bounded QEMU-independent C99 parser.
- [x] Require a terminator after complete key/value pairs and reject truncated, unterminated or structurally incomplete lists.
- [x] Apply the bounded parser to eglChooseConfig, Pbuffer surface, window surface, context and image creation.
- [x] Copy validated list bytes into aligned host storage before existing EGL handlers dereference EGLint entries.
- [x] Add a portable C99 contract target for empty/single/multiple pairs, missing/truncated terminators, invalid pair termination, trailing bytes and unaligned input (18 local checks passed under strict C99 warning-as-error flags).
- [ ] Pass the eight-target host-contract CI and full Windows Trinity/QEMU build after Chunk 55.
- [ ] Verify malformed EGL request behavior on a real Android guest; no guest ABI or protocol layout is changed.

The change validates host-side bounds only. It does not define or claim a guest-side Express ABI.


## Bounded GL string-payload decoding (Chunk 56)

- [x] Add a QEMU-independent C99 parser for counted NUL-terminated GL string arrays.
- [x] Validate the length table and every source byte range in the packed shader-source payload before dispatch.
- [x] Normalize negative shader-source lengths from a bounded NUL terminator and copy all sources into writable NUL-terminated storage for the existing host translator.
- [x] Apply bounded parsing to glCreateShaderProgramv_special, glShaderSource_special and glTransformFeedbackVaryings without changing function IDs or guest transport layout.
- [x] Add a ninth portable host-contract executable covering empty/negative counts, truncation, missing terminators, capacity failures, unaligned payloads and normalized shader-source copies (23 local checks passed under strict C99 warning-as-error flags).
- [x] Pass the nine-target host-contract workflow and full Windows Trinity/QEMU build after Chunk 56 (PR runs [47369112326](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47369112326), [47369112297](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47369112297), merge-triggered runs [47370901211](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47370901211) and [47370901367](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47370901367) all passed).
- [ ] Validate these operations with a real Android guest; the guest-side producer ABI remains unavailable.

The parser validates only the host decoder's current packed representation. It
does not define or claim a guest-side ABI, and it does not demonstrate runtime
GPU or game compatibility.


## Bounded GL uniform-query payloads (Chunk 57)

- [x] Validate glGetUniformIndices counts against the exact descriptor count and host parameter-array limit.
- [x] Require every uniform-name descriptor to contain a bounded NUL terminator before host dispatch.
- [x] Check the output GLuint array capacity before calling glGetUniformIndices.
- [x] Validate glGetActiveUniformsiv index and result arrays using overflow-safe count-derived byte sizes.
- [x] Gather multi-segment input through the checked Direct Express scatter path and align index storage before the GL call.
- [x] Add a portable C99 size helper and tenth CTest contract target.
- [x] Pass all ten host-contract targets and the full Windows Trinity/QEMU PR build after Chunk 57 (runs [47377993764](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47377993764) and [47377993529](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47377993529) passed). Merge-triggered host-contract run [47381438190](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47381438190) passed. Merge-triggered Windows run [47381438207](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47381438207) passed UCRT64 setup and QEMU configure and was compiling Trinity/QEMU at checkpoint.
- [ ] Verify malformed uniform-query handling on an Android guest after its producer ABI is independently established.

No function IDs, descriptor ordering or transport layout are changed. The
contract validates host-side bounds only and does not establish guest ABI or
runtime GPU/game compatibility.


## Bounded GL query result buffers (Chunk 58)

- [x] Add a portable C99 helper for fixed result metadata plus guest-requested variable output bytes.
- [x] Reject negative bufSize, addition overflow and output descriptors smaller than the required result.
- [x] Apply to glGetActiveAttrib, glGetActiveUniform and glGetTransformFeedbackVarying.
- [x] Apply to glGetActiveUniformBlockName and glGetProgramResourceName.
- [x] Apply to glGetProgramInfoLog and glGetShaderInfoLog.
- [x] Use checked allocation and zero-initialize the entire host result buffer before copying to guest memory.
- [x] Add the eleventh C99 host-contract target and QEMU object/CI registration.
- [ ] Pass the eleven-target host-contract workflow and full Windows Trinity/QEMU build after Chunk 58.
- [ ] Validate these query paths with an Android guest after its producer ABI is independently pinned.

No function IDs, descriptor ordering, transport layout or asserted guest ABI are changed.


## GL counted query-result arrays (Chunk 59)

- [x] Validate `glGetProgramResourceiv` property count and its `GLenum` input array before host dispatch.
- [x] Validate `glGetProgramResourceiv` result capacity using fixed `GLsizei` metadata plus `bufSize * sizeof(GLint)`.
- [x] Validate `glGetAttachedShaders` result capacity using fixed `GLsizei` metadata plus `maxCount * sizeof(GLuint)`.
- [x] Check complete scatter/gather descriptor capacity and use aligned, zero-initialized host buffers.
- [x] Expand the existing C99 counted-array contract with fixed-prefix, negative-count, short-descriptor and overflow tests.
- [x] Pass the eleven-executable PR host-contract workflow [47387215236](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47387215236), with 17/17 standalone counted-array helper checks under strict warnings, ASan and UBSan.
- [ ] Pass full Windows Trinity/QEMU PR workflow [47387214847](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47387214847); it remains in progress before QEMU configure/build.
- [ ] Validate these calls against a pinned Android guest producer ABI once the matching guest-side source/specification is available.

No function IDs, parameter ordering, transport layout or asserted guest ABI changes are made.


## GL program-result string/binary outputs (Chunk 60)

- [x] Validate fixed input headers and safely extract shader/program/pipeline handles and `bufSize`.
- [x] Apply overflow-safe fixed-prefix sizing to `glGetProgramBinary` (length + format + binary bytes).
- [x] Apply bounded length-prefix sizing to `glGetShaderSource` and `glGetProgramPipelineInfoLog`.
- [x] Validate complete guest output scatter capacity before host GL calls and guest copy-back.
- [x] Use checked zero-initialized host result buffers.
- [x] Extend the QEMU-independent C99 query-output contract for binary and text/log result layouts.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Validate these queries on Android after the matching guest producer ABI is pinned.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI changes are made.


## Uniform-block active-index result bounds (Chunk 61)

- [x] Replace the ineffective zero-offset output check in `glGetActiveUniformBlockiv`.
- [x] Recognize `GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES` as a variable-length result.
- [x] Query `GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS` to determine the exact result element count.
- [x] Validate count-to-byte sizing and complete guest scatter capacity before the array query.
- [x] Use checked zero-initialized result storage and bounded header extraction.
- [x] Extend C99 count-size contracts with active-index exact, truncated, zero-count and negative-count cases.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the guest producer's result descriptor convention once a matching versioned guest ABI is available.

No function IDs, parameter ordering, transport layout or asserted guest ABI changes are made.


## Compressed texture-format query-array bounds (Chunk 62)

- [x] Identify `GL_COMPRESSED_TEXTURE_FORMATS` as variable-length output whose size comes from `GL_NUM_COMPRESSED_TEXTURE_FORMATS`.
- [x] Replace the scalar fallback in the `glGetIntegerv` result path with a driver-count query.
- [x] Validate nonnegative count, count-to-byte arithmetic and complete guest scatter capacity before querying the format list.
- [x] Allocate checked, zero-initialized output storage and copy back only the exact result bytes.
- [x] Extend the C99 counted-array contract with exact-capacity, truncation, zero-count and negative-count coverage.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Confirm result descriptor conventions against a version-pinned guest producer ABI.

No function IDs, parameter ordering, transport layout or asserted guest ABI changes are made.


## Typed compressed-format GL query result bounds (Chunk 63)

- [x] Share variable-length result sizing across `glGetIntegerv`, `glGetBooleanv` and `glGetFloatv`.
- [x] Query `GL_NUM_COMPRESSED_TEXTURE_FORMATS` before reading `GL_COMPRESSED_TEXTURE_FORMATS`.
- [x] Size output bytes using the exact `GLint`, `GLboolean` or `GLfloat` element width.
- [x] Validate nonnegative counts, overflow-safe multiplication and complete guest scatter capacity before the list query.
- [x] Replace boolean/float direct-pointer header reads with checked bounded payload extraction.
- [x] Use checked zero-initialized result storage and copy back only the exact required bytes.
- [x] Extend the portable C99 count contract with typed exact, truncated, zero-count and negative-count cases.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the guest output descriptor convention against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI changes are made.


## 64-bit GL state-query output bounds (Chunk 64)

- [x] Replace the legacy direct-pointer pname extraction in `glGetInteger64v` with bounded guest-payload extraction.
- [x] Reuse the shared GL getter output-size and guest scatter-capacity validation.
- [x] Allocate checked zero-initialized `GLint64` result storage.
- [x] Copy back only the exact required result bytes, not the full output descriptor.
- [x] Add C99 counted-array cases for 64-bit exact, truncated, zero-count and negative-count sizing.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the guest output descriptor convention against the matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI changes are made.


## Indexed GL state-query result bounds (Chunk 65)

- [x] Add a checked decoder for the fixed `GLenum target + GLuint index` header.
- [x] Replace direct pointer casts in `glGetBooleani_v`, `glGetIntegeri_v` and `glGetInteger64i_v`.
- [x] Derive output element count from `gl_pname_size(target)` rather than reserving one scalar unconditionally.
- [x] Validate typed byte-size arithmetic and complete guest scatter capacity before host GL calls.
- [x] Use checked zero-initialized result buffers and exact-length guest copy-back.
- [x] Extend C99 contract coverage to scalar and four-element results with 1-, 4- and 8-byte elements.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify target/input and output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI changes are made.



## Bounded glGetInternalformativ result-array output (Chunk 66)

- [x] Decode the fixed target, internalformat, pname and count header through the bounded guest-payload helper and aligned `memcpy` reads.
- [x] Reject negative counts, count-to-byte overflow and incomplete output scatter capacity before the host GL query.
- [x] Allocate checked, zero-initialized `GLint` result storage and copy back only the exact count-derived bytes.
- [x] Extend the portable C99 counted-array contract with exact, truncated, zero-count and negative-count cases for `glGetInternalformativ`.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the input and output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.



## Bounded glGetMultisamplefv query output (Chunk 67)

- [x] Generalize the fixed `GLenum + GLuint` guest-header decoder for both indexed getters and multisample query input.
- [x] Replace direct guest-pointer casts in `glGetMultisamplefv` with the bounded aligned header decoder.
- [x] Reuse typed query-output sizing and complete guest scatter-capacity validation before the host GL call.
- [x] Use checked zero-initialized `GLfloat` storage and copy back only the exact result bytes.
- [x] Extend the portable C99 counted-array contract for the two-float `GL_SAMPLE_POSITION` result, truncation and excess descriptor capacity.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the input and output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.



## Bounded glGetSynciv result-array output (Chunk 68)

- [x] Decode the fixed sync-handle/pname/bufSize header through the bounded guest-payload helper and aligned `memcpy` reads.
- [x] Validate nonnegative `bufSize`, overflow-safe `GLint` result sizing and the fixed `GLsizei length` prefix.
- [x] Verify complete output scatter capacity before dispatching `glGetSynciv`.
- [x] Use checked zero-initialized result storage and copy back only the prefix plus the exact requested value-array bytes.
- [x] Extend the portable C99 counted-array contract with exact, truncated, zero-count, negative-count and excess-descriptor cases for this prefixed result.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the guest sync-handle and output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded texture-level parameter query output (Chunk 69)

- [x] Add a bounded decoder for the fixed `GLenum target + GLint level + GLenum pname` input header.
- [x] Replace direct guest-pointer casts in `glGetTexLevelParameteriv` and `glGetTexLevelParameterfv`.
- [x] Reuse checked pname-derived result counts with the exact `GLint` or `GLfloat` element width.
- [x] Verify complete output scatter capacity before dispatch and use checked zero-initialized result buffers.
- [x] Copy back only the exact result bytes while preserving both legacy target-based and DSA texture-query branches.
- [x] Extend portable C99 counted-array tests for scalar and four-element integer/float results, truncation and excess descriptor capacity.
- [x] Pass push and PR host-contract CI (11/11 CTest targets) and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against a matching versioned guest producer ABI.

Merged through [PR #22](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/22) at `3f17f819c86a4ed5debba0161b602d39b0a663c3`. Merge-triggered host-contract run [47503571971](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47503571971) passed; merge-triggered Windows run [47503571984](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47503571984) was still running at the last check. No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded texture parameter query output (Chunk 70)

- [x] Decode the fixed `GLenum target + GLenum pname` header through checked guest-payload memory and aligned `memcpy`.
- [x] Replace direct pointer casts in `glGetTexParameteriv` and `glGetTexParameterfv`.
- [x] Reuse pname-derived output sizing with the exact `GLint` or `GLfloat` width and validate full guest scatter capacity before dispatch.
- [x] Use checked zero-initialized result buffers and exact-length copy-back.
- [x] Preserve the `GL_TEXTURE_EXTERNAL_OES` binding/active-texture restore path and the existing DSA branch.
- [x] Extend C99 query-output contract coverage for scalar and four-element integer/float results, truncation and excess descriptor capacity.
- [x] Pass push and PR host-contract CI (11/11 CTest targets) and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

Merged through [PR #23](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/23) at `9f8422845aaab254c3c8c872744f8bd18eb47719`. Merge-triggered host-contract run [47504834721](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47504834721) passed; merge-triggered Windows run [47504834697](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47504834697) had configured QEMU successfully and was compiling Trinity/QEMU at the last check. Guest producer descriptor compatibility remains unverified.


## Bounded sampler parameter query output (Chunk 71)

- [x] Decode the fixed `GLuint sampler + GLenum pname` header through validated guest-payload memory and aligned `memcpy`.
- [x] Replace direct pointer casts in `glGetSamplerParameteriv` and `glGetSamplerParameterfv`.
- [x] Reuse pname-derived typed output sizing with the exact `GLint` or `GLfloat` element width.
- [x] Classify `GL_TEXTURE_BORDER_COLOR` as a four-component pname in the shared `gl_pname_size()` table.
- [x] Validate complete guest output scatter capacity before host GL dispatch.
- [x] Use checked zero-initialized result buffers and copy back only the exact required bytes.
- [x] Extend the portable C99 contract with scalar/vector integer and float exact-size, truncated and excess-capacity cases.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the sampler handle and output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded query-object getter output (Chunk 72)

- [x] Decode the fixed `GLenum target + GLenum pname` header for `glGetQueryiv` through bounded guest-payload memory and aligned `memcpy`.
- [x] Decode the fixed `GLuint query + GLenum pname` header for `glGetQueryObjectuiv` through the typed bounded decoder.
- [x] Apply pname-derived output sizing with the exact `GLint` or `GLuint` element width and validate complete output scatter capacity before host dispatch.
- [x] Use checked zero-initialized result buffers and copy back only the exact scalar result bytes.
- [x] Add portable C99 checks for exact, truncated and excess-capacity scalar integer/unsigned-integer result descriptors.
- [x] Pass push and PR host-contract CI (11/11 CTest targets) and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify the query-object handle and guest output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


Merged through [PR #25](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/25) at `6cee0844961c2953d98c0543b995536b2f52b66b`. Push host-contract run [47506714437](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47506714437), PR host-contract run [47506719568](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47506719568) and PR Windows Trinity/QEMU run [47506719561](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47506719561) passed. Merge-triggered host-contract run [47509118103](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47509118103) and Windows run [47509118118](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47509118118) were still running at the last check. Matching guest producer ABI remains unverified.

## Bounded framebuffer query getter output (Chunk 73)

- [x] Decode the fixed `GLenum target + GLenum attachment + GLenum pname` header for `glGetFramebufferAttachmentParameteriv` through validated guest payload memory and aligned `memcpy`.
- [x] Decode the fixed `GLenum target + GLenum pname` header for `glGetRenderbufferParameteriv` through the existing bounded decoder.
- [x] Apply pname-derived output sizing with the exact `GLint` element width and validate complete output scatter capacity before host dispatch.
- [x] Use checked zero-initialized result buffers and copy back only the exact scalar result bytes.
- [x] Add portable C99 checks for exact, truncated and excess-capacity scalar result descriptors for both getters.
- [x] Pass push and PR host-contract CI (11/11 CTest targets) and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.





Merged through [PR #26](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/26) at `589175649fd00bf6a12c8813cf96cd4dda5ed9b8`. Push host-contract [47509284272](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47509284272), PR host-contract [47509289004](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47509289004), full Windows PR build [47509288998](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47509288998), merge host-contract [47510207892](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47510207892) and merge Windows build [47510207888](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47510207888) all passed. Guest producer descriptor compatibility remains unverified.
## Bounded program and shader query output (Chunk 74)

- [x] Decode the fixed `GLuint program + GLenum pname` header for `glGetProgramiv` through the existing validated guest-payload helper and aligned `memcpy`.
- [x] Decode the fixed `GLuint shader + GLenum pname` header for `glGetShaderiv` through the same typed bounded decoder.
- [x] Reuse pname-derived output sizing with `GLint` elements and verify complete output scatter capacity before host GL dispatch.
- [x] Use checked zero-initialized result buffers and copy back only exact result bytes.
- [x] Preserve the three-component `GL_COMPUTE_WORK_GROUP_SIZE` program query result.
- [x] Add portable C99 checks for scalar program/shader output and three-component work-group output, including truncation and excess descriptor capacity.
- [x] Pass PR host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify program/shader handle and output descriptor conventions against a matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


Merged through [PR #27](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/27) at `2622fa28da591c60beed78680bc1517096317a4c`. Final PR-head host-contract [47510420106](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47510420106) and full Windows PR build [47510420089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47510420089), including binary smoke tests and runtime preflight, passed. Merge-push host-contract [47511393893](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47511393893) and Windows build [47511393874](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47511393874) also passed. Guest producer object-handle/output descriptor compatibility remains unverified.

## Bounded framebuffer and program-pipeline parameter getters (Chunk 75)

- [x] Decode the fixed `GLenum target + GLenum pname` input for `glGetFramebufferParameteriv` through the existing validated payload decoder and aligned `memcpy`.
- [x] Decode the fixed `GLuint pipeline + GLenum pname` input for `glGetProgramPipelineiv` through the typed bounded decoder.
- [x] Reuse pname-derived output sizing with the exact `GLint` element width and verify complete guest output scatter capacity before host GL dispatch.
- [x] Use checked zero-initialized result buffers and copy back only the exact required bytes.
- [x] Add portable C99 checks for exact scalar capacity, truncated descriptors and excess descriptor tail capacity for both getters.
- [x] Pass final PR-head host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Pass merge-push host-contract and full Windows Trinity/QEMU workflows.
- [ ] Verify input/output descriptor conventions against matching versioned guest producer ABI.

Merged through [PR #28](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/28) at `f976a6a32dd93a033ba4be990a3774c26ffd362f`. Final PR-head host-contract [47627241108](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47627241108) and full Windows Trinity/QEMU PR build [47627241103](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47627241103) passed. Merge-push host-contract [47628630155](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47628630155) and Windows build [47628630008](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47628630008) were still running when Chunk 76 was prepared.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded program-interface query output (Chunk 76)

- [x] Decode the fixed `GLuint program + GLenum programInterface + GLenum pname` header with a typed bounded guest-payload helper and aligned `memcpy`.
- [x] Validate the scalar `GLint` output descriptor and complete guest scatter capacity before host GL dispatch.
- [x] Use checked zero-initialized result storage and copy back only the exact one-element result.
- [x] Add portable C99 checks for exact scalar capacity, truncated descriptors and excess descriptor tail capacity.
- [ ] Pass push and PR host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded uniform value getters (Chunk 77)

- [x] Decode the fixed `GLuint program + GLint location` header through validated guest payload memory and aligned `memcpy`.
- [x] Resolve locations against live active-uniform metadata, including array elements identified by generated names.
- [x] Map supported scalar, vector, matrix, sampler, image and atomic-counter types to exact component counts; reject unknown types and unmatched locations.
- [x] Validate exact typed output capacity and copy back only the required bytes for `glGetUniformfv`, `glGetUniformiv` and `glGetUniformuiv`.
- [x] Add C99 component-count contract tests, including unknown-type rejection.
- [x] Pass branch-push and PR host-contract checks and full Windows Trinity/QEMU PR CI.
- [x] Pass merge-push host-contract CI.
- [ ] Pass merge-push full Windows Trinity/QEMU workflow.
- [ ] Verify input/output descriptor conventions against matching versioned guest producer ABI.

Merged through [PR #31](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/31) at `cc77a023ab230220965e8da3fdacd91ed90a6789`. PR-head host contracts [47633863970](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47633863970), PR-head full Windows Trinity/QEMU [47633864057](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47633864057), and merge-push host contracts [47635045217](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635045217) passed. Merge-push Windows build [47635045212](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635045212) was still building at the last check.

## Bounded buffer parameter query outputs (Chunk 78)

- [x] Decode `GLenum target + GLenum pname` through the existing bounded payload decoder.
- [x] Allow only the supported scalar buffer parameter pnames; reject pointer and unknown pnames before GL dispatch.
- [x] Enforce exact `GLint` or `GLint64` output width and the 64-bit getter's supported pname subset.
- [x] Validate full guest scatter capacity, use checked zero-initialized storage and copy back only the exact scalar result.
- [x] Add C99 contract checks for 32-bit/64-bit exact capacity, truncated and oversized descriptors, invalid pnames and width mismatches.
- [x] Pass branch-push and PR host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [x] Pass merge-push host-contract CI.
- [x] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against matching versioned guest producer ABI.

Merged through [PR #32](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/32) at `1f9def54ece57dfe2309a1b67943f4f0a1e749cc`. PR host contracts [47635999883](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635999883), PR Windows Trinity/QEMU [47635999884](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635999884), branch-push host contracts [47635995853](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635995853) and merge-push host contracts [47637139401](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47637139401) passed. Merge-push Windows Trinity/QEMU [47637139422](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47637139422) is still building.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded vertex attribute value getters (Chunk 79)

- [x] Decode `GLuint index + GLenum pname` through the bounded typed header helper.
- [x] Explicitly allow supported vertex-attrib array pnames and `GL_CURRENT_VERTEX_ATTRIB`; reject pointer and unknown pnames.
- [x] Require four output elements for `GL_CURRENT_VERTEX_ATTRIB` and one for each supported array-state pname.
- [x] Enforce typed `GLfloat`, `GLint` or `GLuint` element widths and full guest scatter capacity before host GL dispatch.
- [x] Use checked zero-initialized result storage and exact-length copy-back in all four getters.
- [x] Add C99 checks for the full scalar pname allowlist, vec4 sizes, all result widths, truncation, excess capacity and rejected pnames.
- [x] Pass branch-push and PR host-contract checks and PR-head full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI.
- [x] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against matching versioned guest producer ABI.

Merged through [PR #33](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/33) at `64107ef6dfb9cb19ae8b08ad568c4b42edffcb2e`. Branch-push host contracts [47638233057](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638233057), PR host contracts [47638259237](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638259237), PR Windows Trinity/QEMU [47638259184](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638259184) and merge-push host contracts [47639027549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639027549) passed. Merge-push Windows Trinity/QEMU [47639027455](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639027455) is still running.

## Bounded program-name lookup getters (Chunk 80)

- [x] Decode the single `GLuint program` header from bounded guest payload memory.
- [x] Validate and materialize one NUL-terminated GL name string from the complete guest descriptor; reject missing terminators.
- [x] Support direct guest memory and scatter-backed input strings without unbounded copies or invalid frees.
- [x] Validate exact scalar `GLint` output capacity and full guest scatter destination before host GL dispatch.
- [x] Copy back only the exact single-result width for `glGetAttribLocation`, `glGetUniformLocation` and `glGetFragDataLocation`.
- [x] Add portable C99 checks for single valid names, empty names, missing terminators and pointer-array capacity.
- [x] Pass branch-push and PR host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [x] Pass merge-push host-contract CI and full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify program/name/output descriptor conventions against matching versioned guest producer ABI.

Merged through [PR #34](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/34) at `8d638694bb7df02f748e814adddca49bf19562a9`. Branch host contracts [47639701039](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639701039), PR host contracts [47639738039](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639738039), PR Windows [47639738036](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639738036), merge-push host contracts [47640673103](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47640673103) and merge-push Windows [47640673089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47640673089) passed.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.



## Bounded vertex attribute value getters (Chunk 79)

- [x] Decode `GLuint index + GLenum pname` through the bounded typed header helper.
- [x] Explicitly allow supported vertex-attrib array pnames and `GL_CURRENT_VERTEX_ATTRIB`; reject pointer and unknown pnames.
- [x] Require four output elements for `GL_CURRENT_VERTEX_ATTRIB` and one for each supported array-state pname.
- [x] Enforce typed `GLfloat`, `GLint` or `GLuint` element widths and full guest scatter capacity before host GL dispatch.
- [x] Use checked zero-initialized result storage and exact-length copy-back in all four getters.
- [x] Add C99 checks for the full scalar pname allowlist, vec4 sizes, all result widths, truncation, excess capacity and rejected pnames.
- [x] Pass branch-push and PR host-contract checks and PR-head full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI and full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against matching versioned guest producer ABI.

Merged through [PR #33](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/33) at `64107ef6dfb9cb19ae8b08ad568c4b42edffcb2e`. Branch-push host contracts [47638233057](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638233057), PR host contracts [47638259237](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638259237), PR Windows Trinity/QEMU [47638259184](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638259184), merge-push host contracts [47639027549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639027549) and merge-push Windows Trinity/QEMU [47639027455](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639027455) passed.



## Bounded program resource scalar lookups (Chunk 81)

- [x] Decode `glGetUniformBlockIndex`'s `GLuint program` through the bounded guest payload helper.
- [x] Decode program-resource getters' `GLuint program + GLenum programInterface` header with the bounded typed decoder.
- [x] Reuse the validated single-name C-string materializer for all three getters.
- [x] Require exact scalar `GLuint` capacity for uniform-block/resource indexes and `GLint` capacity for resource locations.
- [x] Validate complete guest output scatter capacity before GL dispatch and copy back only the exact scalar result.
- [x] Add C99 tests for exact, truncated and oversized 32-bit scalar outputs.
- [x] Pass branch-push and PR host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [x] Pass merge-push host-contract CI and full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify program/interface/name/output descriptor conventions against matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

Merged through [PR #35](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/35) at `90f05522be6b34771945386e84999e3130c0ffe2`. Branch-push host contracts [47642451299](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47642451299), PR host contracts [47642477090](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47642477090), PR Windows Trinity/QEMU [47642477281](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47642477281), merge-push Windows [47643691489](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47643691489) and merge-push host contracts [47643691584](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47643691584) all passed.

## Bounded active attribute and uniform name getters (Chunk 82)

- [x] Decode the fixed `GLuint program + GLuint index + GLsizei bufSize` input headers through the checked guest-payload helper and aligned `memcpy`.
- [x] Remove the direct guest-pointer/fallback reads from `glGetActiveAttrib` and `glGetActiveUniform`.
- [x] Validate the fixed `GLsizei length + GLint size + GLenum type` metadata and requested name-byte capacity before host GL dispatch.
- [x] Allocate zero-initialized host result storage using only the exact required byte count and copy back only that range, excluding unused descriptor tail bytes.
- [x] Add portable C99 regression cases for exact, truncated, zero-length, negative-capacity and oversized descriptor cases.
- [x] Pass PR-head host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [x] Pass merge-push host-contract CI.
- [ ] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against the matching versioned guest producer ABI.

Merged through [PR #36](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/36) at `49355b031ed4671e4f68b51278ba04f5026b28d6`. PR-head host contracts [47655735841](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47655735841), PR Windows Trinity/QEMU [47655735833](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47655735833) and MergeGuard [47655735785](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47655735785) passed. Merge-push host contracts [47657064232](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47657064232) passed; merge-push Windows [47657064144](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47657064144) passed the full Trinity/QEMU workflow.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded program-resource name result (Chunk 83)

- [x] Decode the fixed `GLuint program + GLenum programInterface + GLuint index + GLsizei bufSize` header through the bounded guest-payload helper and aligned `memcpy`.
- [x] Remove the direct guest-pointer/fallback header read from `glGetProgramResourceName`.
- [x] Validate the fixed `GLsizei length` metadata plus requested name-byte capacity and complete guest scatter destination before host GL dispatch.
- [x] Allocate zero-initialized result storage using only the exact required byte extent and copy back only that range.
- [x] Add portable C99 exact, truncated, zero-length, negative-capacity and excess-descriptor-tail regression cases.
- [x] Pass PR-head host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI.
- [x] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify program/interface/index/bufSize and output descriptor conventions against the matching versioned guest producer ABI.

Merged through [PR #37](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/37) at `8165259bb27b520976113465ac334afb5f12dac9`. PR-head host contracts [47657376189](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47657376189), Windows Trinity/QEMU [47657376255](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47657376255) and MergeGuard [47657376187](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47657376187) passed. Merge-push host contracts [47658680938](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47658680938) passed; merge-push Windows Trinity/QEMU [47658681104](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47658681104) passed.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded program-resource property query output (Chunk 84)

- [x] Preserve checked guest decoding of the fixed `GLuint program + GLenum programInterface + GLuint index + GLsizei propCount + GLsizei bufSize` header.
- [x] Preserve checked `GLenum` property-array sizing and guest scatter materialization.
- [x] Allocate the result buffer using only the exact `GLsizei length + bufSize * sizeof(GLint)` extent rather than the complete output descriptor length.
- [x] Copy back only the length prefix and requested `GLint` values, while retaining validation of the complete output descriptor/scatter capacity before host GL dispatch.
- [x] Add portable C99 coverage for exact and truncated property arrays, negative counts, exact result sizing, short output, zero values, unused descriptor tails and multiplication overflow.
- [x] Pass PR-head host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI.
- [ ] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify property-array and output descriptor conventions against the matching versioned guest producer ABI.

Merged through [PR #38](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/38) at `8013683a58c5227011c604c6f4203136d171b2d5`. PR-head host contracts [47659495825](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47659495825), MergeGuard [47659495788](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47659495788) and Windows Trinity/QEMU [47659495716](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47659495716) passed. Merge-push host contracts [47660761962](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47660761962) passed; merge-push Windows Trinity/QEMU [47660761794](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47660761794) passed.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded attached-shader query output (Chunk 85)

- [x] Preserve checked decoding of the fixed `GLuint program + GLsizei maxCount` request header.
- [x] Validate the full guest output descriptor and scatter capacity before host GL dispatch.
- [x] Allocate only the exact `GLsizei count + maxCount * sizeof(GLuint)` result extent.
- [x] Copy back only the count prefix and requested shader-ID capacity, excluding unused descriptor tail bytes.
- [x] Add portable C99 tests for exact capacity, truncation, zero capacity, negative counts, multiplication overflow and excess descriptor tails.
- [x] Pass PR-head host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI.
- [x] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify attached-shader request/output descriptor conventions against the matching versioned guest producer ABI.

Merged through [PR #39](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/39) at `d4c999894c2428e390bcb59b058c87594ca2eb20`. PR-head host contracts [47661114109](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47661114109), MergeGuard [47661113817](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47661113817) and Windows Trinity/QEMU [47661113856](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47661113856) passed. Merge-push host contracts [47662471488](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47662471488) passed; merge-push Windows Trinity/QEMU [47662471542](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47662471542) passed.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded program-pipeline info-log output (Chunk 86)

- [x] Preserve checked decoding of the fixed `GLuint pipeline + GLsizei bufSize` request header.
- [x] Validate the complete guest output descriptor and scatter capacity before host GL dispatch.
- [x] Allocate only the exact `GLsizei length + bufSize` log result extent.
- [x] Copy back only the length prefix and requested log-byte capacity, excluding unused descriptor tail bytes.
- [x] Add portable C99 tests for exact capacity, truncation, empty logs, negative capacities, addition overflow and excess descriptor tails.
- [x] Pass PR-head host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI and full Windows Trinity/QEMU CI.
- [ ] Verify pipeline-handle and info-log descriptor conventions against the matching versioned guest producer ABI.

Merged through [PR #40](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/40) at `5fd28efdd9e048f278796b02bed9d981d68e32c3`. PR-head host contracts [47662771992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47662771992), MergeGuard [47662771998](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47662771998) and Windows Trinity/QEMU [47662771988](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47662771988) passed. Merge-push host contracts [47663803461](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47663803461) and merge-push Windows Trinity/QEMU [47663803428](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47663803428) passed.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded program and shader info-log outputs (Chunk 87)

- [x] Replace direct-pointer/fallback reads for the fixed program and shader info-log headers with checked guest-payload decoding and aligned `memcpy`.
- [x] Validate nonnegative `bufSize`, the fixed `GLsizei length` prefix, requested log capacity and complete guest output descriptor/scatter capacity before host GL dispatch.
- [x] Allocate zero-initialized host result buffers only for the exact `sizeof(GLsizei) + bufSize` extent.
- [x] Copy back only the length prefix and requested log-byte capacity, excluding unused descriptor tails.
- [x] Add portable C99 exact, truncated, zero-capacity, negative-capacity, overflow and excess-tail cases for both program and shader logs.
- [x] Pass PR-head host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI and full Windows Trinity/QEMU CI.
- [ ] Verify program/shader handle and info-log descriptor conventions against the matching versioned guest producer ABI.

Merged through [PR #41](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/41) at `df543a1ac2af845bc4ebe58f12d9e75e1b91816f`. PR-head host contracts [47665220204](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47665220204), MergeGuard [47665220155](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47665220155) and Windows Trinity/QEMU [47665220116](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47665220116) passed. Merge-push host contracts [47666368701](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47666368701) and merge-push Windows Trinity/QEMU [47666368747](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47666368747) passed.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded program-binary query output (Chunk 88)

- [x] Preserve bounded decoding of the fixed `GLuint program + GLsizei bufSize` request header.
- [x] Preserve validation of the complete output descriptor/scatter capacity against the fixed `GLsizei length + GLenum binary format` metadata and requested binary payload.
- [x] Allocate zero-initialized result storage only for the exact metadata-plus-`bufSize` binary extent.
- [x] Copy back only the fixed metadata and requested binary bytes, excluding unused descriptor tail capacity.
- [x] Add portable C99 checks for exact and truncated binary capacity, excess descriptor tail, zero-byte binaries and negative capacities.
- [x] Pass PR-head host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI.
- [ ] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
- [ ] Verify program-binary request/output descriptor conventions against the matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded shader-source query output (Chunk 89)

- [x] Preserve checked decoding of the fixed `GLuint shader + GLsizei bufSize` request header through the bounded guest-payload helper.
- [x] Validate the requested source capacity against the fixed `GLsizei length` prefix and the complete guest output descriptor/scatter capacity before host GL dispatch.
- [x] Allocate zero-initialized host result storage only for the exact `sizeof(GLsizei) + bufSize` extent.
- [x] Copy back only the length prefix and requested source-byte capacity, excluding unused descriptor tail bytes.
- [x] Add portable C99 regression cases for exact capacity, truncation, empty source, negative capacity, size overflow and excess descriptor tails.
- [x] Pass PR-head host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push host-contract CI.
- [ ] Pass merge-push full Windows Trinity/QEMU CI; run [47670088372](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47670088372) was in progress at the last check.
- [ ] Verify shader-handle and source-output descriptor conventions against the matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded active-uniform-block name output (Chunk 90)

- [x] Replace direct guest-pointer/fallback reads of the fixed `GLuint program + GLuint uniformBlockIndex + GLsizei bufSize` request with bounded guest-payload extraction and aligned `memcpy`.
- [x] Validate the nonnegative `bufSize`, fixed `GLsizei length` metadata prefix and complete guest output descriptor/scatter capacity before host GL dispatch.
- [x] Allocate zero-initialized result storage only for the exact `sizeof(GLsizei) + bufSize` extent.
- [x] Copy back only the length prefix and requested uniform-block-name bytes, excluding unused descriptor tails.
- [x] Add portable C99 tests for exact and truncated capacities, empty names, negative capacities, result-size overflow and excess descriptor tails.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract CI.
- [ ] Pass merge-push full Windows Trinity/QEMU CI; run [47671379668](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47671379668) was in progress at the last check.
- [ ] Verify program/uniform-block handle and name-output descriptor conventions against the matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded transform-feedback varying output (Chunk 91)

- [x] Replace direct guest-pointer/fallback reads of the fixed `GLuint program + GLuint index + GLsizei bufSize` request with bounded guest-payload extraction and aligned `memcpy`.
- [x] Validate the nonnegative `bufSize`, fixed `GLsizei length + GLsizei size + GLenum type` metadata prefix and complete guest output descriptor/scatter capacity before host GL dispatch.
- [x] Allocate zero-initialized result storage only for the exact metadata-prefix-plus-requested-name-capacity extent.
- [x] Copy back only the three metadata fields and requested varying-name bytes, excluding unused descriptor tails.
- [x] Add portable C99 cases for exact and truncated capacities, empty names, negative capacities, result-size overflow and excess tails.
- [ ] Pass branch-push and PR Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI
  (runs [48073016132](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073016132) and [48073016181](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073016181)).
- [ ] Verify program/index handles and transform-feedback varying output descriptor conventions against the matching versioned guest producer ABI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glMapBufferRange_read payload (Chunk 98)

- [x] Replace the legacy direct-pointer/fallback header read with bounded guest-payload extraction and aligned `memcpy` field decoding.
- [x] Preserve the existing target, offset, length and access argument order, function ID, guest mapping helper and Direct Express transport layout.
- [x] Reject negative offsets and non-positive lengths before host mapping dispatch.
- [x] When `GL_MAP_READ_BIT` is present, validate requested copy length against the destination descriptor length and complete scatter/gather capacity before dispatch.
- [x] Add portable C99 exact/truncated/oversized fixed-header and exact/short/zero/negative destination-length checks.
- [x] Record that this validates host-side contracts only, not proprietary guest ABI compatibility or physical GPU rendering.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

## Bounded glValidateProgramPipeline payload (Chunk 99)

- [x] Replace the legacy direct guest-pointer/fallback read with the existing bounded single-`GLuint` payload decoder.
- [x] Preserve the existing pipeline guest-to-host handle translation, GL dispatch, function ID, parameter order and Direct Express transport layout.
- [x] Add portable C99 exact, truncated and oversized four-byte header capacity checks.
- [x] Record that the tests validate host-side payload boundaries only, not proprietary guest ABI compatibility or physical GPU rendering.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

## Bounded glVertexBindingDivisor payload (Chunk 100)

- [x] Replace the legacy direct guest-pointer/fallback read with a bounded two-`GLuint` payload decoder.
- [x] Decode binding index and divisor with aligned `memcpy` extraction and ownership-aware temporary cleanup.
- [x] Preserve the function ID, parameter order, existing special dispatch and Direct Express transport layout.
- [x] Add portable C99 exact, truncated and oversized eight-byte input-header checks.
- [x] Record that the checks validate host-side payload bounds only, not proprietary guest ABI compatibility or physical GPU rendering.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract CI.
- [x] Pass merge-push full Windows Trinity/QEMU CI.


## Bounded glDrawArraysIndirect_with_bound payload (Chunk 101)

- [x] Replace direct guest-pointer/fallback decoding with a bounded fixed-header decoder.
- [x] Decode the existing `GLenum mode + GLintptr indirect` fields with aligned `memcpy`.
- [x] Preserve the function ID, mode/offset order, bound-buffer helper, OpenGL dispatch and Direct Express transport layout.
- [x] Add portable C99 exact, truncated and oversized 12-byte x64 header checks.
- [x] Record that the checks validate host-side payload boundaries only, not proprietary guest ABI compatibility or physical GPU rendering.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract CI.
- [x] Pass merge-push full Windows Trinity/QEMU CI.


## Bounded glDrawArraysIndirect_without_bound payload (Chunk 102)

- [x] Replace the raw guest-pointer/fallback path with bounded guest-payload materialization.
- [x] Require the complete inline payload: the `GLenum mode` prefix plus the four-`GLuint` indirect command record.
- [x] Preserve the function ID, mode prefix, command-byte contents, existing dispatch helper and Direct Express transport layout.
- [x] Materialize only the exact minimum command extent and release temporary storage when allocated.
- [x] Add portable C99 exact, truncated and oversized 20-byte payload-capacity checks.
- [x] Record that these checks validate host-side payload bounds only, not proprietary guest ABI compatibility or physical GPU rendering.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.


## Bounded glDrawElementsIndirect_with_bound payload (Chunk 103)

- [x] Replace direct guest-pointer/fallback decoding with the bounded guest-payload helper.
- [x] Decode the existing `GLenum mode + GLenum type + GLintptr indirect` fields with aligned `memcpy` and ownership-aware cleanup.
- [x] Use `PARA_NUM_MIN_glDrawElementsIndirect_with_bound` for the handler's parameter-count guard.
- [x] Preserve the function ID, field order, bound-buffer offset semantics, OpenGL dispatch and Direct Express transport layout.
- [x] Add portable C99 exact, truncated and oversized 16-byte x64 header capacity checks.
- [x] Record that checks validate host-side payload bounds only, not proprietary guest ABI compatibility or physical GPU rendering.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI.
- [x] Pass merge-push Express host-contract CI.
- [ ] Pass merge-push full Windows Trinity/QEMU CI.


## Bounded glDrawElementsIndirect_without_bound payload (Chunk 104)

- [x] Replace the raw guest-pointer/fallback path with bounded guest-payload materialization.
- [x] Require the two-`GLenum` mode/type prefix plus the full five-field indexed indirect command record (four unsigned 32-bit fields and signed `baseVertex`, 28 bytes total).
- [x] Preserve the function ID, mode/type field order, command bytes, dispatch helper and Direct Express transport layout.
- [x] Materialize only the exact minimum command extent and release temporary storage when allocated.
- [x] Add portable C99 exact, truncated and oversized 28-byte payload-capacity checks.
- [x] Record that the checks validate host-side payload bounds only, not proprietary guest ABI compatibility or physical GPU rendering.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows Trinity/QEMU CI (runs 47774488536, 47774488718 and 47774488599 passed).
- [x] Pass merge-push Express host-contract CI (run 47775884488 passed).
- [x] Pass merge-push full Windows Trinity/QEMU CI (run 47775884415 passed).

## Bounded sync wait header decoding (Chunk 105)

- [x] Extract the host-side fixed sync-wait header decoder into a QEMU-independent C99 helper shared by `glClientWaitSync` and `glWaitSync`.
- [x] Define and enforce the existing 20-byte host layout as `uint64_t sync handle`, `uint32_t flags`, then `uint64_t timeout`.
- [x] Reject null payloads, truncated input and missing output pointers; clear decoded outputs on a short header.
- [x] Preserve existing operation IDs, function parameter ordering, guest handle translation, GL dispatch and Direct Express transport layout.
- [x] Ignore unused descriptor tail bytes while reading only the exact 20-byte prefix.
- [x] Add portable C99 tests for exact and truncated capacities, oversized descriptors, field-value preservation, null payloads and invalid output pointers.
- [x] Pass branch-push Express host-contract CI (run 47777327411 passed).
- [x] Pass PR-head Express host-contract CI (run 47777685341 passed), MergeGuard (run 47777685339 passed) and full Windows Trinity/QEMU CI (run 47777685369 passed).
- [x] Pass merge-push Express host-contract CI (run 47779329828 passed) and full Windows Trinity/QEMU CI (run 47779329137 passed).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glShaderBinary variable payload (Chunk 106)

- [x] Replace raw guest-pointer/fallback header and payload reads with bounded fixed-header decoding and exact payload materialization.
- [x] Decode the existing `GLsizei count`, `GLenum binaryFormat` and `GLsizei length` header using aligned-safe `memcpy` extraction.
- [x] Reject negative shader counts and binary lengths before offset arithmetic or host GL dispatch.
- [x] Compute the shader-ID array extent, binary offset and aggregate payload size with overflow-safe `size_t` arithmetic.
- [x] Validate the complete fixed header, shader-ID array and binary bytes against the declared descriptor before materializing only the exact required payload.
- [x] Preserve the function ID, field order, shader IDs, binary bytes, `glShaderBinary` dispatch and Direct Express transport layout.
- [x] Add portable C99 coverage for unaligned input, exact payloads, truncated header/array/binary data, negative fields, zero-count/zero-length payload, excess descriptor tails and invalid inputs.
- [x] Pass PR-head Express host-contract CI [47785820941], MergeGuard [47785821432] and full Windows Trinity/QEMU CI [47785820922].
- [x] Pass merge-push Express host-contract CI [47787516980].
- [x] Pass merge-push full Windows Trinity/QEMU CI [47787517449].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glProgramBinary_special variable payload (Chunk 107)

- [x] Replace raw guest-pointer/fallback decoding with bounded fixed-header extraction and exact binary payload materialization.
- [x] Decode the existing `GLuint program + GLenum binaryFormat + GLsizei length` 12-byte header with aligned-safe `memcpy`.
- [x] Reject negative binary lengths and validate the complete binary byte extent before host dispatch.
- [x] Validate the separate four-byte result descriptor and its complete scatter capacity before invoking the host program-binary handler.
- [x] Preserve program-handle translation, binary format, binary bytes, custom dispatch and the four-byte guest result.
- [x] Add portable C99 coverage for unaligned input, exact/truncated headers and binaries, negative and zero lengths, descriptor tails, null payloads and invalid outputs.
- [x] Pass branch-push Express host-contract CI [47788921798].
- [x] Pass PR-head Express host-contract CI [47788948372], MergeGuard [47788948333] and full Windows Trinity/QEMU CI [47788948327].
- [x] Pass merge-push Express host-contract CI [47791208152].
- [x] Pass merge-push full Windows Trinity/QEMU CI [47791208169].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glDrawBuffers counted payload (Chunk 108)

- [x] Replace the raw guest-pointer/fallback payload read with bounded fixed-header decoding and exact counted-array materialization.
- [x] Decode the signed `GLsizei n` count using alignment-safe `memcpy` and reject negative values before size arithmetic.
- [x] Compute the count-derived 32-bit GLenum array extent with overflow-safe `size_t` arithmetic and validate it against descriptor capacity.
- [x] Copy the GLenum array into aligned host storage before calling `glDrawBuffers`.
- [x] Preserve the function ID, count field, GLenum order, GL dispatch and Direct Express transport layout.
- [x] Add portable C99 coverage for unaligned headers, ordered values, exact/truncated payloads, negative and zero counts, descriptor tails, null input and invalid output arguments.
- [x] Pass branch-push Express host-contract CI [47791879411].
- [x] Pass PR-head Express host-contract CI [47791905552], MergeGuard [47791905585] and full Windows Trinity/QEMU CI [47791905424].
- [x] Pass merge-push Express host-contract CI [47794164860].
- [x] Pass merge-push full Windows Trinity/QEMU CI [47794164839].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glDrawArrays fixed headers (Chunk 109)

- [x] Replace legacy raw guest-pointer reads in `glDrawArrays_origin` and `glDrawArraysInstanced_origin` with bounded fixed-size payload materialization.
- [x] Decode the 12-byte mode/first/count and 16-byte mode/first/count/instance-count headers using alignment-safe `memcpy`.
- [x] Preserve signed `GLint first`, `GLsizei count` and `GLsizei instancecount` values without adding host-side GL parameter policy.
- [x] Read only the required header prefix and ignore unused descriptor tail capacity.
- [x] Preserve function IDs, field order, GL dispatch helpers and Direct Express transport layout.
- [x] Add portable C99 tests for unaligned payloads, exact/truncated headers, descriptor tails, null inputs, missing outputs and signed-field preservation.
- [x] Pass PR-head Express host-contract [47795110276], MergeGuard [47795110473] and full Windows Trinity/QEMU [47795110331].
- [x] Pass merge-push Express host-contract [47796455063].
- [ ] Pass merge-push full Windows Trinity/QEMU [47796455289] (running at the current checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded bound glDrawElementsInstanced fixed header (Chunk 110)

- [x] Replace raw guest-pointer casts and fallback copies in `FUNID_glDrawElementsInstanced_with_bound` with bounded materialization of the required fixed header.
- [x] Decode the existing 24-byte `mode + count + type + 64-bit indices offset + instancecount` layout using alignment-safe `memcpy`.
- [x] Preserve signed `count`, signed `instancecount`, the full 64-bit index offset, field order, function ID, GL dispatch and Direct Express transport layout.
- [x] Read only the required header prefix and ignore unused descriptor tail capacity.
- [x] Add portable C99 tests for unaligned input, exact/truncated capacities, descriptor tails, signed values, 64-bit offset preservation, null payloads and missing outputs.
- [x] Pass branch-push Express host-contract CI [48079880643](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079880643), [48079895967](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079895967) and [48079908700](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079908700).
- [x] Pass PR-head Express host-contract CI [47797594915], MergeGuard [47797594916] and full Windows Trinity/QEMU CI [47797594861].
- [x] Pass merge-push Express host-contract [47799863860] and full Windows Trinity/QEMU CI [47799863842].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glDrawElements fixed header (Chunk 111)

- [x] Replace raw guest-pointer casts and fallback copies in
  `FUNID_glDrawElements_with_bound` with bounded materialization of the
  required fixed header.
- [x] Decode the existing 20-byte `mode + count + type + 64-bit indices`
  layout with an alignment-safe C99 `memcpy` decoder.
- [x] Preserve signed `count`, the complete 64-bit index offset, field order,
  function ID, GL dispatch and Direct Express transport layout.
- [x] Read only the required header prefix and ignore unused descriptor tail
  capacity.
- [x] Add portable C99 checks for unaligned input, exact/truncated headers,
  descriptor tails, signed values, 64-bit offset preservation, null payloads
  and missing output pointers.
- [x] Pass branch-push Express host-contract CI [47800345176], [47800360603], [47800371591] and [47800378015].
- [x] Pass PR-head Express host-contract CI [47800472578], MergeGuard [47800472738] and full Windows Trinity/QEMU CI [47800472591].
- [x] Pass merge-push Express host-contract CI [47802213648].
- [x] Pass merge-push full Windows Trinity/QEMU CI [47802213500].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.



## Bounded unbound glDrawElementsInstanced fixed header (Chunk 112)

- [x] Replace raw guest-pointer casts and fallback copies in
  `FUNID_glDrawElementsInstanced_without_bound` with bounded materialization
  of the required fixed header.
- [x] Decode the existing 16-byte `mode + count + type + instancecount`
  header with a portable C99 `memcpy` decoder.
- [x] Preserve signed count and instance count, field order, function ID,
  separate second-parameter index payload, Direct Express transport and GL
  dispatch.
- [x] Read only the required header prefix and ignore unused descriptor tail.
- [x] Add portable C99 cases for unaligned input, exact/truncated headers,
  descriptor tails, signed values, null payloads and missing output pointers.
- [x] Pass branch-push Express host-contract CI [47802763470], [47802775289], [47802787385] and [47802794315].
- [x] Pass PR-head Express host-contract [47802866641], MergeGuard [47802865624] and full Windows Trinity/QEMU CI [47802866417].
- [x] Pass merge-push Express host-contract CI [47804669187].
- [x] Pass merge-push full Windows Trinity/QEMU CI [47804669200].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded unbound glDrawElements fixed header (Chunk 113)

- [x] Replace raw guest-pointer reads and fallback copies in
  `FUNID_glDrawElements_without_bound` with bounded materialization of the
  required fixed header.
- [x] Decode the existing 12-byte `mode + count + type` header using a
  portable C99 `memcpy` decoder while preserving signed count values.
- [x] Preserve the function ID, field order, second-parameter index payload,
  Direct Express transport layout and existing GL dispatch.
- [x] Read only the required 12-byte prefix and ignore unused descriptor tail
  capacity.
- [x] Add portable C99 tests for unaligned input, exact/truncated headers,
  descriptor tails, signed values, null input and missing output pointers.
- [ ] Pass branch-push Express host-contract CI (no final branch-push run was returned).
- [x] Pass PR-head Express host-contract [47805667615], MergeGuard [47805667409] and full Windows Trinity/QEMU CI [47805667428].
- [x] Pass merge-push Express host-contract CI [47807965003].
- [x] Pass merge-push full Windows Trinity/QEMU CI [47807964802].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded unbound glDrawRangeElements fixed header (Chunk 114)

- [x] Replace the raw guest-pointer cast and fallback copy in
  `FUNID_glDrawRangeElements_without_bound` with bounded guest-payload
  materialization.
- [x] Decode the existing 20-byte `mode + start + end + count + type` header
  with alignment-safe C99 `memcpy`, preserving the signed count.
- [x] Preserve the function ID, field order, separate second-parameter indices
  payload, Direct Express transport and existing GL dispatch.
- [x] Read only the required 20-byte prefix and ignore unused descriptor tail
  capacity.
- [x] Add C99 tests for unaligned input, exact/truncated headers, descriptor
  tails, signed count, null payloads and every missing output pointer.
- [x] Pass branch-push Express host-contract CI [47808190893], [47808198614], [47808216624] and [47808223497].
- [x] Pass PR-head Express host-contract [47808406697], MergeGuard [47808406722] and full Windows Trinity/QEMU CI [47808406782].
- [x] Pass merge-push Express host-contract CI [47810154164].
- [x] Pass merge-push full Windows Trinity/QEMU CI [47810154370].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded bound glDrawRangeElements fixed header (Chunk 115)

- [x] Replace raw guest-pointer reads and fallback allocation in
  `FUNID_glDrawRangeElements_with_bound` with bounded guest-payload
  materialization.
- [x] Decode the existing 28-byte `mode + start + end + count + type + 64-bit
  indices offset` header using a portable C99 decoder and alignment-safe
  `memcpy`.
- [x] Preserve the complete 64-bit `GLsizeiptr` offset, signed `GLsizei`
  count, field order, function ID and existing bound-buffer dispatch.
- [x] Read only the required 28-byte prefix and ignore unused descriptor tail
  capacity.
- [x] Add portable C99 tests for unaligned input, exact/truncated headers,
  tail capacity, signed count, full 64-bit offset, null payload and all
  missing output pointers.
- [x] Pass branch-push Express host-contract CI [47810516698], [47810524171], [47810539521] and [47810547407].
- [x] Pass PR-head Express host-contract [47810700976], MergeGuard [47810701433] and full Windows Trinity/QEMU CI [47810700921].
- [x] Pass merge-push Express host-contract [47812091239] and full Windows Trinity/QEMU CI [47812091067].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded bound glVertexAttribPointer fixed header (Chunk 116)

- [x] Replace the raw guest-pointer casts and fallback allocation in
  `FUNID_glVertexAttribPointer_with_bound` with bounded guest-payload
  materialization.
- [x] Decode the existing 28-byte header as `index + size + type +
  normalized-slot + stride + 64-bit pointer offset` using a portable C99
  decoder and alignment-safe `memcpy`.
- [x] Preserve the signed `GLint size` and `GLsizei stride`, complete
  64-bit `GLintptr` pointer offset, normalized byte, field order, function
  ID, bound-buffer semantics and existing dispatch.
- [x] Treat the normalized value as the first byte of its existing four-byte
  transport slot and ignore the three padding bytes.
- [x] Add C99 tests for unaligned input, exact/truncated headers, descriptor
  tails, signed values, padding preservation, full 64-bit offset, null payload
  and every missing output pointer.
- [ ] Pass branch-push Express host-contract CI (no push run was returned for the exact head).
- [x] Pass PR-head Express host-contract [47814136847], MergeGuard [47814136776] and full Windows Trinity/QEMU [47814136909].
- [x] Pass merge-push Express host-contract [47815561237].
- [x] Pass merge-push full Windows Trinity/QEMU [47815561192].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.



## Bounded glVertexAttribPointer offset fixed header (Chunk 117)

- [x] Replace the raw guest-pointer casts and fallback allocation in
  `FUNID_glVertexAttribPointer_offset` with bounded guest-payload
  materialization.
- [x] Decode the existing 32-byte record as index, unsigned size, type,
  normalized byte in its four-byte slot, signed stride, parent-buffer index
  and the full 64-bit offset using alignment-safe C99 `memcpy`.
- [x] Preserve function ID, field order, unsigned `GLuint size`, signed
  `GLsizei stride`, normalized-slot padding, parent index, 64-bit
  `GLintptr` offset and existing dispatch.
- [x] Add portable C99 checks for unaligned input, exact/truncated headers,
  descriptor tail capacity, field preservation, normalized padding, null
  payload and every missing output pointer.
- [ ] Pass branch-push Express host-contract CI (no push run was returned for the exact head).
- [x] Pass PR-head Express host-contract [47816612436], MergeGuard [47816612453] and full Windows Trinity/QEMU [47816612394].
- [x] Pass merge-push Express host-contract [47818884957].
- [x] Pass merge-push full Windows Trinity/QEMU [47818884899].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded bound glVertexAttribIPointer fixed header (Chunk 118)

- [x] Replace raw guest-pointer casts and fallback allocation in
  `FUNID_glVertexAttribIPointer_with_bound` with bounded guest-payload
  materialization.
- [x] Decode the existing 24-byte record as `GLuint index`, signed
  `GLint size`, `GLenum type`, signed `GLsizei stride` and the full
  64-bit `GLintptr pointer` offset using alignment-safe C99 `memcpy`.
- [x] Preserve field order, signed size and stride, complete pointer offset,
  function ID, bound-buffer dispatch and Direct Express transport layout.
- [x] Add portable C99 checks for unaligned input, exact/truncated headers,
  unused descriptor tail, signed fields, full 64-bit offset, null payload
  and every missing output pointer.
- [ ] Pass branch-push Express host-contract CI (no push run was returned for the exact head).
- [x] Pass PR-head Express host-contract [47819956418], MergeGuard [47819956493] and full Windows Trinity/QEMU [47819956451].
- [x] Pass merge-push Express host-contract [47822234454].
- [x] Pass merge-push full Windows Trinity/QEMU [47822234502].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glVertexAttribIPointer offset fixed header (Chunk 119)

- [x] Replace raw guest-pointer casts and fallback allocation in
  `FUNID_glVertexAttribIPointer_offset` with bounded guest-payload
  materialization.
- [x] Decode the existing 28-byte record as unsigned index, signed size,
  type, signed stride, parent-buffer index and full 64-bit offset using
  alignment-safe C99 `memcpy`.
- [x] Preserve function ID, parameter field order, signed `GLint size`,
  signed `GLsizei stride`, parent-buffer dispatch and complete
  `GLintptr` offset.
- [x] Add portable C99 coverage for unaligned input, exact/truncated headers,
  descriptor tail capacity, signed fields, parent index, full 64-bit offset,
  null payload and every missing output pointer.
- [x] Pass branch-push Express host-contract CI [47823013673].
- [x] Pass PR-head Express host-contract [47823061348], MergeGuard [47823061543] and full Windows Trinity/QEMU [47823061413].
- [x] Pass merge-push Express host-contract CI [47824986528].
- [ ] Pass merge-push full Windows Trinity/QEMU [47824986933] (running at the Chunk 120 checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded unbound glVertexAttribPointer fixed header (Chunk 120)

- [x] Replace raw guest-pointer casts and fallback allocation in
  `FUNID_glVertexAttribPointer_without_bound` with bounded guest-payload
  materialization of the fixed first-parameter header.
- [x] Decode the existing 28-byte record: index, signed size, type,
  normalized byte in the existing four-byte slot, signed stride, unsigned
  data offset and unsigned data length using alignment-safe C99 `memcpy`.
- [x] Preserve the separate vertex-data payload in parameter 2 and pass
  `all_para[1].data` unchanged to the existing dispatch.
- [x] Preserve function ID, parameter ordering, signed fields, offset/length
  values and existing dispatch semantics.
- [x] Add C99 coverage for unaligned input, exact/truncated headers,
  descriptor tail capacity, normalized-slot padding, signed and unsigned
  field preservation, null payload and every missing output pointer.
- [x] Pass branch-push Express host-contract [48060501762].
- [x] Pass PR-head Express host-contract [48060585018], MergeGuard
  [48060585106] and full Windows Trinity/QEMU CI [48060584998].
- [x] Pass merge-push Express host-contract [48062091170].
- [ ] Finish merge-push full Windows Trinity/QEMU CI [48062091123]
  (build step was still running at the latest check).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded unbound glVertexAttribIPointer fixed header (Chunk 121)

- [x] Replace direct guest-pointer casts and fallback allocation in
  `FUNID_glVertexAttribIPointer_without_bound` with bounded guest-payload
  materialization of the fixed first-parameter header.
- [x] Decode the existing 24-byte record: unsigned index, signed size,
  type, signed stride, unsigned data offset and unsigned data length using
  alignment-safe C99 `memcpy`.
- [x] Preserve the independent vertex-data payload in parameter 2 and pass
  `all_para[1].data` unchanged to the existing dispatch.
- [x] Preserve function ID 365, parameter ordering, signed field values,
  unsigned offset/length values and dispatch semantics.
- [x] Add C99 coverage for unaligned input, exact/truncated capacities,
  descriptor bounds, signed/unsigned preservation, null payload and every
  missing output pointer.
- [x] Pass branch-push Express host-contract CI [48079880643](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079880643), [48079895967](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079895967) and [48079908700](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079908700).
- [x] Pass PR-head Express host-contract [48080521338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521338), MergeGuard [48080521419](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521419) and full Windows Trinity/QEMU [48080521305](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521305); merged through PR [#89](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/89) at `91e1d0f109b32c23610ae18fd3583d4d76fadfe6`.
- [x] Pass merge-push Express host-contract [48082611411](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48082611411).
- [ ] Pass merge-push full Windows Trinity/QEMU CI [48082611451](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48082611451); still running at this checkpoint.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded vertex attribute format headers (Chunk 122)

- [x] Replace raw guest-pointer casts and fallback allocation in
  `FUNID_glVertexAttribFormat` and `FUNID_glVertexAttribIFormat` with
  bounded guest-payload materialization.
- [x] Add alignment-safe C99 decoders for the packed 17-byte floating-point
  format header and 16-byte integer format header.
- [x] Preserve the exact packed field order, including the one-byte
  normalized flag immediately followed by the unaligned relative offset.
- [x] Preserve signed `GLint size`, unsigned attribute/type/relative-offset
  fields, function IDs 390/391 and original GL dispatch.
- [x] Add tests for unaligned payloads, exact/truncated lengths, descriptor
  tail capacity, signed-field preservation, null inputs and missing outputs.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glVertexAttribBinding two-GLuint header (Chunk 123)

- [x] Replace raw guest-pointer casts, unaligned `GLuint` dereferences and
  fallback guest reads in `FUNID_glVertexAttribBinding` with the shared
  bounded guest-payload helper.
- [x] Add a reusable C99 two-`uint32_t` header decoder and route the existing
  bounded two-`GLuint` host helper through it.
- [x] Preserve the exact 8-byte field order, attribute/binding values,
  function ID 392 and the original `glVertexAttribBinding` dispatch.
- [x] Add portable contract coverage for unaligned input, exact/truncated
  headers, descriptor tail capacity, full value preservation, null payload,
  and missing output pointers.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glBindVertexBuffer fixed header (Chunk 124)

- [x] Replace raw guest-pointer casts and fallback guest reads in
  `FUNID_glBindVertexBuffer` with bounded guest-payload materialization.
- [x] Decode the packed 20-byte record as two unsigned 32-bit IDs, the full
  signed 64-bit `GLintptr offset`, and signed 32-bit `GLsizei stride`
  using alignment-safe C99 `memcpy`.
- [x] Preserve function ID, field order, guest buffer ID translation through
  `get_host_buffer_id`, and the original `glBindVertexBuffer` dispatch.
- [x] Add portable C99 coverage for unaligned input, exact/truncated sizes,
  descriptor tail capacity, 64-bit signed offset, signed stride, null input
  and every missing output pointer.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glVertexAttribDivisor origin header (Chunk 125)

- [x] Replace raw guest-pointer casts, unaligned reads and fallback guest
  allocation in `FUNID_glVertexAttribDivisor_origin` with the bounded
  two-`GLuint` guest-payload helper.
- [x] Reuse the C99 two-`uint32_t` decoder and its existing contract matrix
  for exact/truncated length, alignment, descriptor tail capacity, values,
  null payload and missing output pointers.
- [x] Preserve the unsigned attribute index/divisor field order, function
  ID, and `d_glVertexAttribDivisor_origin` dispatch.
- [x] Add this operation to the protocol-contract coverage inventory.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glBindVertexArray fixed header (Chunk 126)

- [x] Replace raw guest-pointer casts and fallback allocation in
  `FUNID_glBindVertexArray_special` with the bounded single-`GLuint` helper.
- [x] Add a portable C99 single-`uint32_t` decoder and route the existing
  bounded `glv3_get_uint_param` helper through it.
- [x] Preserve the guest array ID, existing host-array diagnostic lookup,
  function ID and `d_glBindVertexArray_special` dispatch.
- [x] Add C99 checks for unaligned input, exact/truncated length, descriptor
  tail capacity, complete value preservation, null payload and missing output.
- [x] Pass PR-head Express host-contract CI [47857758021], MergeGuard
  [47857757923] and full Windows Trinity/QEMU CI [47857758310].
- [x] Pass merge-push Express host-contract [47860544643] and full Windows
  Trinity/QEMU CI [47860544460].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glBindBuffer origin fixed header (Chunk 127)

- [x] Replace raw guest-pointer casts, unaligned reads and fallback allocation
  in `FUNID_glBindBuffer_origin` with bounded
  `glv3_get_uint_uint_params` decoding.
- [x] Reuse the existing alignment-safe C99 two-`uint32_t` decoder. Preserve
  the 8-byte order: `GLenum target` followed by `GLuint buffer`.
- [x] Preserve the existing parameter-count guard, log values, function ID
  and `d_glBindBuffer_special` dispatch.
- [x] Add operation-specific C99 checks for unaligned input, exact 8-byte
  extent, descriptor tail capacity, field order/value preservation and
  truncated input.
- [x] Add `glBindBuffer_origin` to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [47891858727],
  [47891869462] and [47891875651].
- [x] Pass PR-head Express host-contract [47891991020], MergeGuard
  [47891991217] and full Windows Trinity/QEMU CI [47891991155].
- [x] Pass merge-push Express host-contract [47894640493] and full Windows
  Trinity/QEMU CI [47894640390].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glBeginTransformFeedback mode header (Chunk 128)

- [x] Replace raw guest-pointer casts, unaligned reads and fallback allocation
  in `FUNID_glBeginTransformFeedback` with bounded
  `glv3_get_uint_param` decoding.
- [x] Preserve the single 32-bit `GLenum primitiveMode` value and the original
  `glBeginTransformFeedback` GL dispatch.
- [x] Add operation-specific C99 checks for unaligned input, exact header
  extent, descriptor tail capacity, complete primitive-mode preservation and
  truncated input.
- [x] Add `glBeginTransformFeedback` to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract runs [48055072746],
  [48055082129] and [48055087997].
- [x] Pass PR-head Express host-contract [48055176395], MergeGuard
  [48055176316] and full Windows Trinity/QEMU CI [48055176333].
- [x] Pass merge-push Express host-contract [48057419119] and full Windows
  Trinity/QEMU CI [48057419122].

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glBindBufferRange mixed-width header (Chunk 129)

- [x] Replace the legacy raw guest-pointer casts, unaligned field reads and
  fallback allocation in `FUNID_glBindBufferRange` with bounded guest-payload
  decoding.
- [x] Add an alignment-safe C99 decoder for the exact 28-byte record:
  `GLenum target`, `GLuint index`, `GLuint buffer`, signed 64-bit
  `GLintptr offset`, signed 64-bit `GLsizeiptr size`.
- [x] Preserve guest field order, the parameter-count guard, host-buffer
  diagnostic translation, logging and `d_glBindBufferRange_special` dispatch.
- [x] Keep the diagnostic end calculation defined for signed 64-bit overflow
  by saturating only the logged endpoint. The decoded offset and size passed
  to the GL dispatch remain unchanged.
- [x] Add C99 tests for unaligned input, exact/truncated length, descriptor
  tail capacity, all fields, signed 64-bit extrema and missing outputs.
- [x] Add `glBindBufferRange` to the protocol-contract coverage inventory.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glBindBufferBase three-GLuint header (Chunk 130)

- [x] Replace raw guest-pointer casts, unaligned field reads and legacy
  fallback allocation in `FUNID_glBindBufferBase` with bounded guest-payload
  materialization.
- [x] Add an alignment-safe C99 decoder for the exact 12-byte record:
  `GLenum target`, `GLuint index`, `GLuint buffer`.
- [x] Preserve the existing parameter-count guard, field order and
  `d_glBindBufferBase_special` dispatch.
- [x] Add C99 checks for unaligned input, exact/truncated extent, descriptor
  tail capacity, field order, null payload and missing outputs.
- [x] Add `glBindBufferBase` to the protocol-contract coverage inventory.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glBindTexture target/texture header (Chunk 131)

- [x] Replace raw guest-pointer casts, unaligned reads and fallback allocation
  in `FUNID_glBindTexture` with bounded guest-payload materialization.
- [x] Add an alignment-safe C99 decoder for the exact 8-byte record:
  `GLenum target` followed by `GLuint texture`.
- [x] Preserve the parameter-count guard, field order and
  `d_glBindTexture_special` dispatch.
- [x] Add C99 checks for unaligned input, exact/truncated extent, descriptor
  tail capacity, field ordering, null payload and missing outputs.
- [x] Add `glBindTexture` to the protocol-contract coverage inventory.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glBindRenderbuffer target/renderbuffer header (Chunk 132)

- [x] Replace raw guest-pointer casts, unaligned reads and fallback allocation
  in `FUNID_glBindRenderbuffer` with bounded guest-payload materialization.
- [x] Add an alignment-safe C99 decoder for the exact 8-byte record:
  `GLenum target` followed by `GLuint renderbuffer`.
- [x] Preserve the parameter-count guard, target/renderbuffer field order,
  guest-to-host renderbuffer ID translation and `glBindRenderbuffer`
  dispatch.
- [x] Add C99 checks for unaligned input, exact/truncated extent, descriptor
  tail capacity, field ordering, null payload and missing outputs.
- [x] Add `glBindRenderbuffer` to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI.
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glBindSampler unit/sampler header (Chunk 133)

- [x] Replace raw guest-pointer casts, unaligned reads and legacy fallback
  allocation in `FUNID_glBindSampler` with bounded guest-payload materialization.
- [x] Add an alignment-safe C99 decoder for the exact 8-byte record:
  `GLuint unit` followed by `GLuint sampler`.
- [x] Preserve the parameter-count guard, guest-to-host sampler ID translation
  and `glBindSampler` dispatch.
- [x] Add C99 checks for unaligned input, exact/truncated extent, descriptor
  tail capacity, field ordering, null payload and missing outputs.
- [x] Add `glBindSampler` to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI (runs [48073438493](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073438493), [48073459040](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073459040), [48073470095](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073470095) and [48073479781](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073479781)).
- [x] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI (PR [#87](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/87)). Submitted as [PR #87](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/87).
- [x] Pass merge-push Express host-contract CI
  ([48075736328](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48075736328)).
- [ ] Pass merge-push full Windows Trinity/QEMU CI
  ([48075736321](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48075736321) is still running).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded glBindFramebuffer target/framebuffer header (Chunk 134)

- [x] Replace raw guest-pointer casts, unaligned reads and legacy fallback
  allocation in `FUNID_glBindFramebuffer` with bounded guest-payload materialization.
- [x] Add an alignment-safe C99 decoder for the exact 8-byte record:
  `GLenum target` followed by `GLuint framebuffer`.
- [x] Preserve the parameter-count guard, guest-to-host framebuffer ID
  translation and `d_glBindFramebuffer_special` dispatch.
- [x] Add C99 checks for unaligned input, exact/truncated extent, descriptor
  tail capacity, field ordering, null payload and missing outputs.
- [x] Add `glBindFramebuffer` to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI (runs [48076054096](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076054096), [48076079794](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076079794), [48076095138](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076095138) and [48076107462](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076107462)).
- [x] Pass PR-head Express host-contract [48076632271](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076632271), MergeGuard and full Windows Trinity/QEMU [48076630845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076630845); merged through PR [#88](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/88) at `a9d134cd570b36467912e9a4a97a4ef612399cfc`.
- [x] Pass merge-push Express host-contract [48079184756](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079184756) and full Windows Trinity/QEMU [48079184740](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079184740).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glBindProgramPipeline single-GLuint header (Chunk 135)

- [x] Replace the raw guest-pointer cast and legacy fallback allocation in
  `FUNID_glBindProgramPipeline` with bounded `glv3_get_uint_param`
  materialization.
- [x] Reuse the existing alignment-safe C99 single-`uint32_t` decoder for
  the exact 4-byte `GLuint pipeline` header instead of introducing a
  duplicate operation-specific decoder.
- [x] Preserve the parameter-count guard, guest-to-host pipeline-name
  translation and `glBindProgramPipeline` dispatch.
- [x] Extend the C99 single-`GLuint` contract checks to identify the
  `glBindProgramPipeline` header, including unaligned input, exact extent,
  descriptor tail capacity, truncation, null payload and missing output.
- [x] Add `glBindProgramPipeline` to the protocol-contract coverage inventory.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glBindTransformFeedback target/feedback-ID header (Chunk 136)

- [x] Replace raw guest-pointer casts, unaligned reads and legacy fallback
  allocation in `FUNID_glBindTransformFeedback` with bounded guest-payload
  decoding.
- [x] Reuse `glv3_get_enum_index_params` and the existing alignment-safe
  `express_gpu_gl_two_uint_header_decode` for the fixed 8-byte record:
  `GLenum target` followed by `GLuint feedback_id`.
- [x] Harden the shared enum/index helper with explicit 32-bit type-width
  checks and checked decoder output before assigning typed values.
- [x] Preserve the parameter-count guard, target/feedback-ID field order,
  guest-to-host feedback-ID translation and `glBindTransformFeedback`
  dispatch.
- [x] Add operation-specific C99 checks for unaligned input, exact extent,
  descriptor tail capacity, field ordering and truncated-header rejection.
- [x] Add `glBindTransformFeedback` to the protocol-contract coverage inventory.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass PR-head Express host-contract CI, MergeGuard and full Windows
  Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.
## Bounded glBindAttribLocation program/index/name payload (Chunk 137)

- [x] Replace raw guest-pointer casts, unaligned GLuint reads and legacy
  fallback allocation in FUNID_glBindAttribLocation.
- [x] Decode the fixed 8-byte GLuint program + GLuint index prefix using
  the existing alignment-safe C99 two-uint32_t decoder.
- [x] Bound the trailing attribute name to the remaining payload extent and
  require a NUL terminator within that exact range before host GL dispatch.
- [x] Preserve guest-to-host program-name translation, index value,
  operation ID, parameter order and glBindAttribLocation dispatch.
- [x] Add C99 checks for unaligned input, value/order preservation,
  truncated headers, missing outputs, bounded NUL termination and
  unterminated names.
- [x] Add glBindAttribLocation to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48087778100](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48087778100).
- [x] Pass PR-head Express host-contract [48087877739](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48087877739), MergeGuard [48087877605](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48087877605) and full Windows Trinity/QEMU [48087877619](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48087877619).
- [x] Pass merge-push Express host-contract [48090737371](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48090737371) and full Windows Trinity/QEMU [48090736610](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48090736610).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.
## Bounded glMemoryBarrier bitfield header (Chunk 138)

- [x] Replace raw guest-pointer casts, unaligned GLbitfield reads and
  legacy fallback allocation in FUNID_glMemoryBarrier.
- [x] Reuse glv3_get_uint_param and the existing alignment-safe C99
  single-uint32_t decoder for the fixed 4-byte GLbitfield value.
- [x] Preserve the parameter-count guard, complete bitfield value,
  function ID and glMemoryBarrier dispatch.
- [x] Add C99 contract coverage for unaligned input, complete bitfield
  preservation, descriptor tail capacity, truncated input, null input
  and missing output.
- [x] Add glMemoryBarrier to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48095268683](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48095268683).
- [x] Pass exact-head PR Express host-contract [48095476566](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48095476566), MergeGuard [48095476838](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48095476838) and full Windows Trinity/QEMU [48095476406](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48095476406).
- [x] Pass merge-push Express host-contract [48098100688](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48098100688) and full Windows Trinity/QEMU [48098100472](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48098100472).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glMemoryBarrierByRegion bitfield header (Chunk 139)

- [x] Replace raw guest-pointer casts, unaligned GLbitfield reads and
  legacy fallback allocation in FUNID_glMemoryBarrierByRegion.
- [x] Reuse glv3_get_uint_param and the alignment-safe C99 single-uint32_t
  decoder for its fixed 4-byte GLbitfield input.
- [x] Preserve the parameter-count guard, complete bitfield value,
  function ID and glMemoryBarrierByRegion dispatch.
- [x] Add operation-specific C99 tests for unaligned input, full-value
  preservation, descriptor-tail capacity, truncated input, null input
  and missing output.
- [x] Add glMemoryBarrierByRegion to the protocol-contract inventory.
- [x] Pass branch-push Express host-contract CI [48100515403](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48100515403).
- [x] Pass exact-head PR Express host-contract [48100592360](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48100592360), MergeGuard [48100592383](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48100592383) and full Windows Trinity/QEMU [48100592414](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48100592414).
- [x] Pass merge-push Express host-contract [48103373071](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48103373071).
- [ ] Pass merge-push full Windows Trinity/QEMU [48103373063](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48103373063) (running at the Chunk 140 checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glFramebufferParameteri target/pname/parameter header (Chunk 140)

- [x] Replace raw guest-pointer casts, unaligned GLenum/GLint reads and
  legacy fallback allocation in FUNID_glFramebufferParameteri.
- [x] Add a bounded host helper using the existing C99 three-uint32_t decoder
  with explicit GLenum/GLint width checks.
- [x] Preserve the exact target, pname and signed GLint parameter bit pattern,
  function ID and glFramebufferParameteri dispatch.
- [x] Add C99 checks for unaligned input, field order, negative GLint
  preservation, descriptor tail capacity, truncated input, null input
  and missing outputs.
- [x] Add glFramebufferParameteri to the protocol-contract inventory.
- [x] Pass branch-push Express host-contract CI [48104622488](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48104622488).
- [x] Pass exact-head PR Express host-contract [48104687210](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48104687210), MergeGuard [48104687499](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48104687499) and full Windows Trinity/QEMU [48104687467](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48104687467).
- [x] Pass merge-push Express host-contract [48107400065](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48107400065) and full Windows Trinity/QEMU [48107400156](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48107400156).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glSampleMaski mask-number/mask header (Chunk 141)

- [x] Replace raw guest-pointer casts, unaligned GLuint/GLbitfield reads
  and legacy fallback allocation in FUNID_glSampleMaski.
- [x] Reuse glv3_get_uint_uint_params and the alignment-safe C99 two-uint32_t
  decoder for the fixed 8-byte GLuint maskNumber + GLbitfield mask header.
- [x] Require both host field widths to match the 32-bit wire representation.
- [x] Preserve maskNumber/mask order, full mask bits, function ID and
  glSampleMaski dispatch.
- [x] Add C99 checks for unaligned input, exact field order, full mask bits,
  descriptor tail capacity, truncated input, null input and missing outputs.
- [x] Add glSampleMaski to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48118437374](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48118437374).
- [x] Pass exact-head PR Express host-contract [48118479397](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48118479397), MergeGuard [48118479417](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48118479417) and full Windows Trinity/QEMU [48118479578](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48118479578).
- [x] Pass merge-push Express host-contract [48121060119](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48121060119) and full Windows Trinity/QEMU [48121059987](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48121059987).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glTexStorage2DMultisample packed input header (Chunk 142)

- [x] Replace raw guest-pointer casts, unaligned reads and legacy fallback
  allocation in FUNID_glTexStorage2DMultisample.
- [x] Add a C99 decoder for the exact packed 21-byte record:
  GLenum target, signed GLsizei samples, GLenum internalformat,
  signed GLsizei width, signed GLsizei height and one GLboolean byte.
- [x] Validate the host GL field widths and materialize only the required
  guest payload bytes before decoding.
- [x] Preserve all field values, parameter order, function ID and DSA/non-DSA
  glTexStorage2DMultisample dispatch paths.
- [x] Add C99 tests for unaligned input, mixed signed/unsigned field order,
  one-byte boolean preservation, descriptor tail capacity, truncation,
  null input and missing outputs.
- [x] Add glTexStorage2DMultisample to protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48126129299](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126129299).
- [x] Pass exact-head PR Express host-contract [48126190885](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126190885), MergeGuard [48126190545](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126190545) and full Windows Trinity/QEMU [48126190864](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126190864).
- [x] Pass merge-push Express host-contract [48128247369](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48128247369).
- [ ] Pass merge-push full Windows Trinity/QEMU [48128246986](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48128246986) (running at the Chunk 143 checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

## Bounded glDiscardFramebufferEXT counted attachment payload (Chunk 143)

- [x] Replace raw guest-pointer casts, unaligned target/count reads and
  legacy fallback allocation in FUNID_glDiscardFramebufferEXT.
- [x] Add a C99 decoder for the fixed target/count prefix and counted GLenum
  attachment array, with checked prefix-plus-array sizing.
- [x] Preserve negative GLsizei counts for normal OpenGL error handling;
  require the complete attachment array for positive counts; permit zero
  count with only the fixed prefix.
- [x] Copy attachments into aligned host storage before applying the existing
  GL_COLOR/GL_DEPTH/GL_STENCIL to attachment-point mapping.
- [x] Preserve the function ID, parameter-count guard and
  glInvalidateFramebuffer dispatch.
- [x] Add C99 tests for unaligned input, field order, counted values,
  descriptor tail capacity, truncation, insufficient output capacity,
  null/missing outputs, zero count and negative-count passthrough.
- [x] Add glDiscardFramebufferEXT to the protocol-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48251959138](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48251959138) and [48251986625](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48251986625).
- [x] Pass exact-head PR Express host-contract [48252133847](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48252133847), MergeGuard [48252133700](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48252133700) and full Windows Trinity/QEMU [48252133854](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48252133854).
- [x] Pass merge-push Express host-contract [48253551367](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48253551367).
- [ ] Pass merge-push full Windows Trinity/QEMU [48253551464](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48253551464) (running at the Chunk 150 checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded texture parameter setter payloads (Chunk 144)

- [x] Replace raw guest-pointer casts and legacy fallback allocation in
  `FUNID_glTexParameterf` and `FUNID_glTexParameteri` with bounded 12-byte
  record decoding and aligned `memcpy` extraction.
- [x] Replace direct guest-pointer vector reads in `FUNID_glTexParameterfv`
  and `FUNID_glTexParameteriv` with bounded target/pname prefix decoding,
  existing `gl_pname_size(pname)`-derived array sizing and aligned host copies.
- [x] Check overflow-safe prefix-plus-array sizing and materialize only the
  required guest payload bytes.
- [x] Preserve DSA/non-DSA dispatch, the external-texture binding/active-texture
  restore path, function IDs 216/217/290/291, parameter ordering and wire layout.
- [x] Add C99 regression coverage for unaligned input, scalar/vector payloads,
  exact lengths, descriptor tails, truncation, invalid widths, missing outputs
  and size overflow.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48251959138](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48251959138) and [48251986625](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48251986625).
- [x] Pass exact-head PR Express host-contract [48252133847](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48252133847), MergeGuard [48252133700](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48252133700) and full Windows Trinity/QEMU [48252133854](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48252133854).
- [x] Pass merge-push Express host-contract [48253551367](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48253551367) and full Windows Trinity/QEMU [48253551464](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48253551464).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point texture parameter setter payload (Chunk 145)

- [x] Replace raw guest-pointer casts and legacy fallback allocation in
  `FUNID_glTexParameterx` (function ID 362) with the bounded texture-parameter
  payload materializer used by Chunk 144.
- [x] Validate the fixed 12-byte `GLenum target + GLenum pname + GLint param`
  record and extract the signed fixed-point value using aligned `memcpy`.
- [x] Preserve `d_glTexParameterx_special`, function ID, field ordering,
  signed parameter bits and transport layout.
- [x] Add C99 regression coverage for unaligned input, negative value
  preservation, exact extent, descriptor tail and truncated input.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48239311088](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48239311088), [48239317118](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48239317118) and [48239323446](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48239323446).
- [x] Pass exact-head PR Express host-contract [48239478479](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48239478479), MergeGuard [48239478555](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48239478555) and full Windows Trinity/QEMU [48239478500](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48239478500).
- [x] Pass merge-push Express host-contract [48241211506](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48241211506).
- [ ] Pass merge-push full Windows Trinity/QEMU [48241211499](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48241211499) (running at this checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.



## Bounded shade-model GLenum payload (Chunk 146)

- [x] Replace raw guest-pointer casts and legacy fallback allocation in
  `FUNID_glShadeModel` (function ID 363) with the existing bounded
  single-32-bit payload decoder.
- [x] Preserve the enum bit pattern and existing
  `d_glShadeModel_special` dispatch, function ID and transport layout.
- [x] Add C99 regression checks for unaligned input, enum preservation,
  descriptor tail, truncation and null input.
- [x] Add `glShadeModel` to the host-contract coverage inventory and update
  the graphics protocol map.
- [x] Pass branch-push Express host-contract CI [48241909133](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48241909133), [48241916489](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48241916489) and [48241921905](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48241921905).
- [x] Pass exact-head PR Express host-contract [48242072411](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48242072411), MergeGuard [48242072309](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48242072309) and full Windows Trinity/QEMU [48242072337](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48242072337).
- [x] Pass merge-push Express host-contract [48243754959](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48243754959).
- [ ] Pass merge-push full Windows Trinity/QEMU [48243754844](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48243754844) (running at this checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point texture environment setter payload (Chunk 147)

- [x] Replace raw guest-pointer reads and whole-descriptor fallback allocation
  in `FUNID_glTexEnvx` (function ID 361).
- [x] Reuse the bounded guest-payload materializer and generalized
  `glv3_get_enum_enum_glint_params` decoder for the fixed 12-byte
  `GLenum target + GLenum pname + GLfixed param` record.
- [x] Preserve the signed fixed-point bit pattern using `memcpy`, plus the
  existing `d_glTexEnvx_special` dispatch, function ID, parameter ordering
  and transport layout.
- [x] Add C99 coverage for unaligned input, target/pname ordering, negative
  fixed-point values, descriptor tails, truncation and null input.
- [x] Add `glTexEnvx` to the host-contract coverage inventory and update the
  graphics protocol map.
- [x] Pass branch-push Express host-contract CI [48245159193](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48245159193), [48245169520](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48245169520) and [48245176256](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48245176256).
- [x] Pass exact-head PR Express host-contract [48245378531](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48245378531), MergeGuard [48245378642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48245378642) and full Windows Trinity/QEMU [48245378577](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48245378577).
- [x] Pass merge-push Express host-contract [48247173288](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48247173288) and full Windows Trinity/QEMU [48247173331](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48247173331).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded texture environment setter payloads (Chunk 148)

- [x] Replace raw guest-pointer reads and whole-descriptor fallback allocation
  in `FUNID_glTexEnvf` (function ID 359) and `FUNID_glTexEnvi`
  (function ID 360).
- [x] Reuse `glv3_get_enum_enum_glint_params` to validate/materialize the
  fixed 12-byte `GLenum target + GLenum pname + 32-bit value` record.
- [x] Preserve float payload bits with a fixed-width `GLint` container and
  `memcpy` into `GLfloat`; preserve the integer operation's signed `GLint`.
- [x] Preserve both existing special dispatches, function IDs, field order,
  parameter guards, payload width and transport layout.
- [x] Add C99 coverage for unaligned input, target/pname order, exact float
  bit preservation, negative integer values, descriptor tails, truncation
  and null payloads.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48249246727](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48249246727), [48249320060](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48249320060), [48249370473](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48249370473) and [48249589196](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48249589196).
- [x] Pass exact-head PR Express host-contract [48249637173](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48249637173), MergeGuard [48249637178](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48249637178) and full Windows Trinity/QEMU [48249637177](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48249637177).
- [x] Pass merge-push Express host-contract [48251567694](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48251567694).
- [x] Pass merge-push full Windows Trinity/QEMU [48251567729](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48251567729).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded texture-generation fixed-point setter (Chunk 149)

- [x] Replace raw guest-pointer reads and whole-descriptor fallback allocation
  in `FUNID_glTexGenxOES` (function ID 269).
- [x] Reuse `glv3_get_enum_enum_glint_params` to validate/materialize the
  fixed 12-byte `GLenum coord + GLenum pname + GLfixed param` record.
- [x] Preserve the signed fixed-point bit pattern with a fixed-width `GLint`
  container and `memcpy` into `GLfixed`.
- [x] Preserve the existing `glTexGenxOES` dispatch, function ID, field order,
  parameter-count guard, payload width and transport layout.
- [x] Add C99 checks for unaligned input, coord/pname order, negative fixed-point
  preservation, descriptor tails, truncation and null input.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48254522376](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254522376), [48254535775](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254535775), [48254544428](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254544428) and final-head [48254719274](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254719274).
- [x] Pass exact-head PR Express host-contract [48254837422](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254837422), MergeGuard [48254837499](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254837499) and full Windows Trinity/QEMU [48254837376](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254837376).
- [x] Pass merge-push Express host-contract [48256717457](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48256717457) and full Windows Trinity/QEMU [48256717689](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48256717689).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point texture-generation vector payload (Chunk 150)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glTexGenxvOES` (function ID 336).
- [x] Resolve the pname-sized value count explicitly: one value for
  `GL_TEXTURE_GEN_MODE_OES`, four for `GL_OBJECT_PLANE` and
  `GL_EYE_PLANE`, with the existing one-value fallback for other pnames.
- [x] Validate the full packed `GLenum coord + GLenum pname + GLfixed[]`
  extent through bounded guest-payload materialization.
- [x] Copy the complete fixed-point vector into aligned host storage before
  the existing `glTexGenxvOES` dispatch.
- [x] Preserve function ID, coord/pname/value ordering, parameter guard and
  transport layout.
- [x] Add C99 coverage for pname counts, unaligned vector input, signed
  fixed-point preservation, descriptor tails, truncation, null input and
  multiplication overflow.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48254522376](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254522376), [48254535775](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254535775), [48254544428](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254544428) and final-head [48254719274](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254719274).
- [x] Pass exact-head PR Express host-contract [48254837422](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254837422), MergeGuard [48254837499](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254837499) and full Windows Trinity/QEMU [48254837376](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48254837376).
- [x] Pass merge-push Express host-contract [48256717457](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48256717457) and full Windows Trinity/QEMU [48256717689](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48256717689).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point texture-environment vector payload (Chunk 151)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glTexEnvxvOES` (function ID 334).
- [x] Reuse `glv3_get_texture_parameter_payload` to validate/materialize the
  packed `GLenum target + GLenum pname + GLfixed[]` record.
- [x] Preserve the existing `gl_pname_size(pname)` count rule, including
  four values for `GL_TEXTURE_ENV_COLOR` and one for scalar pnames.
- [x] Copy the complete fixed-point vector into aligned host storage before
  the existing `glTexEnvxvOES` dispatch.
- [x] Preserve function ID, target/pname/value ordering, parameter guard and
  transport layout.
- [x] Add C99 checks for unaligned input, signed fixed-point values,
  descriptor tails, truncation, null payload, overflow and scalar pnames.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48259097899](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48259097899), [48259105916](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48259105916) and final-head [48259233062](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48259233062).
- [x] Pass exact-head PR Express host-contract [48259458195](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48259458195), MergeGuard [48259458270](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48259458270) and full Windows Trinity/QEMU [48259458316](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48259458316).
- [x] Pass merge-push Express host-contract [48261073695](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48261073695) and full Windows Trinity/QEMU [48261073703](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48261073703).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point fog vector payload (Chunk 152)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glFogxvOES` (function ID 327).
- [x] Add a bounded single-`GLenum` vector layout validator for the packed
  `GLenum pname + GLfixed[]` payload.
- [x] Resolve vector length with the existing `gl_pname_size(pname)` rule.
- [x] Copy the complete fixed-point vector into aligned host storage before
  the existing `glFogxvOES` dispatch.
- [x] Preserve function ID, pname/value ordering, parameter guard and
  transport layout.
- [x] Add C99 coverage for unaligned four-value fog color input, signed
  fixed-point values, descriptor tails, truncation, null input, overflow
  and scalar pname payloads.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract [48269055907](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269055907).
- [x] Pass exact-head PR Express host-contract [48269191045](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269191045), MergeGuard [48269190916](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269190916) and full Windows Trinity/QEMU [48269190912](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269190912).
- [x] Pass merge-push Express host-contract [48270988064](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48270988064).
- [x] Pass merge-push full Windows Trinity/QEMU [48270988084](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48270988084).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point light-model vector payload (Chunk 153)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glLightModelxvOES` (function ID 328).
- [x] Reuse the bounded single-`GLenum` vector materializer and existing
  `gl_pname_size(pname)` value-count rule.
- [x] Copy the complete signed `GLfixed` vector into aligned host storage
  before the existing `glLightModelxvOES` dispatch.
- [x] Preserve function ID, pname/value ordering, parameter guard and
  transport layout.
- [x] Add C99 checks for unaligned four-value ambient input, signed fixed-point
  bits, descriptor tails, truncation, null input, overflow and scalar pnames.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract CI [48269055907](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269055907).
- [x] Pass exact-head PR Express host-contract [48269191045](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269191045), MergeGuard [48269190916](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269190916) and full Windows Trinity/QEMU [48269190912](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48269190912).
- [x] Pass merge-push Express host-contract [48270988064](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48270988064) and full Windows Trinity/QEMU [48270988084](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48270988084).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point light vector payload (Chunk 154)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glLightxvOES` (function ID 329).
- [x] Add a generic bounded two-enum vector layout validator while retaining
  the existing texture-parameter decoder as a backward-compatible wrapper.
- [x] Reuse the generalized two-enum vector materializer for the packed
  `GLenum light + GLenum pname + GLfixed[]` record.
- [x] Derive the value count from the existing `gl_pname_size(pname)` table
  and copy values into aligned host storage before the existing dispatch.
- [x] Preserve function ID, light/pname/value order, parameter guard,
  dispatch and transport layout.
- [x] Add C99 coverage for unaligned `GL_POSITION`, signed values,
  descriptor tails, truncation, null input, overflow, missing outputs,
  scalar `GL_SPOT_EXPONENT` and three-value `GL_SPOT_DIRECTION`.
- [x] Update the graphics protocol map and host-contract inventory.
- [x] Pass branch-push Express host-contract [48272872044](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48272872044).
- [x] Pass exact-head PR Express host-contract [48272923789](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48272923789), MergeGuard [48272923650](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48272923650) and full Windows Trinity/QEMU [48272923822](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48272923822).
- [x] Pass merge-push Express host-contract [48274726935](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48274726935) and full Windows Trinity/QEMU [48274726843](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48274726843).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point material vector payload (Chunk 155)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glMaterialxvOES` (function ID 331).
- [x] Reuse the generic bounded two-enum vector materializer for the packed
  `GLenum face + GLenum pname + GLfixed[]` payload.
- [x] Preserve the existing `gl_pname_size(pname)` count rule and copy the
  complete fixed-point vector into aligned host storage before dispatch.
- [x] Preserve function ID, face/pname/value order, parameter guard,
  `glMaterialxvOES` dispatch and transport layout.
- [x] Add C99 coverage for unaligned four-value `GL_AMBIENT_AND_DIFFUSE`,
  scalar `GL_SHININESS`, the shared three-value `GL_SPOT_DIRECTION` sizing entry, signed values,
  descriptor tails, truncation, null input, overflow and missing outputs.
  The three-value case exercises the shared pname-size table entry only; it
  does not assert that `GL_SPOT_DIRECTION` is valid for the material API.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract [48312054678](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312054678) and [48312063970](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312063970).
- [x] Pass exact-head PR Express host-contract [48312726287](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312726287), MergeGuard [48312726828](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312726828) and full Windows Trinity/QEMU [48312726293](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312726293).
- [x] Pass merge-push Express host-contract [48314370678](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48314370678).
- [ ] Pass merge-push full Windows Trinity/QEMU [48314370561](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48314370561) (running at this checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

  
## Bounded fixed-point point-parameter vector payload (Chunk 156)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glPointParameterxvOES` (function ID 333).
- [x] Reuse the bounded single-enum vector materializer for the packed
  `GLenum pname + GLfixed[]` payload.
- [x] Preserve the existing `gl_pname_size(pname)` count rule and copy the
  complete fixed-point vector into aligned host storage before dispatch.
- [x] Preserve function ID, pname/value order, parameter guard,
  `glPointParameterxvOES` dispatch and transport layout.
- [x] Add C99 coverage for unaligned three-value `GL_POINT_DISTANCE_ATTENUATION`,
  scalar `GL_POINT_SIZE_MIN`, signed values, descriptor tails, truncation,
  null input, overflow and missing outputs.
- [x] Update the protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract [48315676212](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315676212) and [48315689237](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315689237).
- [x] Pass exact-head PR Express host-contract [48315842862](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315842862), MergeGuard [48315842992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315842992) and full Windows Trinity/QEMU [48315842851](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315842851).
- [x] Pass merge-push Express host-contract [48318372268](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48318372268).
- [x] Pass merge-push full Windows Trinity/QEMU [48318372267](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48318372267).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

  
## Bounded fixed-point clip-plane equation payload (Chunk 157)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glClipPlanexOES` (function ID 326).
- [x] Decode the fixed `GLenum plane + four GLfixed values` record through
  the bounded guest-payload materializer and explicit four-element layout
  validation.
- [x] Copy the entire equation into aligned host storage before the existing
  `glClipPlanexOES` dispatch.
- [x] Preserve function ID, plane/equation order, parameter guard,
  dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, signed fixed-point values,
  descriptor tails, truncation, null input, overflow and missing outputs.
- [x] Update the protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract
  [48319885285](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48319885285)
  and [48319896217](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48319896217).
- [x] Pass exact-head PR Express host-contract
  [48320183790](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48320183790),
  MergeGuard
  [48320183891](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48320183891)
  and full Windows Trinity/QEMU
  [48320183643](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48320183643).
- [x] Pass merge-push Express host-contract
  [48322791265](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48322791265).
- [ ] Pass merge-push full Windows Trinity/QEMU
  [48322790747](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48322790747) (running at this checkpoint).

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.


## Bounded fixed-point matrix inputs (Chunk 158)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback
  allocation in `FUNID_glLoadMatrixxOES` (function ID 330) and
  `FUNID_glMultMatrixxOES` (function ID 332).
- [x] Add a C99 validator for an unprefixed fixed-width vector with
  overflow-safe sizing and explicit rejection of non-32-bit elements.
- [x] Materialize exactly sixteen `GLfixed` values through the bounded
  guest-payload helper and copy them into aligned host stack storage before
  the unchanged `glLoadMatrixxOES` or `glMultMatrixxOES` dispatch.
- [x] Preserve function IDs, parameter guards, matrix element order,
  dispatch and transport layout.
- [x] Add C99 coverage for unaligned matrices, all sixteen signed values,
  descriptor tails, truncation, null input, overflow, invalid width and
  missing output.
- [x] Update the protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract [48325227938](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325227938).
- [x] Pass exact-head PR Express host-contract [48325244636](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244636), MergeGuard [48325245005](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325245005) and full Windows Trinity/QEMU [48325244697](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244697).
- [x] Pass merge-push Express host-contract [48326988120](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988120) and full Windows Trinity/QEMU [48326988089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988089).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded alpha-test fixed-point scalar payload (Chunk 159)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback
  allocation in `FUNID_glAlphaFuncxOES` (function ID 247).
- [x] Reuse the bounded two-32-bit-value payload materializer and
  alignment-safe decoder for the exact 8-byte
  `GLenum func + GLfixed ref` record.
- [x] Preserve the reference's signed fixed-point bit pattern with
  `memcpy` and retain the existing function ID, parameter guard,
  field ordering, dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, field order, signed value
  preservation, descriptor tails, truncation and null input.
- [x] Update the graphics protocol map and host-contract coverage inventory.
- [x] Pass branch-push Express host-contract
  [48332513380](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332513380),
  [48332522857](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332522857)
  and [48332530926](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332530926).
- [x] Pass exact-head PR Express host-contract
  [48332687347](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332687347),
  MergeGuard [48332687454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332687454)
  and full Windows Trinity/QEMU
  [48332687836](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332687836).
- [x] Pass merge-push Express host-contract
  [48334910430](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48334910430)
  and full Windows Trinity/QEMU
  [48334910402](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48334910402).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point clear-color input (Chunk 160)

- [x] Generalize the bounded fixed-point vector materializer for a caller-
  supplied number of 32-bit `GLfixed` values.
- [x] Reuse the shared helper for the existing 16-element matrix handlers.
- [x] Replace raw guest-pointer casts and whole-descriptor fallback
  allocation in `FUNID_glClearColorxOES` (function ID 248).
- [x] Preserve RGBA order, the parameter-count guard, the existing
  `glClearColorxOES` dispatch and transport layout.
- [x] Add C99 coverage for unaligned four-component input, signed value
  preservation, descriptor tails, truncation and null input.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass branch-push Express host-contract runs
  [48338562856](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338562856),
  [48338575283](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338575283)
  and [48338582862](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338582862).
- [x] Pass exact-head PR Express host-contract
  [48338714917](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714917),
  MergeGuard [48338714924](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714924)
  and full Windows Trinity/QEMU
  [48338714690](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714690).
- [x] Pass merge-push Express host-contract
  [48340930345](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48340930345).
- [ ] Pass merge-push full Windows Trinity/QEMU
  [48340930237](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48340930237)
  (still compiling at the latest check).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point clear-depth scalar input (Chunk 161)

- [x] Replace the raw guest-pointer cast and descriptor-sized fallback
  allocation in `FUNID_glClearDepthxOES` (function ID 249).
- [x] Materialize exactly one 32-bit `GLfixed` through the shared bounded
  fixed-vector helper and copy it into aligned stack storage.
- [x] Preserve the parameter-count guard, scalar payload width,
  `glClearDepthxOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, signed bit preservation,
  descriptor tails, truncation, null input and overflowing element counts.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass exact-head PR Express host-contract
  [48342901019](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48342901019),
  MergeGuard [48342900895](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48342900895)
  and full Windows Trinity/QEMU
  [48342900981](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48342900981).
- [x] Pass merge-push Express host-contract
  [48345749875](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48345749875).
- [ ] Pass merge-push full Windows Trinity/QEMU
  [48345749606](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48345749606)
  (still configuring at the latest check).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point current-color input (Chunk 162)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glColor4xOES` (function ID 250).
- [x] Materialize exactly four 32-bit `GLfixed` values through the shared
  bounded fixed-vector helper and copy them into aligned stack storage.
- [x] Preserve the parameter-count guard, RGBA ordering, payload width,
  `glColor4xOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, signed component preservation,
  descriptor tails, truncation and null input.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass exact-head PR Express host-contract
  [48346468230](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48346468230),
  MergeGuard [48346468125](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48346468125)
  and full Windows Trinity/QEMU
  [48346468217](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48346468217).
- [x] Pass merge-push Express host-contract
  [48348729145](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48348729145).
- [x] Pass merge-push full Windows Trinity/QEMU
  [48348729251](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48348729251).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point depth-range input (Chunk 163)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glDepthRangexOES` (function ID 251).
- [x] Materialize exactly two 32-bit `GLfixed` values through the shared
  bounded fixed-vector helper and copy them into aligned stack storage.
- [x] Preserve the parameter-count guard, near/far ordering, payload width,
  `glDepthRangexOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, signed values, near/far ordering,
  descriptor tails, truncation and null input.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass exact-head PR Express host-contract
  [48350062549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48350062549),
  MergeGuard [48350062448](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48350062448)
  and full Windows Trinity/QEMU
  [48350062487](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48350062487).
- [x] Pass merge-push Express host-contract
  [48352098276](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48352098276).
- [ ] Pass merge-push full Windows Trinity/QEMU
  [48352098208](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48352098208)
  (building Trinity/QEMU at the latest check).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point fog parameter input (Chunk 164)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glFogxOES` (function ID 252).
- [x] Decode the packed 8-byte record through the bounded two-word helper,
  preserving the 32-bit `GLenum pname` followed by signed `GLfixed param`.
- [x] Copy the fixed-point bit pattern into aligned host storage without an
  unaligned access.
- [x] Preserve the parameter-count guard, field order, payload width,
  `glFogxOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, signed fixed-point preservation,
  pname/parameter ordering, descriptor tails, truncation and null input.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass exact-head PR Express host-contract
  [48353929684](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48353929684),
  MergeGuard [48353929352](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48353929352)
  and full Windows Trinity/QEMU
  [48353929382](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48353929382).
- [x] Pass merge-push Express host-contract
  [48356102077](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48356102077)
  and full Windows Trinity/QEMU
  [48356102279](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48356102279).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point frustum input (Chunk 165)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glFrustumxOES` (function ID 253).
- [x] Materialize exactly six 32-bit `GLfixed` values through the shared
  bounded fixed-vector helper into aligned stack storage.
- [x] Preserve the parameter-count guard, left/right/bottom/top/near/far
  ordering, 24-byte payload width, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, all six signed values and ordering,
  descriptor tails, truncation, null input and overflowing element counts.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass branch-push Express host-contract
  [48359671991](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359671991).
- [x] Pass exact-head PR Express host-contract
  [48359728286](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359728286),
  MergeGuard [48359728442](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359728442)
  and full Windows Trinity/QEMU
  [48359728356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359728356).
- [x] Pass merge-push Express host-contract
  [48361914179](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48361914179)
  and full Windows Trinity/QEMU
  [48361914292](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48361914292).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point light-model scalar input (Chunk 166)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glLightModelxOES` (function ID 254).
- [x] Decode the packed 8-byte `GLenum pname + GLfixed param` record through
  the bounded two-word decoder.
- [x] Preserve the signed fixed-point bit pattern with `memcpy` into
  aligned host storage.
- [x] Preserve the parameter-count guard, field order, payload width,
  `glLightModelxOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, pname/parameter ordering,
  signed-bit preservation, descriptor tails, truncation, null input and
  decoded-output clearing after truncation.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass branch-push Express host-contract
  [48362937119](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48362937119).
- [x] Pass exact-head PR Express host-contract
  [48363026334](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48363026334),
  MergeGuard [48363026379](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48363026379)
  and full Windows Trinity/QEMU
  [48363026401](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48363026401).
- [x] Pass merge-push Express host-contract
  [48365943162](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48365943162)
  and full Windows Trinity/QEMU
  [48365942954](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48365942954).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point light scalar input (Chunk 167)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glLightxOES` (function ID 255).
- [x] Decode the packed 12-byte `GLenum light + GLenum pname + GLfixed param`
  record through the bounded three-word decoder.
- [x] Preserve the signed fixed-point bit pattern with `memcpy` into
  aligned host storage after checking the destination width.
- [x] Preserve the parameter-count guard, field order, payload width,
  `glLightxOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, light/pname ordering,
  signed-bit preservation, descriptor tails, truncation, null input and
  decoded-output clearing after truncation.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass branch-push Express host-contract
  [48387783992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387783992).
- [x] Pass exact-head PR Express host-contract
  [48387813239](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387813239),
  MergeGuard [48387813303](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387813303)
  and full Windows Trinity/QEMU
  [48387813171](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387813171).
- [x] Pass merge-push Express host-contract
  [48390393674](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48390393674)
  and full Windows Trinity/QEMU
  [48390393573](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48390393573).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point line-width input (Chunk 168)

- [x] Replace the raw guest-pointer cast and descriptor-sized fallback
  allocation in `FUNID_glLineWidthxOES` (function ID 256).
- [x] Validate and materialize exactly one unprefixed 32-bit `GLfixed`
  value with the shared bounded fixed-vector helper.
- [x] Preserve the parameter-count guard, 4-byte payload width,
  `glLineWidthxOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, signed fixed-point preservation,
  descriptor tails, truncation, null input and overflowing element counts.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass branch-push Express host-contract
  [48391485153](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48391485153).
- [x] Pass exact-head PR Express host-contract
  [48391514581](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48391514581),
  MergeGuard [48391514678](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48391514678)
  and full Windows Trinity/QEMU
  [48391514530](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48391514530).
- [x] Pass merge-push Express host-contract
  [48393159178](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48393159178).
- [ ] Pass merge-push full Windows Trinity/QEMU
  [48393159369](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48393159369)
  and passed.

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point material scalar input (Chunk 169)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glMaterialxOES` (function ID 257).
- [x] Decode the packed 12-byte `GLenum face + GLenum pname + GLfixed param`
  record through the bounded three-word decoder.
- [x] Preserve the signed fixed-point bit pattern with `memcpy` into
  aligned host storage after checking the destination width.
- [x] Preserve the parameter-count guard, field order, payload width,
  `glMaterialxOES` dispatch and transport layout.
- [x] Add C99 checks for unaligned input, face/pname ordering,
  signed-bit preservation, descriptor tails, truncation, null input and
  decoded-output clearing after truncation.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass branch-push Express host-contract
  [48394278120](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394278120).
- [x] Pass exact-head PR Express host-contract
  [48394309398](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394309398),
  MergeGuard [48394309519](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394309519)
  and full Windows Trinity/QEMU
  [48394309384](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394309384).
- [x] Pass merge-push Express host-contract
  [48395984550](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48395984550).
- [ ] Pass merge-push full Windows Trinity/QEMU
  [48395984530](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48395984530)
  (still running at the latest check).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point multi-texture coordinate input (Chunk 170)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glMultiTexCoord4xOES` (function ID 258).
- [x] Validate the one-enum/four-fixed payload and copy the four values
  into aligned storage in `s/t/r/q` order.
- [x] Preserve function ID, parameter-count guard, field order, 20-byte
  width, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, coordinate order, signed values,
  descriptor tails, truncation, null input, zero count and overflow.
- [x] Exact-head PR Express contracts [48399587655](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587655),
  MergeGuard [48399587951](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587951)
  and Windows Trinity/QEMU [48399587638](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587638) passed.
- [x] Post-merge Express host-contract [48401591656](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48401591656) passed.
- [ ] Post-merge Windows Trinity/QEMU [48401591757](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48401591757) was still running at the latest check.

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point normal-vector input (Chunk 171)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glNormal3xOES` (function ID 259).
- [x] Reuse `glv3_copy_fixed_vector_payload` for the unprefixed
  three-element `GLfixed nx/ny/nz` record.
- [x] Preserve parameter-count guard, function ID, 12-byte payload width,
  component order, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, signed values, descriptor tails,
  truncation, null input, zero count, invalid element width and overflow.
- [x] Update the graphics protocol map, plan and host-contract inventory.
- [x] Pass exact-head PR Express host-contract
  [48402936725](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936725),
  MergeGuard [48402936839](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936839)
  and full Windows Trinity/QEMU [48402936600](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936600).
- [x] Pass post-merge Express host-contract
  [48405374975](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48405374975).
- [ ] Pass post-merge full Windows Trinity/QEMU
  [48405375220](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48405375220)
  (still running at the latest check).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point orthographic projection input (Chunk 172)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glOrthoxOES` (function ID 260).
- [x] Reuse `glv3_copy_fixed_vector_payload` for the unprefixed
  six-element `GLfixed left/right/bottom/top/near/far` record.
- [x] Preserve parameter-count guard, function ID, 24-byte payload width,
  field order, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, six-value ordering, signed values,
  descriptor tails, truncation, null input, zero count, invalid width and
  overflow.
- [x] Pass exact-head PR Express host-contract
  [48406487034](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48406487034),
  MergeGuard [48406487158](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48406487158)
  and full Windows Trinity/QEMU
  [48406487131](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48406487131).
- [x] Pass post-merge Express host-contract
  [48408803005](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48408803005)
  and full Windows Trinity/QEMU
  [48408803260](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48408803260).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point point-size input (Chunk 173)

- [x] Replace the raw guest-pointer cast and descriptor-sized fallback
  allocation in `FUNID_glPointSizexOES` (function ID 261).
- [x] Reuse `glv3_copy_fixed_vector_payload` for the unprefixed
  one-element signed 32-bit `GLfixed size` payload.
- [x] Preserve parameter-count guard, function ID, 4-byte payload width,
  dispatch and transport layout.
- [x] Add C99 checks for unaligned scalar input, signed-value preservation,
  descriptor tails, truncation, null input, zero count, invalid width and
  overflow.
- [x] Pass exact-head PR Express host-contract
  [48409448969](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48409448969),
  MergeGuard [48409448943](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48409448943)
  and full Windows Trinity/QEMU
  [48409449021](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48409449021).
- [x] Pass post-merge Express host-contract
  [48411474887](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48411474887)
  and full Windows Trinity/QEMU
  [48411474919](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48411474919).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point polygon-offset input (Chunk 174)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glPolygonOffsetxOES` (function ID 262).
- [x] Reuse `glv3_copy_fixed_vector_payload` for the unprefixed
  two-element signed `GLfixed factor/units` payload.
- [x] Preserve parameter-count guard, function ID, 8-byte payload width,
  factor/units order, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, signed-value preservation,
  descriptor tails, truncation, null input, zero count, invalid width
  and overflowing element counts.
- [x] Pass exact-head PR Express host-contract
  [48493802504](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48493802504),
  MergeGuard [48493802507](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48493802507)
  and full Windows Trinity/QEMU
  [48493802470](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48493802470).
- [x] Pass post-merge Express host-contract
  [48495690682](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48495690682).
- [ ] Complete post-merge full Windows Trinity/QEMU
  [48495690635](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48495690635)
  passed after merge.

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point rotation input (Chunk 175)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glRotatexOES` (function ID 263).
- [x] Reuse `glv3_copy_fixed_vector_payload` for the unprefixed
  four-element signed `GLfixed angle/x/y/z` payload.
- [x] Preserve parameter-count guard, function ID, 16-byte payload width,
  argument order, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, four-value ordering,
  signed-value preservation, descriptor tails, truncation, null input,
  zero count, invalid width and overflowing element counts.
- [x] Pass exact-head PR Express host-contract
  [48496738490](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48496738490),
  MergeGuard [48496738773](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48496738773)
  and full Windows Trinity/QEMU
  [48496738431](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48496738431).
- [x] Pass post-merge Express host-contract
  [48498737877](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48498737877).
- [x] Pass post-merge full Windows Trinity/QEMU
  [48498738007](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48498738007).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point scale input (Chunk 176)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glScalexOES` (function ID 264).
- [x] Reuse `glv3_copy_fixed_vector_payload` for the unprefixed
  three-element signed `GLfixed x/y/z` payload.
- [x] Preserve parameter-count guard, function ID, 12-byte payload width,
  x/y/z order, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, three-value ordering,
  signed-value preservation, descriptor tails, truncation, null input,
  zero count, invalid width and overflowing element counts.
- [x] Pass exact-head PR Express host-contract
  [48499551173](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48499551173),
  MergeGuard [48499551219](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48499551219)
  and full Windows Trinity/QEMU
  [48499551135](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48499551135).
- [x] Pass post-merge Express host-contract
  [48501542418](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48501542418)
  and full Windows Trinity/QEMU
  [48501542382](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48501542382).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed.


## Bounded fixed-point texture-environment scalar input (Chunk 177)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glTexEnvxOES` (function ID 265).
- [x] Reuse `glv3_get_enum_enum_glint_params` for the fixed unprefixed
  12-byte `GLenum target + GLenum pname + GLfixed param` record, copying
  the signed fixed-point bits into aligned host storage before dispatch.
- [x] Preserve parameter-count guard, function ID, 12-byte payload width,
  target/pname/param ordering, dispatch and transport layout.
- [x] Add C99 checks for an unaligned exact record, field ordering,
  signed-value preservation, descriptor tails, truncation, null input,
  output clearing and missing output pointers.
- [x] Pass exact-head PR Express host-contract
  [48505186453](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48505186453),
  MergeGuard [48505186443](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48505186443)
  and full Windows Trinity/QEMU
  [48505186400](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48505186400).
- [x] Pass post-merge Express host-contract
  [48506876141](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48506876141)
  and full Windows Trinity/QEMU
  [48506876219](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48506876219).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed. The corresponding proprietary guest producer ABI
remains unverified.

## Bounded fixed-point translation input (Chunk 178)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glTranslatexOES` (function ID 266).
- [x] Reuse `glv3_copy_fixed_vector_payload` for the unprefixed
  three-element signed `GLfixed x/y/z` payload.
- [x] Preserve parameter-count guard, function ID, 12-byte payload width,
  x/y/z order, dispatch and transport layout.
- [x] Add C99 checks for unaligned input, three-value ordering,
  signed-value preservation, descriptor tails, truncation, null input,
  zero count, invalid width and overflowing element counts.
- [x] Pass exact-head PR Express host-contract
  [48545991871](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48545991871),
  MergeGuard [48545991979](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48545991979)
  and full Windows Trinity/QEMU
  [48545991889](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48545991889).
- [x] Pass post-merge Express host-contract
  [48548352845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48548352845).
- [x] Confirm post-merge full Windows Trinity/QEMU
  [48548352802](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48548352802).

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI are changed. The corresponding proprietary guest producer ABI
remains unverified.


## Bounded fixed-point point-parameter scalar input (Chunk 179)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glPointParameterxOES` (function ID 267).
- [x] Reuse `glv3_get_enum_fixed_vector_payload` for the unprefixed
  8-byte `GLenum pname + GLfixed param` record with a one-element vector.
- [x] Preserve parameter-count guard, function ID, payload width, field
  order, dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, signed-value preservation,
  descriptor tails, truncation, null input, zero count and overflow.
- [x] Pass exact-head PR Express host-contract
  [48549381690](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48549381690),
  MergeGuard [48549381610](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48549381610)
  and full Windows Trinity/QEMU
  [48549381615](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48549381615).
- [x] Pass post-merge Express host-contract
  [48551309076](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48551309076).
- [x] Confirm post-merge full Windows Trinity/QEMU
  [48551309253](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48551309253).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order or transport layout are changed.


## Bounded fixed-point sample-coverage input (Chunk 180)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glSampleCoveragexOES` (function ID 268).
- [x] Add a bounded fixed-8-byte decoder that copies signed `GLclampx`
  at byte offset 0 and the `GLboolean` byte at offset 4, while ignoring
  the remaining padded-slot bytes.
- [x] Preserve parameter-count guard, function ID, field offsets, payload
  width, dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, signed fixed-point bits,
  boolean-byte offset, padding/tail ignoring, truncation, null input and
  missing outputs.
- [x] Pass exact-head PR Express host-contract
  [48552309743](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48552309743),
  MergeGuard [48552309755](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48552309755)
  and full Windows Trinity/QEMU
  [48552309920](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48552309920).
- [x] Pass post-merge Express host-contract
  [48554783954](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48554783954).
- [x] Confirm post-merge full Windows Trinity/QEMU
  [48554784542](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48554784542).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, field offsets or transport layout are changed.

## Bounded floating-point clear-depth input (Chunk 181)

- [x] Replace the raw guest-pointer cast and descriptor-sized fallback
  allocation in `FUNID_glClearDepthfOES` (function ID 270).
- [x] Reuse the bounded single-GLuint payload decoder to read exactly
  four bytes, then transfer the bit pattern into aligned `GLclampf`
  storage with `memcpy`.
- [x] Preserve the parameter-count guard, function ID, scalar width,
  dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, exact float-bit preservation,
  descriptor-tail ignoring, truncation, null input, output clearing and
  missing output pointer.
- [x] Pass exact-head PR Express host-contract
  [48555522579](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48555522579),
  MergeGuard [48555522760](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48555522760)
  and full Windows Trinity/QEMU
  [48555522784](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48555522784).
- [x] Pass post-merge Express host-contract
  [48557093801](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48557093801)
  and full Windows Trinity/QEMU
  [48557094203](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48557094203).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded floating-point depth-range input (Chunk 182)

- [x] Replace raw guest-pointer casts and descriptor-sized fallback
  allocation in `FUNID_glDepthRangefOES` (function ID 271).
- [x] Reuse the bounded two-uint decoder to read exactly eight bytes,
  then preserve near/far float bit patterns in aligned `GLclampf`
  storage with `memcpy`.
- [x] Preserve parameter-count guard, function ID, near/far field order,
  payload width, dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, field order, exact float bits,
  descriptor-tail ignoring, truncation, null input, output clearing and
  missing output pointers.
- [x] Pass exact-head PR Express host-contract
  [48559542011](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48559542011),
  MergeGuard [48559542163](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48559542163)
  and full Windows Trinity/QEMU
  [48559541933](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48559541933).
- [x] Pass post-merge Express host-contract
  [48562206885](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48562206885)
  and full Windows Trinity/QEMU
  [48562206966](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48562206966).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded floating-point frustum input (Chunk 183)

- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation in `FUNID_glFrustumfOES` (function ID 272).
- [x] Reuse the bounded guest-payload materializer and fixed-width vector
  validator to copy exactly six 32-bit values into aligned `GLfloat`
  storage.
- [x] Preserve parameter-count guard, function ID, 24-byte payload width,
  left/right/bottom/top/near/far order, dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, exact float-bit preservation,
  all-six field order, descriptor tails, truncation, null input, invalid
  widths, zero count and overflowing value counts.
- [x] Pass exact-head PR Express host-contract
  [48563607787](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48563607787),
  MergeGuard [48563607879](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48563607879)
  and full Windows Trinity/QEMU
  [48563607908](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48563607908).
- [x] Pass post-merge Express host-contract
  [48566180008](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48566180008)
  and full Windows Trinity/QEMU
  [48566180137](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48566180137).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded floating-point orthographic projection input (Chunk 184)

- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation in `FUNID_glOrthofOES` (function ID 273).
- [x] Reuse the shared bounded `GLfloat` vector materializer to copy
  exactly six 32-bit values into aligned storage.
- [x] Preserve parameter-count guard, function ID, 24-byte payload width,
  left/right/bottom/top/near/far order, dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, exact float-bit preservation,
  field ordering, descriptor tails, truncation, null input, invalid
  widths, zero count and overflowing value counts.
- [x] Pass exact-head PR Express host-contract
  [48566984498](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48566984498),
  MergeGuard [48566984505](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48566984505)
  and full Windows Trinity/QEMU
  [48566984585](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48566984585).
- [x] Pass post-merge Express host-contract
  [48568783865](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48568783865)
  and full Windows Trinity/QEMU
  [48568783953](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48568783953).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded renderbuffer multisample input (Chunk 185)

- [x] Replace raw guest-pointer field reads and descriptor-sized fallback
  allocation in `FUNID_glRenderbufferStorageMultisampleEXT` (function ID 274).
- [x] Add a dedicated 20-byte C99 decoder for target, signed samples,
  internalformat, signed width and signed height in the existing order.
- [x] Materialize exactly the required 20 bytes through the bounded
  guest-payload capacity and scatter-read path, then decode into aligned
  typed host variables.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, dispatch and transport layout.
- [x] Add C99 coverage for unaligned input, signed field preservation,
  descriptor tails, truncation, null input, output clearing and all
  missing output pointers.
- [x] Pass exact-head PR MergeGuard
  [48575280458](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48575280458),
  Express host-contract
  [48575280627](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48575280627)
  and full Windows Trinity/QEMU
  [48575280421](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48575280421).
- [x] Merge through [PR #139](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/139)
  at `1e878deb9edacf5880f95e7e4415b741c40903cf`.
- [x] Pass post-merge Express host-contract
  [48578079972](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48578079972)
  and full Windows Trinity/QEMU
  [48578080073](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48578080073).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glUseProgramStages input (Chunk 186)

- [x] Replace the raw guest-pointer reads and descriptor-sized fallback
  allocation in `FUNID_glUseProgramStages` (function ID 275).
- [x] Decode exactly three 32-bit fields in existing order:
  `GLuint pipeline`, `GLbitfield stages`, `GLuint program`.
- [x] Reuse the bounded guest-payload materializer and existing C99
  three-word decoder with explicit host type-width checks.
- [x] Preserve parameter-count guard, function ID, payload width, field
  order, guest-to-host pipeline/program ID translation, stages bitfield
  and GL dispatch.
- [x] Add C99 coverage for unaligned input, full stage-bitfield
  preservation, descriptor tails, truncation, null input, output
  clearing and each missing output pointer.
- [x] Pass exact-head PR MergeGuard
  [48583421979](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48583421979),
  Express host-contract
  [48583421813](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48583421813)
  and full Windows Trinity/QEMU
  [48583421712](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48583421712).
- [x] Merge through [PR #140](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/140)
  at `b43a6c704165d95e8e0994acfd7f7a01fad37cf9`.
- [x] Pass post-merge Express host-contract
  [48585522074](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48585522074)
  and full Windows Trinity/QEMU
  [48585521779](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48585521779).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glActiveShaderProgram input (Chunk 187)

- [x] Replace raw guest-pointer reads and descriptor-sized fallback
  allocation in `FUNID_glActiveShaderProgram` (function ID 276).
- [x] Decode exactly two 32-bit fields in existing order:
  `GLuint pipeline`, then `GLuint program`.
- [x] Reuse the bounded guest-payload materializer and existing C99
  two-word decoder through a typed wrapper with explicit width checks.
- [x] Preserve parameter-count guard, function ID, payload width, field
  order, guest-to-host pipeline/program ID translation and GL dispatch.
- [x] Add C99 coverage for unaligned input, full field values, descriptor
  tails, truncation, null input, output clearing and missing outputs.
- [x] Pass exact-head PR Express host-contract
  [48640096771](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48640096771),
  MergeGuard [48640096813](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48640096813)
  and full Windows Trinity/QEMU CI
  [48640096808](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48640096808).
- [x] Merge through [PR #141](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/141)
  at `8e5a327108175e3b0c13fd78ac677acc6c401b7d`.
- [x] Pass post-merge Express host-contract
  [48642649072](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48642649072).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48642649205](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48642649205);
  this run was still compiling when Chunk 188 started.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform1i input (Chunk 188)

- [x] Identify the host's existing function ID 277 and its unprefixed
  12-byte record: `GLuint program`, signed `GLint location`, signed
  `GLint value`.
- [x] Replace unaligned typed-pointer reads and descriptor-sized fallback
  allocation with bounded guest-payload materialization.
- [x] Decode the three fields using a dedicated C99 `memcpy` decoder and
  a typed translator wrapper with explicit host-width checks.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program ID translation, GL dispatch and transport.
- [x] Add regression cases for unaligned input, signed value preservation,
  descriptor tails, truncation, null input, output clearing and each
  missing output pointer.
- [x] Pass exact-head PR Express host-contract
  [48644421450](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48644421450),
  MergeGuard [48644421231](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48644421231)
  and full Windows Trinity/QEMU CI
  [48644421347](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48644421347).
- [x] Merge through [PR #142](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/142)
  at `63123afb9da804a6427fb353172fa2f4c3f48b89`.
- [x] Pass post-merge Express host-contract
  [48646862733](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48646862733)
  and full Windows Trinity/QEMU
  [48646862747](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48646862747).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform2i input (Chunk 189)

- [x] Identify function ID 278 and the unprefixed 16-byte record:
  `GLuint program`, signed `GLint location`, and two signed `GLint`
  values.
- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation with bounded guest-payload materialization.
- [x] Decode all four fields using a dedicated C99 `memcpy` decoder and
  a typed translator wrapper with explicit host-width checks.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add regression tests for unaligned input, signed values, descriptor
  tails, truncation, null input, output clearing and every missing output.
- [x] Pass exact-head PR Express host-contract
  [48652659494](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48652659494),
  MergeGuard [48652659374](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48652659374)
  and full Windows Trinity/QEMU CI
  [48652659333](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48652659333).
- [x] Merge through [PR #143](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/143)
  at `cf4c4f89155e8c30c4cd1a88b41708226537afd2`.
- [x] Pass post-merge Express host-contract
  [48654380789](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48654380789).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48654380960](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48654380960);
  this run was still compiling when Chunk 190 started.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform3i input (Chunk 190)

- [x] Identify function ID 279 and the unprefixed 20-byte record:
  `GLuint program`, signed `GLint location` and three signed `GLint`
  values.
- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation with bounded guest-payload materialization.
- [x] Decode all five fields using a dedicated C99 `memcpy` decoder and
  a typed translator wrapper with explicit host-width checks.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add regression tests for unaligned input, signed values, descriptor
  tails, truncation, null input, output clearing and every missing output.
- [x] Pass exact-head Express host-contract
  [48655194576](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48655194576),
  MergeGuard
  [48655194582](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48655194582)
  and full Windows Trinity/QEMU
  [48655194569](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48655194569).
- [x] Merge through [PR #144](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/144)
  at `112a481a1c69e67540c0f575a4ddcfbd78528206`.
- [x] Pass post-merge Express host-contract
  [48656756370](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48656756370)
  and full Windows Trinity/QEMU
  [48656756517](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48656756517).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform4i input (Chunk 191)

- [x] Identify function ID 280 and the unprefixed 24-byte record:
  `GLuint program`, signed `GLint location` and four signed `GLint`
  values.
- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation with bounded guest-payload materialization.
- [x] Decode all six fields using a dedicated C99 `memcpy` decoder and
  a typed translator wrapper with explicit host-width checks.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add regression tests for unaligned input, signed values, descriptor
  tails, truncation, null input, output clearing and every missing output.
- [x] Pass exact-head Express host-contract
  [48739538402](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48739538402),
  MergeGuard
  [48739538347](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48739538347)
  and full Windows Trinity/QEMU
  [48739538394](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48739538394).
- [x] Merge through [PR #145](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/145)
  at `618a0c5fff467bb14a70fc77fcc08fe21c43d38e`.
- [x] Pass post-merge Express host-contract
  [48741018763](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48741018763)
  and full Windows Trinity/QEMU
  [48741018862](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48741018862).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform1ui input (Chunk 192)

- [x] Identify function ID 281 and the unprefixed 12-byte record:
  `GLuint program`, signed `GLint location` and unsigned `GLuint value`.
- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation with bounded guest-payload materialization.
- [x] Decode all three fields using a dedicated C99 `memcpy` decoder,
  preserving the unsigned value's complete 32-bit representation.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add regression tests for unaligned input, signed location, unsigned
  high-bit value, descriptor tails, truncation, null input, output
  clearing and each missing output pointer.
- [x] Pass exact-head Express host-contract
  [48743437998](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48743437998),
  MergeGuard
  [48743437942](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48743437942)
  and full Windows Trinity/QEMU
  [48743438023](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48743438023).
- [x] Merge through [PR #146](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/146)
  at `fdca444a296d7fdb418aae8db2a5107f265fc963`.
- [x] Pass post-merge Express host-contract
  [48745003941](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48745003941).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48745004029](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48745004029);
  it was in progress when Chunk 193 began.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform2ui input (Chunk 193)

- [x] Identify function ID 282 and the unprefixed 16-byte record:
  `GLuint program`, signed `GLint location` and two unsigned `GLuint`
  values.
- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation with bounded guest-payload materialization.
- [x] Decode all four fields using a dedicated C99 `memcpy` decoder,
  preserving both unsigned values' complete 32-bit representations.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add C99 regression coverage for unaligned input, signed location,
  unsigned high-bit values, descriptor tails, truncation, null input,
  output clearing and every missing output pointer.
- [x] Pass exact-head Express host-contract
  [48746486620](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48746486620),
  MergeGuard
  [48746486661](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48746486661)
  and full Windows Trinity/QEMU
  [48746486961](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48746486961).
- [x] Merge through [PR #147](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/147)
  at `0d0f15b777c04a16dc67e7d3cda6a9293975dc33`.
- [x] Pass post-merge Express host-contract
  [48748481850](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48748481850).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48748481814](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48748481814);
  it was still in progress at the latest check.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform3ui input (Chunk 194)

- [x] Identify function ID 283 and the unprefixed 20-byte record:
  `GLuint program`, signed `GLint location` and three unsigned
  `GLuint` values.
- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation with bounded guest-payload materialization.
- [x] Decode all five fields using a dedicated C99 `memcpy` decoder,
  preserving the full 32-bit representation of all three unsigned values.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add regression tests for unaligned input, signed location, unsigned
  high-bit values, descriptor tails, truncation, null input, output
  clearing and every missing output pointer.
- [x] Pass exact-head Express host-contract
  [48749524822](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48749524822),
  MergeGuard
  [48749524946](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48749524946)
  and full Windows Trinity/QEMU
  [48749524835](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48749524835).
- [x] Merge through [PR #148](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/148)
  at `c5e39ea9c16d7bc696c87554aa03b7e240d47ea0`.
- [x] Pass post-merge Express host-contract
  [48751133233](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48751133233).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48751133279](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48751133279);
  it was still running when Chunk 195 began.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform4ui input (Chunk 195)

- [x] Identify function ID 284 and the unprefixed 24-byte record:
  `GLuint program`, signed `GLint location` and four unsigned
  `GLuint` values.
- [x] Replace unaligned raw guest-pointer reads and descriptor-sized
  fallback allocation with bounded guest-payload materialization.
- [x] Decode all six fields using a dedicated C99 `memcpy` decoder,
  preserving the full 32-bit representation of all four unsigned values.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add regression tests for unaligned input, signed location, unsigned
  value bit patterns, descriptor tails, truncation, null input, output
  clearing and every missing output pointer.
- [x] Pass branch-push Express host-contract
  [48752057298](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48752057298).
- [x] Pass exact-head PR Express host-contract
  [48752093265](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48752093265),
  MergeGuard
  [48752093281](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48752093281)
  and full Windows Trinity/QEMU
  [48752093378](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48752093378).
- [x] Merge through
  [PR #149](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/149)
  at `4d10b6fb44d872e31b3a17d657b7cb681447c2f4`.
- [x] Pass post-merge Express host-contract
  [48753453890](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48753453890).
- [x] Pass post-merge full Windows Trinity/QEMU CI
  [48753453984](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48753453984).

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.

## Bounded glProgramUniform1f input (Chunk 196)

- [x] Identify function ID 285 and the unprefixed 12-byte record:
  `GLuint program`, signed `GLint location` and one `GLfloat` value.
- [x] Replace raw unaligned guest-pointer reads and descriptor-sized
  fallback allocation with bounded 12-byte guest-payload materialization.
- [x] Decode program, signed location and raw 32-bit float bits using a
  dedicated C99 `memcpy` decoder.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add tests for unaligned input, exact record sizing, descriptor tails,
  signed location, raw float bit preservation, truncation, null input,
  output clearing and every missing output pointer.
- [x] Pass exact-head Express host-contract
  [48754713358](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48754713358),
  MergeGuard
  [48754713396](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48754713396)
  and full Windows Trinity/QEMU
  [48754713657](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48754713657).
- [x] Merge through
  [PR #150](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/150)
  at `46a3d74c476c603b8cd60d517b73dd4b49679983`.
- [x] Pass post-merge Express host-contract
  [48756846169](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48756846169).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48756846425](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48756846425);
  it was still running when Chunk 197 began.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform2f input (Chunk 197)

- [x] Identify function ID 286 and the unprefixed 16-byte record:
  `GLuint program`, signed `GLint location` and two `GLfloat` values.
- [x] Replace raw unaligned guest-pointer reads and descriptor-sized
  fallback allocation with bounded 16-byte guest-payload materialization.
- [x] Decode program, signed location and both raw 32-bit float patterns
  using a dedicated C99 `memcpy` decoder.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add tests for unaligned input, descriptor tails, signed location,
  exact bit preservation for both float values, truncation, null input,
  output clearing and every missing output pointer.
- [x] Pass exact-head Express host-contract
  [48757560954](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48757560954),
  MergeGuard
  [48757560943](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48757560943)
  and full Windows Trinity/QEMU
  [48757560810](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48757560810).
- [x] Merge through
  [PR #151](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/151)
  at `41e9df2e3c7e79a18a00ec67c08a06f5c86d8ac3`.
- [x] Pass post-merge Express host-contract
  [48759247848](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48759247848).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48759247844](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48759247844);
  it was still running when Chunk 198 began.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform3f input (Chunk 198)

- [x] Identify function ID 287 and the unprefixed 20-byte record:
  `GLuint program`, signed `GLint location` and three `GLfloat` values.
- [x] Replace raw unaligned guest-pointer reads and descriptor-sized
  fallback allocation with bounded 20-byte guest-payload materialization.
- [x] Decode program, signed location and all three raw 32-bit float
  patterns using a dedicated C99 `memcpy` decoder.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add tests for unaligned input, descriptor tails, signed location,
  exact bit preservation for all three float values, truncation, null input,
  output clearing and every missing output pointer.
- [x] Pass exact-head PR Express host-contract [48760343700], MergeGuard
  [48760343627] and full Windows Trinity/QEMU [48760343676].
- [x] Merge through PR [#152](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/152)
  at `5a65d597184deabb5d2310960007c1e95c9d06da`.
- [x] Pass post-merge Express host-contract [48761606892] and full Windows
  Trinity/QEMU [48761606939].

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniform4f input (Chunk 199)

- [x] Identify function ID 288 and the unprefixed 24-byte record:
  `GLuint program`, signed `GLint location` and four `GLfloat` values.
- [x] Replace raw unaligned guest-pointer reads and descriptor-sized
  fallback allocation with bounded 24-byte guest-payload materialization.
- [x] Decode program, signed location and all four raw 32-bit float patterns
  using a dedicated C99 `memcpy` decoder.
- [x] Preserve parameter-count guard, function ID, field order, payload
  width, guest-to-host program-ID translation, GL dispatch and transport.
- [x] Add tests for unaligned input, descriptor tails, signed location,
  exact bit preservation for negative zero, a NaN payload, positive infinity
  and negative infinity, truncation, null input, output clearing and every
  missing output pointer.
- [ ] Pass exact-head PR Express host-contract, MergeGuard and full
  Windows Trinity/QEMU CI.
- [ ] Merge the chunk into `main`.
- [ ] Pass post-merge Express host-contract and full Windows Trinity/QEMU CI.

The proprietary Android guest producer ABI remains unverified. No guest
function IDs, argument order, payload width or transport layout are changed.


## Bounded glProgramUniformMatrix3x2fv input (Chunk 208)

- [x] Verify the merged Chunk 207 baseline and inspect the exact legacy
  `FUNID_glProgramUniformMatrix3x2fv` handler (function ID 353).
- [x] Confirm the host-observed 16-byte header and six-float counted payload.
- [x] Replace unaligned guest-pointer header/value casts and unchecked
  count multiplication with the bounded matrix materializer.
- [x] Preserve the parameter-count guard, function ID, field order,
  transpose slot, guest program translation, GL dispatch and transport.
- [x] Add C99 contract coverage for unaligned input, exact six-float sizing,
  signed location, transpose, raw float bits, descriptor tails,
  truncation, negative/zero counts and output clearing.
- [x] Review the complete branch diff: seven intended files changed, with no unrelated paths.
- [x] Pass exact-head Express host-contract
  [48801942642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48801942642),
  MergeGuard
  [48801942814](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48801942814)
  and full Windows Trinity/QEMU CI
  [48801942979](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48801942979).
- [x] Merge through
  [PR #162](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/162)
  at `3cd635b5c25a68d2e6f4ff9ff29c6bb601bb060a`.
- [x] Pass post-merge Express host-contract
  [48804352253](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48804352253)
  and Windows Trinity/QEMU
  [48804352284](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48804352284).

The proprietary Android guest producer ABI remains unverified. These
host-side changes do not claim Android runtime compatibility or physical
GPU/display validation.

## Bounded glProgramUniformMatrix2x4fv input (Chunk 209)

- [x] Verify the merged Chunk 208 baseline at
  `3cd635b5c25a68d2e6f4ff9ff29c6bb601bb060a`.
- [x] Inspect the legacy `FUNID_glProgramUniformMatrix2x4fv` handler
  (function ID 354) and confirm its host-observed 16-byte header plus
  eight `GLfloat` values per matrix.
- [x] Reuse the bounded matrix runtime materializer with component width
  eight; preserve function ID, parameter-count guard, header, transpose,
  program translation, dispatch and transport.
- [x] Add C99 coverage for unaligned input, exact eight-float sizing,
  signed location, transpose, float bit preservation, descriptor tails,
  truncation, negative/zero counts and output clearing.
- [x] Pass exact-head Express host-contract
  [48805264883](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48805264883),
  MergeGuard
  [48805264801](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48805264801)
  and full Windows Trinity/QEMU CI
  [48805264830](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48805264830).
- [x] Merge through
  [PR #163](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/163)
  at `74dc18cede63aa5e606072b695cff80548892d7d`.
- [x] Pass post-merge Express host-contract
  [48807959318](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48807959318).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48807959346](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48807959346);
  it was still running when Chunk 210 started.

The proprietary Android guest producer ABI remains unverified. These
host-side changes do not claim Android runtime compatibility or physical
GPU/display validation.


## Bounded glProgramUniformMatrix4x2fv input (Chunk 210)

- [x] Verify the merged Chunk 209 baseline at
  `74dc18cede63aa5e606072b695cff80548892d7d`.
- [x] Confirm `FUNID_glProgramUniformMatrix4x2fv` is function ID 355
  and the inspected host record has a 16-byte header plus eight
  `GLfloat` values per matrix.
- [x] Reuse the bounded matrix runtime materializer with component width
  eight; preserve function ID, parameter-count guard, header, transpose,
  program translation, dispatch and transport.
- [x] Add C99 coverage for unaligned input, exact eight-float sizing,
  signed location, transpose, float bit preservation, descriptor tails,
  truncation, negative/zero counts and output clearing.
- [x] Pass branch-push Express host-contract
  [48815955009](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48815955009)
  and [48815967910](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48815967910).
- [x] Pass exact-head Express host-contract
  [48816085048](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085048),
  MergeGuard [48816085047](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085047)
  and full Windows Trinity/QEMU CI
  [48816085124](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085124).
- [x] Merge through [PR #165](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/165)
  at `59e5bf290ed57d38b626526f285c5c7f65478cc1`.
- [x] Pass post-merge Express host-contract
  [48818720018](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818720018).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48818719992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818719992); still running at Chunk 212 start.

The proprietary Android guest producer ABI remains unverified. These
host-side changes do not claim Android runtime compatibility or physical
GPU/display validation.


## Bounded glProgramUniformMatrix3x4fv input (Chunk 211)

- [x] Verify the merged Chunk 210 baseline at
  `9ee8f5888e916e3b8dbd1babd841e3c58a29bb79`.
- [x] Confirm `FUNID_glProgramUniformMatrix3x4fv` is function ID 356
  and the inspected legacy record has a 16-byte header plus twelve
  `GLfloat` values per matrix.
- [x] Reuse the bounded matrix runtime materializer with component width
  twelve; preserve function ID, parameter-count guard, header, transpose,
  program translation, dispatch and transport.
- [x] Add C99 coverage for unaligned input, exact twelve-float sizing,
  signed location, transpose, float bit preservation, descriptor tails,
  truncation, negative/zero counts and output clearing.
- [x] Pass branch-push Express host-contract
  [48815955009](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48815955009)
  and [48815967910](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48815967910).
- [x] Pass exact-head Express host-contract
  [48816085048](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085048),
  MergeGuard [48816085047](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085047)
  and full Windows Trinity/QEMU CI
  [48816085124](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085124).
- [x] Merge through [PR #165](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/165)
  at `59e5bf290ed57d38b626526f285c5c7f65478cc1`.
- [x] Pass post-merge Express host-contract
  [48818720018](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818720018)
  and full Windows Trinity/QEMU CI
  [48818719992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818719992).

The proprietary Android guest producer ABI remains unverified. These
host-side changes do not claim Android runtime compatibility or physical
GPU/display validation.


## Bounded glProgramUniformMatrix4x3fv input (Chunk 212)

- [x] Verify the merged Chunk 211 baseline at
  `59e5bf290ed57d38b626526f285c5c7f65478cc1`.
- [x] Confirm `FUNID_glProgramUniformMatrix4x3fv` is function ID 357
  and the inspected legacy record has a 16-byte header plus twelve
  `GLfloat` values per matrix.
- [x] Reuse the bounded matrix runtime materializer with component width
  twelve; preserve function ID, parameter-count guard, header, transpose,
  program translation, dispatch and transport.
- [x] Add C99 coverage for unaligned input, exact twelve-float sizing,
  signed location, transpose, float bit preservation, descriptor tails,
  truncation, negative/zero counts and output clearing.
- [x] Pass branch-push Express host-contract
  [48819332211](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819332211)
  and [48819345368](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819345368).
- [x] Pass exact-head Express host-contract
  [48819456725](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456725),
  MergeGuard [48819456916](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456916)
  and full Windows Trinity/QEMU CI
  [48819456758](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456758).
- [x] Merge through [PR #166](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/166)
  at `379cfe571dbebf2c763e54963a27f7be289197c9`.
- [x] Pass post-merge Express host-contract
  [48821966522](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48821966522).
- [ ] Pass post-merge full Windows Trinity/QEMU CI
  [48821966291](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48821966291)
  passed after the initial Chunk 213 checkpoint.

The proprietary Android guest producer ABI remains unverified. These
host-side changes do not claim Android runtime compatibility or physical
GPU/display validation.


## Bounded glDrawTexiOES input (Chunk 213)

- [x] Verify the merged Chunk 212 baseline at
  `379cfe571dbebf2c763e54963a27f7be289197c9`.
- [x] Confirm `FUNID_glDrawTexiOES` is function ID 364 and the
  inspected host handler consumes five signed 32-bit values followed by
  four 32-bit float values (36 bytes total).
- [x] Add an alignment-safe C99 payload-layout decoder that uses
  `memcpy`, rejects null/truncated input, clears outputs on failure,
  and ignores descriptor tail capacity.
- [x] Replace raw field pointer casts in the runtime handler with bounded
  guest-payload materialization, field decoding and aligned GL values.
- [x] Add a dedicated C99 regression executable and register it with CTest.
- [x] Register `express_gpu_gl_draw_tex_payload.o` in
  `hw/express-gpu/Makefile.objs` after the first Windows link exposed a
  missing production object registration.
- [x] Pass first exact-head Express host-contract CI
  [48823268918](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48823268918).
- [x] Diagnose first Windows Trinity/QEMU link failure
  [48823268798](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48823268798):
  new DrawTex decoder object was not registered in the production object list.
- [x] Pass post-fix branch-push Express host-contract
  [48826108081](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826108081).
- [x] Pass exact-head Express host-contract
  [48826210871](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210871),
  MergeGuard [48826210644](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210644)
  and full Windows Trinity/QEMU
  [48826210642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210642).
- [x] Merge through [PR #167](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/167)
  at `0ecb2f1a687da1385ee5280fd91c03e2d5e510fc`.
- [x] Pass post-merge Express host-contract
  [48828711014](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711014).
- [ ] Complete post-merge full Windows Trinity/QEMU CI
  [48828711068](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711068);
  it was still in progress at this checkpoint.

The proprietary Android guest producer ABI remains unverified. These
host-side changes do not claim Android runtime compatibility or physical
GPU/display validation.


## Bounded glFlushMappedBufferRange input (Chunk 214)

- [x] Verify the Chunk 213 merge baseline at
  `0ecb2f1a687da1385ee5280fd91c03e2d5e510fc`.
- [x] Confirm function ID 370 and inspect the legacy 20-byte host header:
  32-bit target, signed 64-bit offset and signed 64-bit length.
- [x] Add a C99 payload-layout helper using `memcpy`, with null/truncation
  rejection, output clearing and ignored trailing descriptor bytes.
- [x] Replace raw typed pointer reads with bounded guest-payload
  materialization; require 64-bit host `GLintptr` and `GLsizeiptr`.
- [x] Preserve parameter guard, original second data parameter and existing
  `d_glFlushMappedBufferRange_special` dispatch.
- [x] Add standalone C99 coverage and CTest registration.
- [x] Register the decoder object in `hw/express-gpu/Makefile.objs`.
- [ ] Pass branch-push and exact-head Express host-contract CI.
- [ ] Pass latest-head MergeGuard and full Windows Trinity/QEMU CI.
- [ ] Merge the chunk and pass post-merge validation.

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.

## Bounded glUnmapBuffer input (Chunk 215)

- [x] Verify Chunk 214 main baseline at
  `ae592673d2708879625397ed547f5d9943a046ae`.
- [x] Confirm `FUNID_glUnmapBuffer_special` is function ID 117 and the
  inspected host handler consumes a fixed four-byte 32-bit target.
- [x] Add an alignment-safe C99 decoder using `memcpy`, output clearing,
  null/truncation rejection and ignored descriptor-tail capacity.
- [x] Replace legacy raw pointer reads and full-descriptor fallback
  materialization with bounded four-byte guest-payload decoding.
- [x] Preserve function ID, parameter-count guard and
  `d_glUnmapBuffer_special` dispatch.
- [x] Register the production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, target preservation,
  trailing capacity, truncation, null input and missing output.
- [x] Pass branch-push and exact-head Express host-contract CI [48833125755](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48833125755).
- [x] Pass exact-head MergeGuard [48833125879](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48833125879) and full Windows Trinity/QEMU CI [48833125931](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48833125931).
- [x] Merge through [PR #169](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/169) at `1b60346943a774f1ff713794171d160d12ce11c4` and pass post-merge Express host-contract [48835651242](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48835651242).\n- [ ] Complete post-merge full Windows Trinity/QEMU CI [48835651519](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48835651519).

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.

## Bounded glMapBufferRange write input (Chunk 216)

- [x] Verify Chunk 215 main baseline at
  `1b60346943a774f1ff713794171d160d12ce11c4`.
- [x] Confirm `FUNID_glMapBufferRange_write` is function ID 116 and the
  inspected host header is 24 bytes: target, signed offset, signed length
  and access bitfield.
- [x] Add an alignment-safe C99 decoder using `memcpy` for every field,
  preserving signed 64-bit values and access flags.
- [x] Reject null/truncated payloads and missing outputs, clear supplied
  outputs on failure, and ignore trailing descriptor capacity.
- [x] Replace legacy raw pointer reads and descriptor-sized fallback with
  bounded 24-byte guest-payload materialization.
- [x] Preserve function ID, parameter-count guard and
  `d_glMapBufferRange_write` dispatch.
- [x] Register the production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, signed boundaries,
  access-bit preservation, trailing capacity, truncation, null input and
  missing outputs.
- [x] Pass exact-head Express host-contract CI [48836608938](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48836608938).
- [x] Pass exact-head MergeGuard [48836609119](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48836609119) and full Windows Trinity/QEMU CI [48836609024](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48836609024).
- [x] Merge through [PR #170](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/170) at `0f6f5ade31738be5901152ddd7f45f779a35925e`.\n- [x] Pass post-merge Express host-contract [48839241073](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48839241073) and full Windows Trinity/QEMU [48839241326](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48839241326).

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.

## Bounded glBufferData input (Chunk 217)

- [x] Verify Chunk 216 main baseline at
  `0f6f5ade31738be5901152ddd7f45f779a35925e`.
- [x] Confirm `FUNID_glBufferData_custom` is function ID 371 and the
  inspected host header is 16 bytes: 32-bit target, signed 64-bit size
  and 32-bit usage.
- [x] Add an alignment-safe C99 decoder using `memcpy` for all fields,
  preserving the signed size representation.
- [x] Reject null/truncated payloads and missing outputs, clear supplied
  outputs on failure, and ignore trailing descriptor capacity.
- [x] Replace legacy raw pointer reads and descriptor-sized fallback with
  bounded 16-byte guest-payload materialization.
- [x] Preserve function ID, parameter-count guard, separate data parameter
  and `d_glBufferData_custom` dispatch.
- [x] Register production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, field ordering,
  signed boundaries, trailing capacity, truncation, null input and missing
  outputs.
- [x] Pass exact-head Express host-contract CI [48841848959](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48841848959).
- [x] Pass exact-head MergeGuard [48841849061](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48841849061) and full Windows Trinity/QEMU build [48841849083](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48841849083).
- [x] Merge through [PR #171](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/171) at `cf0694390550567a317b6dc97c2077ae701566c2`.
- [x] Pass post-merge Express host-contract [48844277441](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48844277441); post-merge Windows Trinity/QEMU [48844277523](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48844277523) also passed.

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.


## Bounded glBufferSubData input (Chunk 218)

- [x] Verify Chunk 217 main baseline at
  `cf0694390550567a317b6dc97c2077ae701566c2`.
- [x] Confirm `FUNID_glBufferSubData_custom` is function ID 372 and the
  inspected host header is 20 bytes: 32-bit target, signed 64-bit offset
  and signed 64-bit size. The separate upload data remains parameter 2.
- [x] Add an alignment-safe C99 decoder using `memcpy` for all fields.
- [x] Reject null/truncated payloads and missing outputs, clear supplied
  outputs on failure, and ignore trailing descriptor capacity.
- [x] Replace legacy raw pointer reads and descriptor-sized fallback with
  bounded 20-byte guest-payload materialization.
- [x] Preserve function ID, parameter-count guard, separate data parameter
  and `d_glBufferSubData_custom` dispatch.
- [x] Register production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, signed boundaries,
  trailing capacity, truncation, null input and missing outputs.
- [x] Pass exact-head Express host-contract CI [48846440034](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48846440034).
- [x] Pass exact-head MergeGuard [48846440126](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48846440126) and full Windows Trinity/QEMU CI [48846440110](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48846440110).
- [x] Merge through [PR #172](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/172) at `0a72cccc96037ac636e28e4fa59a547e6a5b7d02`.
- [x] Pass post-merge Express host-contract [48849068530](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48849068530); post-merge Windows Trinity/QEMU [48849068601](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48849068601) remains in progress at the Chunk 219 checkpoint.

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.


## Bounded glCompressedTexImage2D input (Chunk 219)

- [x] Verify Chunk 218 main baseline at
  `0a72cccc96037ac636e28e4fa59a547e6a5b7d02`.
- [x] Confirm `FUNID_glCompressedTexImage2D_without_bound` is function ID
  373 and the inspected host header is 28 bytes: target, level,
  internalformat, width, height, border and imageSize. Image bytes remain
  the second parameter.
- [x] Add an alignment-safe C99 decoder using `memcpy` for all seven fields.
- [x] Reject null/truncated payloads and missing outputs, clear supplied
  outputs on failure and ignore trailing descriptor capacity.
- [x] Replace legacy raw pointer reads and descriptor-sized fallback with
  bounded 28-byte guest-payload materialization.
- [x] Preserve function ID, parameter-count guard, separate image-data
  parameter and `d_glCompressedTexImage2D_without_bound` dispatch.
- [x] Register production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, signed boundaries,
  enum high bits, trailing capacity, truncation, null input and missing
  outputs.
- [x] Pass exact-head Express host-contract CI [48849823876](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48849823876).
- [x] Pass exact-head MergeGuard [48849823976](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48849823976) and full Windows Trinity/QEMU CI [48849824114](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48849824114).
- [x] Merge through [PR #173](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/173) at `6a6ba94856305372c762b502b686f1bfe313a646`.
- [x] Pass post-merge Express host-contract [48851559140](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48851559140); post-merge Windows Trinity/QEMU [48851558931](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48851558931) also passed.

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.


## Bounded glCompressedTexSubImage2D input (Chunk 220)

- [x] Verify Chunk 219 main baseline at
  `6a6ba94856305372c762b502b686f1bfe313a646`.
- [x] Confirm `FUNID_glCompressedTexSubImage2D_without_bound` is function
  ID 374 and the inspected host header is 32 bytes: target, level, xoffset,
  yoffset, width, height, format and imageSize. Image bytes remain parameter 2.
- [x] Add an alignment-safe C99 decoder using `memcpy` for all eight fields.
- [x] Reject null/truncated payloads and missing outputs, clear supplied
  outputs on failure and ignore trailing descriptor capacity.
- [x] Replace legacy raw pointer reads and descriptor-sized fallback with
  bounded 32-byte guest-payload materialization.
- [x] Preserve function ID, parameter-count guard, separate image-data
  parameter and `d_glCompressedTexSubImage2D_without_bound` dispatch.
- [x] Register production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, signed boundaries,
  enum high bits, trailing capacity, truncation, null input and missing
  outputs.
- [x] Pass exact-head Express host-contract CI
  [48853676274](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48853676274).
- [x] Pass exact-head MergeGuard
  [48853676470](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48853676470)
  and full Windows Trinity/QEMU CI
  [48853676299](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48853676299).
- [x] Merge through [PR #174](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/174)
  at `d86754ec3359149fc9c4c0a0b4ad7d4ffe56d783`.
- [x] Pass post-merge Express host-contract
  [48856041920](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48856041920)
  and Windows Trinity/QEMU
  [48856041829](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48856041829).

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.


## Bounded glCompressedTexImage3D input (Chunk 221)

- [x] Verify Chunk 220 main baseline at
  `d86754ec3359149fc9c4c0a0b4ad7d4ffe56d783`.
- [x] Confirm `FUNID_glCompressedTexImage3D_without_bound` is function
  ID 375 and the inspected host header is 32 bytes: target, level,
  internalformat, width, height, depth, border and imageSize. Image bytes
  remain parameter 2.
- [x] Add an alignment-safe C99 decoder using `memcpy` for all eight fields.
- [x] Reject null/truncated payloads and missing outputs, clear supplied
  outputs on failure and ignore trailing descriptor capacity.
- [x] Replace legacy raw pointer reads and descriptor-sized fallback with
  bounded 32-byte guest-payload materialization.
- [x] Preserve function ID, parameter-count guard, separate image-data
  parameter and `d_glCompressedTexImage3D_without_bound` dispatch.
- [x] Register production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, signed boundaries,
  enum high bits, trailing capacity, truncation, null input and missing
  outputs.
- [x] Pass exact-head Express host-contract
  [48859490559](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490559).
- [x] Pass exact-head MergeGuard
  [48859490443](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490443)
  and Windows Trinity/QEMU
  [48859490338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490338).
- [x] Merge through [PR #175](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/175)
  at `0746d50dd47cc80a4b3fcf875b83a819a74afea5`.
- [x] Pass post-merge Express host-contract
  [48861408870](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408870).
- [ ] Complete post-merge Windows Trinity/QEMU
  [48861408769](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408769).

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.


## Bounded glCompressedTexSubImage3D input (Chunk 222)

- [x] Verify Chunk 221 main baseline at
  `0746d50dd47cc80a4b3fcf875b83a819a74afea5`.
- [x] Confirm `FUNID_glCompressedTexSubImage3D_without_bound` is
  function ID 376 and the inspected host header is 40 bytes: target, level,
  xoffset, yoffset, zoffset, width, height, depth, format and imageSize.
  Compressed image bytes remain parameter 2.
- [x] Add an alignment-safe C99 decoder using `memcpy` for all ten fields.
- [x] Reject null/truncated payloads and missing outputs, clear supplied
  outputs on failure and ignore trailing descriptor capacity.
- [x] Replace legacy raw pointer reads and descriptor-sized fallback with
  bounded 40-byte guest-payload materialization.
- [x] Preserve function ID, parameter-count guard, separate image-data
  parameter and `d_glCompressedTexSubImage3D_without_bound` dispatch.
- [x] Register production decoder object and standalone CTest target.
- [x] Add regression coverage for unaligned/exact input, signed boundaries,
  enum high bits, trailing capacity, truncation, null input and missing
  outputs.
- [ ] Pass branch-push and exact-head Express host-contract CI.
- [ ] Pass exact-head MergeGuard and full Windows Trinity/QEMU CI.
- [ ] Merge the chunk and pass post-merge Express/Windows validation.

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.


## Bounded glTexImage2D fixed input header (Chunk 223)

- [x] Confirm function ID 377 and the host-observed 36-byte nine-field
  header: target, level, internalformat, width, height, border, format,
  type and buf_len.
- [x] Add an alignment-safe C99 decoder with exact minimum sizing, ignored
  descriptor tails, signed-field preservation and enum bit-pattern
  preservation.
- [x] Replace legacy unaligned typed-pointer reads and descriptor-sized
  fallback allocation with exact 36-byte bounded payload materialization.
- [x] Keep pixel bytes in the existing separate second parameter and
  preserve the existing host OpenGL dispatch.
- [x] Add a standalone C99 regression executable and CTest registration.
- [ ] Pass exact-head Express host-contract, MergeGuard and full Windows
  Trinity/QEMU CI, then verify post-merge workflows.

This host-side work does not establish the proprietary Android guest ABI,
Android runtime compatibility or physical GPU rendering.


## Bounded glTexImage3D fixed input header (Chunk 224)

- [x] Confirm function ID 378 and the host-observed 40-byte ten-field
  header: target, level, internalformat, width, height, depth, border,
  format, type and buf_len.
- [x] Add an alignment-safe C99 decoder with exact minimum sizing, ignored
  descriptor tails, signed-field preservation and enum bit-pattern
  preservation.
- [x] Replace legacy unaligned typed-pointer reads and descriptor-sized
  fallback allocation with exact 40-byte bounded payload materialization.
- [x] Keep pixel bytes in the existing separate second parameter and
  preserve the existing host OpenGL dispatch.
- [x] Add a standalone C99 regression executable and CTest registration.
- [ ] Pass exact-head Express host-contract, MergeGuard and full Windows
  Trinity/QEMU CI, then verify post-merge workflows.

This host-side work does not establish the proprietary Android guest ABI,
Android runtime compatibility or physical GPU rendering.


## Bounded glTexSubImage2D fixed input header (Chunk 225)

- [x] Confirm function ID 379 and the host-observed 36-byte nine-field
  header: target, level, xoffset, yoffset, width, height, format, type and
  buf_len.
- [x] Add an alignment-safe C99 decoder with exact minimum sizing, ignored
  descriptor tails, signed-field preservation and enum bit-pattern
  preservation.
- [x] Replace legacy unaligned typed-pointer reads and descriptor-sized
  fallback allocation with exact 36-byte bounded payload materialization.
- [x] Keep pixel bytes in the existing separate second parameter and
  preserve the existing host OpenGL dispatch.
- [x] Add a standalone C99 regression executable and CTest registration.
- [ ] Rebase onto main after Chunk 224 merges; pass exact-head host-contract,
  MergeGuard and full Windows Trinity/QEMU validation.

This host-side work does not establish the proprietary Android guest ABI,
Android runtime compatibility or physical GPU rendering.


## Bounded glTexSubImage3D fixed input header (Chunk 226)

- [x] Confirm function ID 380, two-parameter minimum guard and the
  host-observed 44-byte eleven-field header: target, level, xoffset, yoffset,
  zoffset, width, height, depth, format, type and buf_len.
- [x] Add an alignment-safe C99 decoder using `memcpy`, exact minimum sizing,
  descriptor-tail ignoring, signed-field preservation and enum-bit
  preservation.
- [x] Replace legacy unaligned typed-pointer reads and descriptor-sized
  fallback allocation with exact 44-byte bounded payload materialization.
- [x] Keep pixel bytes in the existing separate second parameter and
  preserve the existing host OpenGL dispatch.
- [x] Add a standalone C99 regression executable and CTest registration.
- [ ] Rebase onto main after Chunk 225 merges; pass exact-head host-contract,
  MergeGuard and full Windows Trinity/QEMU validation.

This host-side work does not establish the proprietary Android guest ABI,
Android runtime compatibility or physical GPU rendering.


## Bounded glPrintf fixed input header (Chunk 227)

- [x] Confirm function ID 381, two-parameter minimum guard and the
  host-observed four-byte signed `GLint buf_len` header.
- [x] Keep the output string in the existing second parameter.
- [x] Add an alignment-safe C99 decoder, bounded runtime materialization,
  production object registration and standalone CTest coverage.
- [ ] Integrate Chunk 226 into main, then rebase/retarget Chunk 227 and pass
  exact-head Express host-contract, MergeGuard and Windows Trinity/QEMU CI.

This host-side work does not establish the proprietary Android guest ABI,
Android runtime compatibility or target-app behavior.


## Bounded glPrintf length header (Chunk 227)

- [x] Confirm function ID 381, two-parameter minimum guard and the
  host-observed four-byte signed `GLint buf_len` header.
- [x] Add an alignment-safe C99 decoder with exact minimum sizing,
  descriptor-tail ignoring, signed-boundary preservation and output clearing.
- [x] Preserve the independent second `Guest_Mem` string parameter.
- [x] Reject nonpositive lengths and lengths larger than the second
  parameter's `all_len` before calling the legacy allocator/read path.
- [x] Register the production decoder and standalone C99 CTest executable.
- [ ] Merge Chunk 226 integration PR #181 into main, then retarget/rebase
  Chunk 227 and pass exact-head host-contract, MergeGuard and Windows
  Trinity/QEMU validation.

This host-side work does not establish the proprietary Android guest ABI,
Android runtime compatibility or target-app behavior.


## Bounded glBindEGLImage fixed header (Chunk 228)

- [x] Confirm function ID 382 and one-parameter minimum guard.
- [x] Confirm the inspected 28-byte record field widths/order:
  32-bit target, 64-bit image, 32-bit texture, 32-bit share_texture,
  and 64-bit EGLContext token.
- [x] Add alignment-safe C99 decoding with exact minimum sizing,
  descriptor-tail ignoring, unsigned 32/64-bit bit-pattern preservation
  and output clearing on malformed inputs.
- [x] Add a typed wrapper that verifies GL enum/GLuint and EGLContext/pointer
  widths before exact 28-byte materialization.
- [x] Preserve the function ID, single input parameter and existing
  `d_glBindEGLImage` dispatch.
- [x] Add standalone C99 contract tests, CTest and production object
  registration.
- [ ] Merge Chunk 227 PR #182 into main, then rebase Chunk 228 and pass
  exact-head Express host-contract, MergeGuard and Windows Trinity/QEMU CI.

This host-side work does not establish proprietary guest ABI compatibility
or end-to-end Android rendering.


## Bounded glGraphicBufferData input (Chunk 229)

The host-observed `FUNID_glGraphicBufferData` (function ID 383) uses a 36-byte fixed header followed by a separate pixel-data parameter. Chunk 229 adds alignment-safe decoding and validates signed dimensions, stride, row pitch and buffer length before the existing dispatch.

The source-memory bound accounts for padded rows: the last read ends at `(height - 1) * guest_row_byte_len + row_byte_len`, which can exceed `row_byte_len * height`. Both this source extent and mapped GL buffer extent are checked with overflow-safe arithmetic against the header length and second Guest_Mem allocation. This is host-side contract evidence, not proof of the proprietary Android guest ABI.


## Bounded glReadGraphicBuffer input and output (Chunk 230)

The host-observed `FUNID_glReadGraphicBuffer` (function ID 384, with its existing operation flag) shares the 36-byte header with Chunk 229's `glGraphicBufferData`. The header decoder and overflow-safe row-size calculation are reused rather than duplicated.

The second parameter is a guest output allocation: `guest_read()` copies bytes from the host GL buffer back into guest memory. Chunk 230 validates the mapped byte count and final padded guest destination extent against the declared buffer length and the second descriptor's capacity before dispatch. The function ID, operation flag, two-parameter guard and existing readback call remain unchanged.

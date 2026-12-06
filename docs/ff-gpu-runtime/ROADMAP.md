# Development Roadmap

**Continuation record:** The [development handoff](DEVELOPMENT_HANDOFF.md) contains the complete project context, commit/CI history, current implementation boundaries and a ready-to-paste prompt for continuing in a new chat.

This roadmap is a sequence of engineering gates, not a list of completed features. Items move to Done only after implementation and evidence are recorded. GPU support is vendor-neutral; an RTX 4050 is one possible test device, not a project requirement.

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
- [ ] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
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
- [ ] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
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



## Bounded active attribute and uniform name getters (Chunk 82)

- [x] Decode the fixed `GLuint program + GLuint index + GLsizei bufSize` input headers through the checked guest-payload helper and aligned `memcpy`.
- [x] Remove the direct guest-pointer/fallback reads from `glGetActiveAttrib` and `glGetActiveUniform`.
- [x] Validate the fixed `GLsizei length + GLint size + GLenum type` metadata and requested name-byte capacity before host GL dispatch.
- [x] Allocate zero-initialized host result storage using only the exact required byte count and copy back only that range, excluding unused descriptor tail bytes.
- [x] Add portable C99 regression cases for exact, truncated, zero-length, negative-capacity and oversized descriptor cases.
- [ ] Pass branch-push and PR host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against the matching versioned guest producer ABI.

# Development Roadmap

**Continuation record:** The [development handoff](DEVELOPMENT_HANDOFF.md) contains the complete project context, commit/CI history, current implementation boundaries and a ready-to-paste prompt for continuing in a new chat.

This roadmap is a sequence of engineering gates, not a list of completed features. Items move to Done only after implementation and evidence are recorded. GPU support is vendor-neutral; an RTX 4050 is one possible test device, not a project requirement.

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
- [ ] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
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
- [ ] Pass merge-push full Windows Trinity/QEMU CI, including binary smoke tests and runtime preflight.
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



## Bounded active attribute and uniform name getters (Chunk 82)

- [x] Decode the fixed `GLuint program + GLuint index + GLsizei bufSize` input headers through the checked guest-payload helper and aligned `memcpy`.
- [x] Remove the direct guest-pointer/fallback reads from `glGetActiveAttrib` and `glGetActiveUniform`.
- [x] Validate the fixed `GLsizei length + GLint size + GLenum type` metadata and requested name-byte capacity before host GL dispatch.
- [x] Allocate zero-initialized host result storage using only the exact required byte count and copy back only that range, excluding unused descriptor tail bytes.
- [x] Add portable C99 regression cases for exact, truncated, zero-length, negative-capacity and oversized descriptor cases.
- [ ] Pass branch-push and PR host-contract CI and full Windows Trinity/QEMU PR CI, including binary smoke tests and runtime preflight.
- [ ] Verify input/output descriptor conventions against the matching versioned guest producer ABI.



Merged through [PR #35](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/35) at `90f05522be6b34771945386e84999e3130c0ffe2`. Branch-push host contracts [47642451299](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47642451299), PR host contracts [47642477090](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47642477090), PR Windows Trinity/QEMU [47642477281](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47642477281), merge-push Windows [47643691489](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47643691489) and merge-push host contracts [47643691584](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47643691584) all passed.
No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

# Project Status

**Development continuity:** See [DEVELOPMENT_HANDOFF.md](DEVELOPMENT_HANDOFF.md) for implementation history, validated CI runs and continuation instructions.

**Status date:** 2026-12-17

**Latest integrated main:** documentation-only PR #206, merge commit `2bfb5fe1`. The latest code-integrating merge before the documentation PRs was Chunk 249 through PR #204 at `16b1fea7`. PR #205 added the physical Android testing report; PR #206 added upstream Trinity guest/launch-contract findings. The PR #203 CI links recorded below validate the earlier Chunk 248 baseline, not the local renderer patches.

**Current development:** Chunk 249 (`FUNID_eglGetDisplay`, function ID 10030) was merged through PR #204 at `16b1fea7`. PRs #205 and #206 are documentation-only updates. The local working tree contains uncommitted EGL/WGL threading and resource-lifetime changes; the V2 build and manual Android renderer run are recorded below. The build passed, but visual rendering remains incomplete and the local changes have not been merged or pushed.

Host-side checks do not establish the proprietary Android guest producer ABI, Android runtime behavior, physical GPU rendering, display routing or target-application compatibility.

Chunk 144 hardened `glTexParameterf`, `glTexParameteri`, `glTexParameterfv` and `glTexParameteriv`. PR #98 merged as `1e2b11ca97c49ed9b61c064aeb8e7153f6364af9`. Exact-head PR Express host-contract [48237261790](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48237261790), full Windows Trinity/QEMU [48237262291](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48237262291) and MergeGuard [48237261700](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48237261700) passed. Merge-push Express host-contract [48238582267](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48238582267) and full Windows Trinity/QEMU [48238582067](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48238582067) passed.

Chunk 142 PR #96 merged at [`e1353b0`](https://github.com/armanpreet-singh/FF-GPU-runtime/commit/e1353b0fa1fa910ef5f461f7fbc93adfd324b9be). Branch-push Express host-contract [48126129299](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126129299), exact-head Express host-contract [48126190885](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126190885), MergeGuard [48126190545](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126190545), full Windows Trinity/QEMU [48126190864](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48126190864) and merge-push Express host-contract [48128247369](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48128247369) passed. Merge-push Windows Trinity/QEMU [48128246986](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48128246986) was still running at the latest check.

Chunk 133 PR #87 merged at [5ad599b](https://github.com/armanpreet-singh/FF-GPU-runtime/commit/5ad599b0269ae19fa2d34922902be94a9be7a97d). All four branch-push host-contract runs [48073438493](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073438493), [48073459040](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073459040), [48073470095](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073470095) and [48073479781](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073479781) passed. PR-head Express host-contract [48073817567](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073817567), MergeGuard [48073817522](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073817522) and full Windows Trinity/QEMU [48073817647](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073817647) passed. Post-merge Express host-contract [48075736328](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48075736328) and Windows Trinity/QEMU [48075736321](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48075736321) are still being verified. The proprietary guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

Chunk 132 PR #86 merged at [54a49db](https://github.com/armanpreet-singh/FF-GPU-runtime/commit/54a49db2141370ea7d9dd37401915f288f2a8d1e). PR-head Express host-contract [48071094406](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48071094406), full Windows Trinity/QEMU [48071094555](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48071094555) and MergeGuard [48071094867](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48071094867) passed. Post-merge Express host-contract [48073016132](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073016132) passed; full Windows Trinity/QEMU [48073016181](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48073016181) was still running at the latest check. The proprietary guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

Chunk 131 PR #85 passed PR-head Express host-contract [48068933657], MergeGuard [48068933714] and full Windows Trinity/QEMU [48068933805], then merged as [57a407f](https://github.com/armanpreet-singh/FF-GPU-runtime/commit/57a407f0eb08a5b33de67504af5d7fcc985ae6b5). The merge-push Express host-contract workflow [48070551317](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48070551317) passed; merge-push Windows Trinity/QEMU [48070551328](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48070551328) was still running at the latest check. The proprietary guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.


**Overall state:** source foundation imported; DXGI/Vulkan inventory, strict LUID correlation, readiness evaluation, standalone Vulkan device/presentation diagnostics, provenance-checked runners and evidence-pack validation are implemented. Chunk 36 captures active Windows display topology; Chunk 37 adds HWND/PID-to-monitor-path correlation; Chunk 38 hardens WGL make-current/unbind status and verifies the main-context identity query; Chunk 39 captures the main WGL HDC-associated adapter LUID and VidPN source through D3DKMT when available; Chunk 40 makes the diagnostic reliably capturable and correlates it into host inventory; its Windows QEMU build, host-inventory tests and Express host-contract checks passed (runs [47292210386](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47292210386), [47292210228](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47292210228) and [47292210516](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47292210516)). Chunk 41 preserves the distinct main-GL-identity-query failure state when the HDC mapping step is never attempted. Chunk 42 adds an exact active-path cross-check between the HDC-associated source and the QEMU window monitor. Chunks 41 and 42 passed host-inventory and full Windows Trinity/QEMU CI. Chunk 43 adds UTC capture timestamps and optional shared session labels to the DXGI, Vulkan, WGL and display-topology probes; host/native checks and the full Windows Trinity/QEMU build passed. Chunk 44 adds matching runtime capture metadata to QEMU startup logs and includes that log in aggregate session consistency; host, contract and full Windows QEMU CI all passed. Chunk 45 adds a one-command host-capture orchestrator with shared session IDs, validation and per-session reports; its 57 inventory tests and full Windows Trinity/QEMU build passed. Chunk 46 adds a sidecar capture manifest with executable/report/aggregate SHA-256 values, capture times and elapsed durations; it is fully validated by host-inventory run [47317389665](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389665) and Windows Trinity/QEMU run [47317389845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389845). Chunk 47 adds an offline verifier for the manifest, capture-directory hashes and cross-linked provenance; both host-inventory and full Windows Trinity/QEMU CI passed in [47320428220](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47320428220) and [47320428244](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47320428244). Chunk 48 hardens the host-side Direct Express descriptor/scatter contract and was merged through [PR #1](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/1) at `64ef3ebe2a0bfac515d41dda8e62c13d9d7a4e6c`; the PR host-contract and full Windows Trinity/QEMU checks passed in [47326594218](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47326594218) and [47326594147](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47326594147). Chunk 49 was merged through PR #2 at `265d79030de779de15f741f3adf0d20e17457c81`; its updated four-target host-contract and full Windows build/smoke/runtime-preflight workflows passed in [47332258093](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47332258093) and [47332258154](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47332258154). Chunk 50 was merged through PR #3 at `fbc798fcaa7b72c7d4de65a128a237f09f60ff8c`; its five-target host-contract and full Windows build/smoke/runtime-preflight workflows passed in [47336591488](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47336591488) and [47336591426](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47336591426). Chunk 51 extracts WGL bootstrap policy into a pure C99 evaluator with tri-state extension evidence and a required/optional capability test matrix; it was merged through [PR #4](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/4) at `e3f3a037fd655f5b8ef1cb08235e47c7cee4566f`, with passing PR host-contract and full Windows Trinity/QEMU workflows ([47339465315](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47339465315), [47339465182](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47339465182)). Chunk 52 adds the STOPPED/STARTING/READY/FAILED renderer startup handshake and passed its six-target host-contract workflow [47344100521](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47344100521) and retried full Windows Trinity/QEMU build [47344100539](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47344100539); it merged through [PR #5](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/5) at `1f4e6dcd7b621f5409d05a435f91d92da7c883a6`. The merge-triggered host-contract run [47348238320](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47348238320) passed; the merge-triggered full Windows build [47348238514](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47348238514) passed. Chunk 53 was merged through [PR #6](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/6) at `664cd55c934c239343538b5c54a75023f32466ba`; host-contract run [47353139894](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47353139894) passed and full Windows run [47353139644](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47353139644) passed the complete Trinity/QEMU build, binary smoke tests, runtime preflight and diagnostic artifact upload. It makes WGL display/config initialization fail explicitly, cleans partial resources and propagates failure into the renderer startup state. Chunk 54 was merged through [PR #7](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/7) at `6955a233f6c337e7877b15361e512bd60ee26d25`; host-contract run [47355111075](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47355111075) and full Windows PR run [47355111502](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47355111502) passed. Merge-triggered host run [47360109598](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47360109598) passed; full Windows merge run [47360107312](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47360107312) is still compiling. Chunk 54 fixes per-config native pixel-format ownership after display cleanup was introduced. Chunk 55 bounds the five EGLint attribute-list call sites and was merged through [PR #8](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/8) at ce6417b8c3d585143bdec36e9c062f3355adae16. Its PR host-contract and full Windows workflows ([47361515967](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47361515967), [47361515707](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47361515707)) and merge-triggered host-contract and full Windows workflows ([47366014257](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47366014257), [47366014287](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47366014287)) all passed. Chunk 56 validates counted GL C-string arrays and the packed shader-source length/string payload before dispatch; its PR host-contract and full Windows workflows [47369112326](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47369112326) and [47369112297](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47369112297), plus merge-triggered workflows [47370901211](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47370901211) and [47370901367](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47370901367), passed. Chunk 57 bounds the glGetUniformIndices and glGetActiveUniformsiv count-driven descriptor paths. Its PR host-contract and full Windows workflows [47377993764](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47377993764) and [47377993529](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47377993529) passed. Merge-triggered host-contract run [47381438190](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47381438190) passed configure/build/test. Merge-triggered Windows run [47381438207](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47381438207) passed UCRT64 setup and QEMU configure and was compiling Trinity/QEMU at last check. Chunk 58 bounds seven GL query name/log result paths and adds the eleventh C99 contract target; its CI is pending. Physical GPU/window validation, actual QEMU render-adapter LUID identity and Android guest validation remain outstanding.

A first versioned C-compatible host renderer context-lifecycle boundary is implemented with the existing OpenGL/WGL backend as its only provider. It does not provide explicit adapter selection, surface/resource abstraction or Vulkan/Direct3D integration. The target GPU scope remains vendor-neutral: compatible NVIDIA, AMD and Intel laptop GPUs, including integrated, discrete and hybrid configurations. No vendor or specific model is currently certified.

## Verified baseline facts

- The repository contains a snapshot of the Trinity Emulator source tree.
- The root VERSION file reports 5.0.50.
- The inherited source includes hw/direct-express and hw/express-gpu.
- The inspected Windows renderer code uses GLFW/OpenGL and has WGL-specific EGL support.
- The current QEMU source path does not yet contain a verified, general-purpose adapter-selection service for NVIDIA, AMD and Intel.

## FF-GPU-specific implementation

| Component | State | Scope / limitation |
| --- | --- | --- |
| DXGI adapter probe | Implemented; Windows CI passed | Enumerates Windows adapters and emits text/JSON; not wired into renderer selection; physical laptop testing pending |
| Windows display topology probe | Implemented; Windows MSVC build and JSON smoke passed | Uses QueryDisplayConfig active paths and DisplayConfigGetDeviceInfo to report source/target adapter LUIDs, source names, monitor names and connector/mode metadata; physical laptop tests required ([run 47268339642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268339642)) |
| HWND/PID-to-monitor-path capture | Implemented; native Windows build/API-JSON self-test passed; 5 new window-context cases passed | Targets an exact HWND or largest visible PID window, resolves its monitor via MonitorFromWindow/GetMonitorInfoW, and joins its GDI source name to active paths; QEMU render GPU remains unresolved ([native 47284325208](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325208), [Python 47284325254](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325254)) |

| Probe capture provenance | Chunk 43/44 implementation and CI complete | DXGI/Vulkan/WGL/display-topology probes and the QEMU startup log carry UTC capture timestamps and optional operator session IDs. The assembler includes all supplied reports in shared-session and timestamp-span validation; legacy or missing metadata remains explicitly incomplete. Chunk 44 host/contract/Windows-QEMU CI passed. |
| QEMU runtime capture provenance | Implemented; Chunk 44 CI passed | Samples a UTC timestamp immediately before the main WGL identity query; reads an optional operator session label from `FF_GPU_CAPTURE_SESSION_ID`. The host assembler validates it and includes the runtime log in capture-session consistency. Windows QEMU build, binary smoke, runtime preflight and artifact upload passed in [run 47311596932](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47311596932). It does not establish GPU render identity. |
| One-command host capture runner | Implemented; Chunk 45 CI passed | Runs DXGI/Vulkan/WGL and optional display-topology executables with one shared session ID; validates exit status, JSON schema, timestamp and returned ID; persists per-session reports and assembles an aggregate. Windows CI passed 57 host-inventory tests in [run 47314075559](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47314075559); the full Windows Trinity/QEMU regression passed in [run 47314075565](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47314075565). It does not start QEMU or infer the render GPU. |
| One-command host capture manifest | Implemented; Chunk 46 CI passed | Writes `capture-manifest.json` with shared session ID, UTC capture boundaries, monotonic durations, executable hashes, probe report hashes, aggregate hash and optional QEMU log provenance. Hashes identify bytes only and do not attest publisher or binary trust. |
| Host capture manifest verifier | Implemented in Chunk 47; CI pending | Offline checks of probe/aggregate hashes, report session/timestamp metadata, aggregate input-hash linkage, and optional external executable/QEMU-log hashes; no probe execution, publisher authentication or render-adapter claim. |
| Vulkan inventory and logical-device probe | Implemented; Windows CI build/CLI validation | Enumerates physical devices; optional --select-luid creates a minimal logical device and verifies a graphics queue; physical GPU execution pending |
| Win32 Vulkan presentation probe | Implemented; Windows CI build/CLI validation passed | LUID-selects a device, creates a surface/swapchain, prefers transfer clear and falls back to a color-attachment render pass when supported; physical visual/display verification pending ([run 47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356)) |
| Vulkan presentation validation runner | Implemented; dedicated Windows CI passed (18 new tests; 32 combined runner tests), physical display test pending | Reuses explicit-LUID readiness/provenance; verifies surface, swapchain, clear submission and present results plus vendor/device identity; display routing and visible output stay unverified |
| Vulkan evidence-pack validator | Implemented; Windows Python CI passed (16 new tests; 48 combined Vulkan validation tests) | Joins inventory, readiness, device-creation and presentation reports by exact SHA-256 provenance, canonical LUID and PCI IDs; validates runner checks and preserves QEMU/visual/display non-claims ([run 47265703454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703454)) |
| Vulkan probe validation runner | Implemented; dedicated Windows CI passed (14 mock-driven tests), physical adapter creation pending | Binds inventory and readiness hashes, invokes the existing Vulkan probe with one explicit LUID, verifies returned device identity and logical-device/graphics-queue result; does not connect to QEMU |
| Selection-readiness evaluator | Implemented; dedicated Windows CI passed (16 tests) | Read-only exact-LUID candidate evaluation for the standalone Vulkan probe; no automatic choice or runtime selection; WGL remains explicitly unimplemented |
| DXGI/Vulkan matcher | Implemented; Windows CI passed (9 tests) | Python standard-library tool matches exact normalized LUIDs and verifies vendor/device IDs; no name/index fallback |
| Display topology/DXGI correlation | Implemented; Windows Python CI passed (22 host-inventory tests including window-to-monitor joins) | Joins active desktop and supplied window-context source/target paths to DXGI by exact LUID; duplicates remain ambiguous and QEMU render identity is not inferred ([run 47284325254](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325254)) |
| Standalone Vulkan device selection | Implemented; physical validation pending | Unique Windows LUID match, minimal vkCreateDevice and graphics-queue retrieval; does not connect to QEMU |
| Versioned renderer context-lifecycle and host-identity seam | Implemented in source; mock-backend CI passed; WGL result checks compile in full Windows QEMU CI | ABI v2 logs bounded strings only after verifying the emulator main GLFW/WGL context; shared-pbuffer bind and unbind now propagate actual WGL success/failure. No DXGI LUID selection or resource/presentation abstraction; physical WGL validation pending ([contract run 47092704524](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092704524)) |
| WGL context bind/unbind verification | Implemented; host-contract and full Windows QEMU CI passed in Chunk 38 | `egl_makeCurrent` fails closed unless requested WGL context/DC are current; explicit unbind verifies both handles cleared; startup GL identity query requires the emulator main GLFW/WGL context. Physical driver tests remain outstanding |
| Main WGL HDC adapter association | Implemented in source; CI validation pending for Chunk 39 | Queries D3DKMTOpenAdapterFromHdc on the verified main WGL HDC, records the associated adapter LUID and VidPN source, and closes the temporary handle; API failure is non-fatal. It does not establish the GL render adapter or choose a GPU |
| Emulator HDC evidence ingestion | Implemented in host-inventory assembler; Chunk 40 CI pending | Optional `--emulator-log` parses exactly one main-WGL-HDC record, hashes the source log, joins the LUID to DXGI and joins (LUID, VidPnSourceId) to active display-source paths; render LUID remains null |
| Direct Express descriptor/scatter validation | Merged; PR host-contract and full Windows QEMU checks passed | Enforces host header/parameter descriptor directions, validates scatter segment pointers and overflow-safe aggregate lengths, bounds copies by declared segment count/range, reads the complete 56-byte header into a local structure and caps call parameter counts at the existing 60-element limit. Does not establish the proprietary guest producer ABI. |
| GL counted-query result marshalling | Chunks 62–67 merged; Chunk 68 implemented, PR pending | Uses checked typed/count-derived sizing, fixed-prefix and scatter-capacity validation, zero-initialized storage and exact-length copy-back across compressed-format, 64-bit, indexed, internal-format, multisample and sync queries. Guest producer ABI and physical GPU validation remain outstanding. |
| Host OpenGL capability and DSA fallback gates | Implemented in Chunk 49; PR validation pending | Parses the numeric GL version; enables core-named DSA only for GL 4.5+ or exact ARB DSA; enables EXT texture-image calls only for exact EXT DSA plus all required GLAD pointers; otherwise preserves bind-to-edit calls. Does not select or identify a GPU. |
| Runtime renderer adapter selection | Not implemented | Requires actual selected-device creation, identity reporting and presentation integration |
| Guest-visible GL identity | Synthesized by inherited renderer | ARM / Mali-G77 guest strings are fixed compatibility values; use host GL/OS telemetry to identify physical hardware |
| Render/presentation adapter diagnostics | Not implemented | Must distinguish actual render device from display routing |

## Workstream status

| Workstream | State | Evidence / next action |
| --- | --- | --- |
| Import source baseline | Complete | Source snapshot and submodule references are present |
| Reproducible Windows QEMU build | Full Windows build, CLI smoke, host preflight and artifact upload passed | Run [47137358393](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47137358393) passed every job step, including QEMU build, QEMU/qemu-img smoke checks, PowerShell host preflight and diagnostic artifact upload (artifact [15743435651](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47137358393/artifacts/15743435651)). This proves CI-host executable preflight only; physical laptop execution and Android guest boot/ADB remain separate gates |
| WHPX runtime initialization | Diagnostic implemented; physical validation pending | Chunk 29 adds a QMP-based minimal q35 startup/quit probe for WHPX or TCG. CI validates syntax/contract only; run WHPX probe on a physical Windows host to establish hypervisor initialization |
| Android guest boot and ADB | Harness implemented; real guest test pending | Chunk 28 CI parser/schema validation passed in [run 47142082351](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47142082351). Real boot/ADB still requires a legally sourced x86_64 disk and completed manifest on physical Windows hardware |
| DXGI adapter inventory | Implemented | Windows GitHub Actions build and JSON smoke test passed |
| Vulkan inventory and logical-device probe | Implemented; CI passed | Windows GitHub Actions configure/build and CLI/invalid-LUID smoke tests passed; physical device creation remains untested |
| DXGI/Vulkan adapter matching | Implemented; CI passed | Nine synthetic tests passed; compare physical-device reports from real laptops |
| Selection readiness / runtime policy | Read-only candidate evaluator implemented; runtime policy not implemented | Explicit LUID only; no ranking, silent fallback, WGL selection or presentation identity |
| LUID-bound Win32 presentation validation | Opt-in runner implemented; dedicated Windows CI passed | Uses the same inventory hash/readiness gate, invokes the native Win32 present probe by exact LUID and verifies queue/surface/swapchain/submit/present/clear metadata; physical display certification remains pending |
| LUID-bound Vulkan device-creation validation | Opt-in runner implemented; actual host run pending | Revalidates readiness/inventory provenance and records actual standalone probe result with exact LUID/vendor/device checks |
| Cross-report Vulkan evidence pack | Implemented; Python CI passed (16 new tests; 48 combined) | Produces a conservative joined result from the exact inventory, readiness, device and presentation capture hashes; does not imply same-session execution, visible output, display routing or QEMU integration ([run 47265703454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703454)) |
| Standalone Vulkan logical-device creation | Implemented; physical validation pending | Select exact LUID, create logical device and retrieve graphics queue on the selected physical GPU |
| Win32 Vulkan surface/swapchain test | Implemented; CI passed, physical validation pending | Select exact LUID, verify graphics/present queues, choose capability-supported transfer or color-attachment clear, acquire/submit/present one swapchain image; see [run 47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356) |
| Host-side Express graphics protocol | Documented from imported source | Custom VirtIO descriptor call envelope, EGL/GL decoders, worker contexts, host FBO/graphic-buffer path and GLFW/WGL presenter mapped in [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md); matching guest-side producer/driver ABI not present in this repository |
| QEMU Vulkan/explicit renderer integration | Not implemented | Locate/pin guest-side producer ABI, then define a C-compatible renderer boundary and resource/sync contract |
| Surface/swapchain and render proof | Implemented as standalone diagnostic; physical validation pending | Win32 surface, present-queue detection, swapchain and one-frame clear/present code; must be run on a physical display |
| Explicit adapter/device selection | Not implemented | Requires selected-backend device creation and renderer integration |
| OpenGL/WGL vendor-neutral selection | Not established | Determine constraints of inherited GLFW/WGL path |
| Hybrid render/presentation path | Not implemented | Identify render and display adapters separately |
| Performance telemetry | Not implemented as FF-GPU feature | Define FPS, frame-time, CPU/GPU and VRAM collection |
| Free Fire MAX compatibility | Not verified | Test official install only; record guest API/ABI |
| Keymapping/input editor | Not implemented | Design policy-compliant input path and editor |
| Versioned keymapping profiles | Not implemented | Define JSON schema, validation and migration |
| Independent updater/release packaging | Not implemented | Design after runtime baseline and licensing review |

## Matching policy

- Only valid normalized Windows adapter LUIDs are used as cross-API identity.
- Vendor ID and device ID must also agree.
- Duplicate LUIDs are reported as ambiguous.
- Missing or invalid Vulkan LUIDs remain unmatched.
- Names and enumeration indices are never used as fallback identity.

## Immediate acceptance gates

### Gate 1 — Reproducible baseline

- Clean clone with required submodules initialised.
- Successful Windows x64 QEMU build using a maintained toolchain.
- Android guest reaches stable boot.
- ADB connection works and guest properties are recorded.

### Gate 2 — Multi-vendor adapter discovery and correlation

- DXGI and Vulkan probes build and run on Windows.
- Synthetic tests cover exact matches, missing LUIDs, duplicate LUIDs and vendor/device mismatches.
- Run both probes on physical Intel, AMD and NVIDIA laptops.
- Match by valid LUID and report unavailable/ambiguous identity without guessing.

### Gate 3 — Actual render-device selection

- User can request Auto or a listed compatible adapter.
- Runtime logs confirm actual render device after context/device creation.
- Validate at least one Intel, one AMD and one NVIDIA configuration before claiming multi-vendor support.
- Identify presentation adapter separately where possible.
- Test fallback if a requested adapter cannot initialize.

### Gate 4 — Hybrid display path and guest compatibility

- Compare internal and external displays with fixed workload and power settings.
- Capture frame-time percentiles, CPU/GPU activity, memory, temperature and power where available.
- Record display wiring and MUX limitations.
- Record Android release, SDK/API, ABI and fingerprint.
- Test target applications only through official distribution; do not modify APKs or weaken game-integrity controls.

## Known risks

- The inherited QEMU 5.0.50 baseline and CI dependency names are old.
- OpenGL/WGL does not currently provide a proven generic explicit adapter-selection path in this codebase.
- Vulkan enumeration depends on a loader and a compatible vendor GPU driver/ICD.
- Vulkan LUID properties are optional and depend on physical-device/API support exposed by the driver.
- Vulkan enumeration and LUID matching do not prove successful device creation, rendering or presentation.
- Hybrid routing and cross-adapter copies are laptop/driver dependent.
- Low GPU utilization alone does not prove a GPU-selection failure.
- Android guest version and ABI translation can determine target-app compatibility.
- Third-party input tooling may be restricted by the game publisher.

## Release policy

Do not publish a stable version or multi-vendor compatibility claim until the acceptance gates, physical GPU matrix, licensing review and documented test matrix are complete. There is no validated FF-GPU Runtime release binary.

## Renderer backend boundary status

Version 3 of the C-compatible host renderer interface includes context lifecycle, a bounded host GL identity query and optional HDC-associated adapter metadata. The inherited OpenGL/WGL backend remains the only provider. The latest host contract test passed in [run 47289557717](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47289557717); full Windows QEMU CI for this revision is tracked in [run 47289557722](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47289557722). Physical HDC mapping, physical WGL identity and hybrid render/display behaviour remain unverified. See [RENDERER_BACKEND.md](RENDERER_BACKEND.md).

The Chunk 40 renderer startup diagnostics now use direct stdout writes plus
`fflush`, avoiding the inherited debug-gated `express_printf` no-op path.
The host-inventory assembler can consume that QEMU log using `--emulator-log`
and correlate the HDC LUID to DXGI and the exact (source adapter LUID,
VidPnSourceId) pair to active QueryDisplayConfig paths. This correlation is
captured separately from render identity.


This does not complete the renderer backend architecture: EGL surfaces/configs, GL resource translation, graphic-buffer ownership, synchronization, readback, composition, presentation and actual GPU selection remain in the legacy renderer or unimplemented.

## Protocol-source and host-contract status

The official Trinity project website identifies the guest-side implementation as proprietary and not included in the public host source release. No public guest-side Express producer/driver source revision or versioned ABI could be pinned. See [PROTOCOL_CONTRACT.md](PROTOCOL_CONTRACT.md).

The host-side contract is now isolated in [direct_express_protocol.h](../../include/direct-express/direct_express_protocol.h) and checked by [tools/ff-gpu/protocol-contract](../../tools/ff-gpu/protocol-contract/README.md). The tests assert the host's 56-byte, 8-byte-aligned Direct_Express_Flag_Buf layout and function-ID bit extraction. The Windows CMake/build/CTest workflow passed in [run 47087563234](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47087563234). These tests do not prove that the unavailable guest producer uses the same layout or descriptor semantics.


## Host GL identity diagnostic

The version-3 renderer boundary exposes a bounded query for the verified main
host GL context's vendor, renderer, version and shading-language strings. When
available, it also queries the adapter LUID and VidPN source associated with
that context's HDC using D3DKMT, and closes the returned adapter handle. Guest-
facing ARM/Mali strings remain separate. This metadata is the HDC-associated
adapter/output, not proof of the physical GL render adapter; no DXGI adapter is
selected and the render-adapter LUID remains unresolved. Physical laptop and
hybrid display-path validation remain pending. The C99 mock-backend test
covers identity and optional HDC adapter metadata dispatch/error clearing.


## Windows build environment repair (Chunk 11)

The failed CI log for run [47092705144](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092705144) identifies the exact blocker: the `msys2/setup-msys2` package installation rejected the four requested targets `mingw-w64-x86_64-tools-git`, `mingw-w64-x86_64-winstorecompat-git`, `mingw-w64-x86_64-libmangle-git` and `mingw-w64-x86_64-glfw`. The job stopped before configure or compilation.

The Windows workflow has now been migrated from deprecated MINGW64 to the MSYS2 UCRT64 GCC environment. Its package set uses the current UCRT64 toolchain, tools, runtime libraries and GLFW package IDs. A preflight step checks the compiler target and pkg-config metadata for GLib, SDL2, Pixman, Capstone and GLFW before running configure. The replacement workflow's configure/build result is pending; the project is not yet marked as having a reproducible Windows build.


## Pinned libslirp submodule repair (Chunk 11)

The first UCRT64 configure succeeded and reported SDL2 enabled and WHPX enabled. The subsequent build failed in the `slirp/all` prerequisite because the imported repository had the `slirp` entry in `.gitmodules` but no root-tree gitlink, leaving `slirp/` without a Makefile. The official Trinity upstream tree at commit `a570269885e296d22e58b14a4a8b100775679b9b` pins `slirp` to `2faae0f778f818fadc873308f983289df697eb93`. This exact commit is available in the QEMU-maintained GitHub mirror `qemu/libslirp`. The downstream repository now restores that gitlink without changing the pinned source revision and updates the submodule URL to the mirror. The Windows workflow verifies the checkout and exact submodule SHA before installing the toolchain. The next CI result must still pass the full build before the Windows QEMU baseline can be called reproducible.


The follow-up run [47095099205](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47095099205) confirmed the submodule itself checks out correctly at the pinned SHA. Its assertion step was invoked with the job-wide `msys2 {0}` shell before MSYS2 had been installed, causing `msys2: command not found`. The workflow now assigns that early checkout assertion to PowerShell explicitly; this is a workflow shell-order fix, not a libslirp source or revision problem.


## Windows renderer compile unblock — Chunk 12

Run [47095298731](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47095298731) proved that the UCRT64 package manifest, compiler/pkg-config preflight, binutils aliases, pinned libslirp checkout and QEMU configure phase now work. Configure reported SDL and WHPX enabled. The first compile failure was isolated to missing declarations for `glfwGetWin32Window` and `glfwGetWGLContext` in `hw/express-gpu/express_gpu_backend_gl.c`. The translation unit now enables `GLFW_EXPOSE_NATIVE_WIN32` and `GLFW_EXPOSE_NATIVE_WGL` before `GLFW/glfw3native.h`, as required by GLFW's native API header. The next Windows CI run must pass the full compile and link before the baseline can be marked reproducible.

A separate, non-fatal configure diagnostic remains: the inherited `tests/docker/docker.py` helper imports Python's unavailable `pwd` module under Windows MSYS2 Python. Configure still succeeded. Do not alter the helper unless a subsequent required build step proves it blocks the Windows build.


## Express renderer compile fixes — Chunk 13

The Windows build in [run 47097084861](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47097084861) passed the full toolchain/configure path and compiled beyond the GLFW native-header change. Compilation then exposed three specific classes of errors in `express_gpu_render.c`: a same-file helper called before declaration; four `glGetIntegerv` pointer-to-array arguments; and incorrect conversion between small integer values and `GHashTable` gpointer storage. Chunk 13 adds a static helper prototype/definition, passes the four query arrays as `GLint *` expressions, and uses `GPOINTER_TO_INT` / `GINT_TO_POINTER` for the map's integer values. A new Windows CI run must complete compile and link before the inherited QEMU build is marked successful.

The independent host Express contract tests passed in [run 47097084881](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47097084881). They validate host protocol/renderer contract tests only and are not evidence that the inherited QEMU renderer builds or that the unavailable guest ABI is compatible.


## Chunk 14 — Express translator compile fixes

Windows build run [47098603891](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603891) reached `glv3_trans.c` and exposed incompatible pointer qualifications for string arrays, an incorrectly typed `Guest_Mem` argument in the diagnostic helper path, and missing declarations because the translation unit did not include `glv3_program.h`. Chunk 14 makes those types explicit and corrects the test helper's scatter/gather handling. The next full Windows build is required to validate these changes; no full-build success is claimed yet.


## Chunk 15 — Shared sync-context policy

Build run [47100756677](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47100756677) failed in `glv3_texture.c` on an undeclared sync-context-mode macro that was private to `egl_sync.c`. Chunk 15 centralizes the mode selection in `express_gpu_backend.h`, switches both call sites to the shared helper, and changes the texture-binding query output variable to `GLint` for `glGetIntegerv`. A fresh full build is required; no compile/link success is yet claimed.

## Chunk 16 — OpenGL buffer-offset argument conversions

Windows build run [47102344094](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47102344094) passed checkout, submodule verification, UCRT64 dependency installation, toolchain preflight, binutils aliases and QEMU configure (SDL/WHPX enabled), then failed in hw/express-gpu/glv3_vertex.c. The compiler reported ten integer-to-pointer argument errors across vertex attribute and indexed-draw APIs. These legacy OpenGL APIs use pointer-shaped arguments as byte offsets while the corresponding buffer is bound.

Chunk 16 centralizes the conversion in gl_buffer_offset(GLintptr), which converts through uintptr_t before returning const void *. The affected non-DSA calls preserve their existing offset calculations and buffer-binding order. DSA calls continue to pass integer GLintptr offsets. The read-only set_indices_data descriptor parameter is also const-qualified to remove qualifier-loss warnings at its callers.

The independent host contract workflow [47102344287](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47102344287) passed, but does not compile the full QEMU renderer. A fresh full Windows build is required; no compile/link success is claimed.
## Chunk 17 — Express resource/program GLib and declaration fixes

Windows build [47104927226](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47104927226) passed the UCRT64 setup and QEMU configure stages, then exposed compile errors in glv3_resource.c and glv3_program.c. The resource translation unit now includes the existing glv3_program.h declaration for init_program_data. The vao_point_data foreach callback now uses the void GHFunc signature and boxes/unboxes its GLuint user data; the vao0 lookup key is boxed as a direct pointer. Program external-state tracking now boxes its GLuint key and integer flag consistently and decodes the flag with GPOINTER_TO_INT. The packed program metadata cursor is explicitly cast to int * at its integer-field write sites.

Host-contract run [47104927239](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47104927239) passed independently; it does not compile the complete QEMU renderer. A new full Windows compile/link is required. No full-build success is claimed.
## Chunk 18 — EGL translator handle, attribute and output descriptor types

Windows build [47106788635](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47106788635) passed UCRT64 setup and QEMU configure, then stopped in egl_trans.c on five type errors. EGL sync attributes are EGLAttrib values, so the translator now returns the value using pointer-width storage. eglCreateSync's attribute list is scanned as EGLAttrib entries with a bounded parser that reads from the packed buffer via memcpy (avoiding alignment assumptions), then copied to aligned storage. The queue-buffer helper now receives its opaque Graphic_Buffer ID as uint64_t, matching the global gbuffer map. The d_eglSwapBuffers helper explicitly accepts Guest_Mem output descriptors and uses them directly with guest_read; the translator validates both descriptor lengths before dispatch.

Host-contract run [47106788746](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47106788746) passed independently; it does not compile the complete QEMU renderer. A fresh full Windows compile/link is required. No full-build success is claimed.

## Latest renderer build checkpoint — Chunk 19

Windows build [47108729672](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729672) passed UCRT64 dependency installation, toolchain checks, binutils aliases and QEMU configure, then failed compiling `hw/express-gpu/egl_surface.c`. The compiler error was a missing return value in the non-void `d_eglCreateImage()` missing-shared-context path. Chunk 19 returns `-1`, matching the function's existing invalid-attribute-list failure convention. The nearby `glGetIntegerv` query variables are now `GLint`, with explicit casts only at GL object-binding restore calls.

Host-contract workflow [47108729340](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729340) passed; it remains a host-only check and is not evidence of a complete QEMU build. A fresh Windows build is required to verify Chunk 19. Android boot/ADB and physical GPU/display testing remain outstanding.


## Latest renderer build checkpoint — Chunk 20

Windows build [47110503483](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503483) passed UCRT64 dependency installation, toolchain checks, binutils aliases and QEMU configure, then compiled through `egl_surface.c` and failed in `hw/express-gpu/egl_display_wgl.c`. The failing assignments passed `Egl_Display_WGL *` where `Egl_Display *` was expected, despite `Egl_Display` being the first embedded member. Chunk 20 returns the address of that embedded member and consistently passes the base pointer to the WGL extension initializer. It also const-qualifies the read-only candidate configuration array parameter.

Host-contract workflow [47110503549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503549) passed independently; it is not evidence of a complete QEMU build. A fresh Windows compile/link is required to verify Chunk 20. Android boot/ADB and physical GPU/display testing remain outstanding.


## Latest renderer build checkpoint — Chunk 21

Windows build [47111689565](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689565) passed UCRT64 setup/configure and compiled through the WGL display code before failing in `hw/express-gpu/glv1.c`. The compiler identified a numeric byte offset passed to `glVertexAttribPointer()` where a pointer-shaped buffer offset is required, plus two shader-source argument type mismatches. Chunk 21 adds an offset helper that converts through `uintptr_t`, makes the `glGetIntegerv` output locals `GLint`, restores GL names with explicit `GLuint` casts, and changes shader strings to `const GLchar *`. The helper prototype is updated to `void prepare_draw_texi(void)`.

Host-contract workflow [47111689333](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689333) passed independently; it does not compile the full QEMU renderer. A fresh Windows compile/link is required to verify Chunk 21. Android boot/ADB and physical GPU/display testing remain outstanding.


## WGL capability inventory (Chunk 30)

A standalone Windows diagnostic now creates a hidden default WGL context and records its GL vendor, renderer and version strings plus exact advertisement of `WGL_NV_gpu_affinity` and `WGL_AMD_gpu_association`. It emits a JSON report even when a headless host cannot create a context and explicitly reports that no adapter selection was applied and no render-adapter LUID is known. The Windows workflow compiles the utility, tests extension-token parsing and validates the report schema. The new workflow result and physical Intel/AMD/NVIDIA reports are pending. An advertised extension is only a capability signal, not proof of adapter enumeration, selection or rendering.


The first hosted Windows run created a WGL context but did not provide an ARB or EXT WGL extension string. The report now carries `wgl_extension_string_available`; when false, the affinity-extension fields are JSON `null` and must be read as unknown rather than negative capability evidence. This is a CI-host observation only, not a physical GPU compatibility result.


The WGL capability probe compiled with MSVC, passed its extension-token self-test and passed its Windows JSON-contract workflow in [run 47150441250](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47150441250). The hosted runner created a WGL context but did not expose an ARB/EXT extension string; the output correctly reports affinity capabilities as unknown. This does not validate any physical Intel, AMD or NVIDIA GPU, nor does it select or identify the render adapter. The full Trinity/QEMU regression workflow on this source revision remains a separate CI gate.


## Consolidated host graphics inventory (Chunk 31)

A Python standard-library assembler now combines the DXGI adapter inventory, Vulkan physical-device inventory and default WGL capability report. It invokes the existing exact-LUID matcher and preserves matched, unmatched, ambiguous and identity-conflict records. Each input is recorded with a filename and SHA-256. DXGI attached-output counts are shown as output inventory only; the WGL GL identity is not guessed onto a DXGI adapter; render-adapter and HWND presentation-adapter LUIDs remain null. The new Windows Python CI run and physical laptop report capture are pending. This is a diagnostics/reporting layer, not renderer selection.


**Latest merged checkpoint:** PR #9 (Chunk 56) merged at `aeea2e2592bd2431d480f3847d69d69f4a2ad844`. PR and merge-triggered host-contract/full Windows workflows passed: [47369112326](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47369112326), [47369112297](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47369112297), [47370901211](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47370901211) and [47370901367](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47370901367).

**Current change:** Chunk 57 bounds the two GL uniform-query payload paths and adds a portable C99 counted-array size contract. PR and CI validation are pending.


**Latest merged checkpoint:** PR #10 (Chunk 57) merged at `3754c8aa86f6619a3148f91eb0ce2e5089d5a0a4`. PR host-contract and full Windows Trinity/QEMU workflows passed: [47377993764](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47377993764), [47377993529](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47377993529). Merge-triggered host-contract [47381438190](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47381438190) passed; merge-triggered Windows run [47381438207](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47381438207) was compiling Trinity/QEMU at checkpoint.

**Current change:** Chunk 58 bounds seven GL query name/log output paths and adds a portable C99 result-size contract. PR and CI validation are pending.


## Counted GL query-array bounds (Chunk 59)

Chunk 59 hardens `glGetProgramResourceiv` and `glGetAttachedShaders`: negative counts and count-to-byte overflow are rejected before constructing host output pointers; result sizing includes the fixed `GLsizei` prefix; input/output descriptor scatter capacity is checked; and output storage is zero-initialized. The existing C99 uniform-payload contract now includes fixed-prefix cases and 17 checks. Submitted in [PR #12](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/12). The standalone C99 helper passed 17/17 strict-warning/ASan/UBSan checks, and PR host-contract run [47387215236](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47387215236) passed all eleven CTest executables; full Windows PR run [47387214847](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47387214847) remains in progress before configure/build. This remains host-side validation only, not guest ABI or physical GPU evidence.


## GL program-result output bounds (Chunk 60)

Chunk 60 applies the existing fixed-prefix result-size and descriptor-capacity checks to `glGetProgramBinary`, `glGetShaderSource` and `glGetProgramPipelineInfoLog`. It safely reads the guest argument header, rejects negative `bufSize`, accounts for output length/format metadata, and zero-initializes checked result storage before guest copy-back. The QEMU-independent query-output contract now includes length-only and length-plus-format layouts. Submitted in [PR #13](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/13); PR CI is pending.


## Uniform-block active-index output bounds (Chunk 61)

Chunk 61 fixes `glGetActiveUniformBlockiv` output sizing. For `GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES`, the handler first queries `GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS`, then validates the complete `GLint` output-array size and scatter descriptor before the result query. Scalar pnames require one `GLint`. The input header is copied from a validated guest payload and result memory uses checked zero initialization. The existing C99 uniform-payload tests now include active-index array, truncation, zero-count and negative-count cases. Merged through [PR #14](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/14) at `0ad39142d444134295c30e43ad1cf283e3ef0ba7`. Merge-triggered host-contract run [47486922997](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47486922997) passed; merge-triggered Windows run [47486922940](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47486922940) was compiling Trinity/QEMU at the last check.


## Compressed-texture format query output bounds (Chunk 62)

The `glGetIntegerv` decoder now handles `GL_COMPRESSED_TEXTURE_FORMATS` as a variable-length `GLint` array. It queries `GL_NUM_COMPRESSED_TEXTURE_FORMATS` to obtain the current host driver's element count, validates nonnegative count, overflow-safe byte sizing and complete output scatter capacity before issuing the format-list query, then uses checked zero-initialized storage and copies back only the exact result bytes. The portable C99 counted-array contract is extended with six compressed-format cases. The change is isolated to host query marshalling; PR CI is pending and guest ABI/physical GPU validation remain outstanding.



## Chunk 66 — bounded glGetInternalformativ result output

The `glGetInternalformativ` handler no longer reads its four-field guest
header through direct pointer casts or computes `count * sizeof(GLint)` in
signed `int` arithmetic. It copies the fixed header from a validated guest
payload, checks the signed element count with the shared overflow-safe
counted-array helper, validates the complete output scatter capacity before
calling host GL, uses checked zero-initialized `GLint` storage, and copies
back only the exact required bytes. The portable C99 counted-array suite now
has explicit exact, truncated, zero-count and negative-count cases for this
query. PR and full Windows validation are pending; guest ABI and physical GPU
validation remain unverified.



## Chunk 67 — bounded glGetMultisamplefv output

The legacy `glGetMultisamplefv` handler directly cast its guest
pname/index header and calculated its output extent locally, then copied the
entire output descriptor. Chunk 67 reuses a generalized bounded
`GLenum + GLuint` header decoder and the shared typed query-output helper.
For `GL_SAMPLE_POSITION`, the helper derives the two-`GLfloat` result size,
checks the complete guest scatter capacity before dispatch, uses checked
zero-initialized storage and copies back only the exact result bytes.
The C99 counted-array suite now includes exact two-float, truncated and
oversized-descriptor cases.

PR host-contract and full Windows validation are pending. Guest producer ABI,
Android runtime and physical GPU/game validation remain outstanding.



## Chunk 68 — bounded glGetSynciv output

The `glGetSynciv` handler no longer decodes its sync/pname/bufSize input
with direct guest-pointer casts or computes the count-derived output extent
using signed `int` multiplication. It now reads the fixed input header from
a validated payload, checks nonnegative `bufSize` using the shared prefixed
counted-array helper, reserves the fixed `GLsizei length` result prefix,
and validates the complete guest scatter capacity before the host call.
The output is zero-initialized and only the exact prefix-plus-array bytes are
copied back. The C99 contract includes exact, truncated, zero-count,
negative-count and extra-descriptor-capacity cases.

PR host-contract and full Windows validation are pending. Guest sync-handle
ABI, Android runtime and physical GPU/game validation remain outstanding.


## Chunk 69 — bounded texture-level parameter query output

The legacy `glGetTexLevelParameteriv` and `glGetTexLevelParameterfv`
handlers directly cast the guest target/level/pname header, sized the output
with local signed arithmetic and copied the entire output descriptor back.
Chunk 69 adds a bounded three-field header decoder using the checked guest
payload helper and aligned `memcpy`. Both typed handlers now use the common
pname-derived output count, validate complete guest scatter capacity, allocate
checked zero-initialized `GLint`/`GLfloat` result storage and copy back only
the exact bytes. Existing target-based and DSA query dispatch is preserved.

The portable C99 counted-array contract now covers scalar and four-element
results for both integer and float widths, short descriptors and extra
descriptor capacity. No guest command IDs, parameter ordering or transport
layout changed.

Push and PR host-contract checks passed (11/11 CTest targets), and the full Windows Trinity/QEMU PR workflow passed build, binary smoke tests and runtime preflight. Merged through [PR #22](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/22) at `3f17f819c86a4ed5debba0161b602d39b0a663c3`. Merge-triggered host-contract run [47503571971](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47503571971) passed; merge-triggered Windows run [47503571984](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47503571984) was still running at the last check. Guest producer
descriptor ABI, Android runtime and physical GPU/game validation remain
outstanding.


## Chunk 70 — bounded texture parameter query output

The `glGetTexParameteriv` and `glGetTexParameterfv` handlers decode
their fixed target/pname header through validated guest-payload memory and
aligned `memcpy`. They use shared pname-derived typed output sizing, verify
complete scatter capacity, allocate zero-initialized result storage and
copy back only exact result bytes. The external-texture binding/restore
sequence and DSA texture-name path are preserved.

Push and PR host-contract checks passed (11/11 CTest targets), and the full
Windows Trinity/QEMU PR workflow passed build, binary smoke tests and runtime
preflight. Merged through [PR #23](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/23)
at `9f8422845aaab254c3c8c872744f8bd18eb47719`. Merge-triggered host-contract
run [47504834721](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47504834721)
passed; merge-triggered Windows run
[47504834697](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47504834697)
had reached Trinity/QEMU compilation after successful configuration at the
last check. Guest producer descriptor ABI, Android runtime and physical
GPU/game validation remain outstanding.

## Chunk 71 — bounded sampler parameter query output

The paired `glGetSamplerParameteriv` and `glGetSamplerParameterfv`
handlers now decode the fixed `GLuint sampler + GLenum pname` header with
a typed bounded guest-payload helper and aligned `memcpy`. They use the
shared pname-derived output sizing helper with exact `GLint`/`GLfloat`
widths, validate complete scatter capacity before dispatch, allocate
zero-initialized output buffers and copy back only the exact result bytes.
Eight portable C99 contract checks cover scalar/vector integer and float
sizes, truncated descriptors and exclusion of excess descriptor capacity. The shared
`gl_pname_size()` table now also maps `GL_TEXTURE_BORDER_COLOR` to four
components, preventing the vector query from falling through to the one-element
default.

No guest command IDs, parameter ordering or transport layout changed.
PR/CI validation is pending. Matching guest producer ABI, Android runtime
and physical GPU/game validation remain outstanding.



## Chunk 72 — bounded query-object getter output

The `glGetQueryiv` and `glGetQueryObjectuiv` handlers now decode their
fixed two-field guest headers through the established bounded
`GLenum + GLenum` and `GLuint + GLenum` helpers rather than direct
guest-pointer casts. Both use the shared pname-derived typed output sizing
helper, validate complete scatter capacity before GL dispatch, allocate
zero-initialized result buffers and copy back only the exact required bytes.
The C99 contract adds scalar `GLint` and `GLuint` exact-size, truncation
and excess-descriptor-capacity cases.

No guest command IDs, argument ordering or transport layout changed.
PR/CI validation is pending. Guest query-handle/descriptor ABI, Android
runtime and physical GPU/game validation remain outstanding.


## Chunk 73 — bounded framebuffer query getter output

The paired `glGetFramebufferAttachmentParameteriv` and
`glGetRenderbufferParameteriv` handlers now decode their fixed guest
headers through bounded payload helpers and aligned `memcpy`, replacing
the old direct guest-pointer casts. Both use shared pname-derived
`GLint` output sizing, validate the complete guest scatter capacity before
host GL dispatch, allocate checked zero-initialized result buffers and copy
back only the exact scalar bytes. Six portable C99 cases cover exact
capacity, truncation and excess descriptor capacity for both handlers.

Push and PR host-contract CI (11/11 CTest targets) and the full Windows
Trinity/QEMU PR build, binary smoke tests and runtime preflight passed.
Merged through [PR #26](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/26)
at `589175649fd00bf6a12c8813cf96cd4dda5ed9b8`. Merge-triggered
host-contract and Windows workflows were still running at the latest check.
Matching guest output descriptor ABI, Android runtime and physical
GPU/game validation remain outstanding.



## Chunk 74 — bounded program and shader query output

The paired `glGetProgramiv` and `glGetShaderiv` handlers now decode
their fixed object/pname headers through the typed bounded guest-payload
decoder and aligned `memcpy`. Both use pname-derived `GLint` output
sizing, validate full scatter capacity before host GL dispatch, allocate
zero-initialized result buffers and copy back only exact result bytes.
The program query preserves the three-component
`GL_COMPUTE_WORK_GROUP_SIZE` result. Nine portable C99 checks cover
scalar program/shader output and three-component work-group sizing,
truncation and excess descriptor capacity.

Final PR host-contract and full Windows Trinity/QEMU checks passed,
including binary smoke tests and runtime preflight. Merged through
[PR #27](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/27) at
`2622fa28da591c60beed78680bc1517096317a4c`. Merge-push host-contract
and Windows build checks also passed. Matching guest handle/output
descriptor ABI, Android runtime and physical GPU/game validation remain
outstanding.


## Chunk 75 — bounded framebuffer and program-pipeline parameter getters

The paired `glGetFramebufferParameteriv` and
`glGetProgramPipelineiv` handlers no longer decode their fixed headers
through direct guest-pointer casts, size outputs locally or copy back the
full output descriptor. Chunk 75 reuses the bounded
`GLenum + GLenum` and `GLuint + GLenum` header decoders and the shared
pname-derived output-size helper with the exact `GLint` element width.
Both validate complete output scatter capacity before host GL dispatch,
allocate zero-initialized result buffers and copy back only the exact
required bytes.

Six portable C99 checks cover exact scalar capacity, truncated descriptors
and excess descriptor tail capacity for both getters. Final PR-head
host-contract [47627241108](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47627241108)
and full Windows Trinity/QEMU PR build
[47627241103](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47627241103)
passed, including binary smoke tests and runtime preflight. Merged through
[PR #28](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/28) at
`f976a6a32dd93a033ba4be990a3774c26ffd362f`. Merge-push host-contract
[47628630155](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47628630155)
and Windows build
[47628630008](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47628630008)
were still running at the last check. Matching guest descriptor ABI,
Android runtime and physical GPU/game validation remain outstanding.


## Chunk 76 — bounded program-interface query output

The `glGetProgramInterfaceiv` handler now decodes its fixed
`GLuint program + GLenum programInterface + GLenum pname` header through
a typed bounded guest-payload helper and aligned `memcpy`, instead of
direct guest-pointer casts. It uses the shared pname-derived output sizing
helper with the exact `GLint` width, verifies complete guest scatter
capacity before host GL dispatch, allocates zero-initialized output
storage and copies back only the exact scalar result.

Three portable C99 contract checks cover exact scalar capacity, truncated
output and exclusion of excess descriptor tail capacity. No guest command
IDs, argument ordering or transport layout changed. PR/CI validation is
pending. Guest producer descriptor ABI, Android runtime and physical
GPU/game validation remain outstanding.


## Chunk 77 — bounded uniform value getters

The `glGetUniformfv`, `glGetUniformiv` and `glGetUniformuiv`
handlers decode the fixed program/location header through validated guest
payload memory and aligned `memcpy`. They resolve the guest program to its
host object and match locations against live active-uniform metadata,
including array elements identified by their generated names.

A fail-closed type table maps supported scalar, vector, matrix, sampler,
image and atomic-counter types to exact component counts. Unknown types,
unmatched locations and incomplete output scatter capacity are rejected
before the host getter call. Each typed output uses checked zero-initialized
storage and copies back only the exact number of `GLfloat`, `GLint` or
`GLuint` elements.

Branch-push and PR host-contract checks and the full Windows Trinity/QEMU
PR workflow passed. Merged through
[PR #31](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/31) at
`cc77a023ab230220965e8da3fdacd91ed90a6789`. PR-head host contracts
[47633863970](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47633863970),
PR-head Windows build
[47633864057](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47633864057)
and merge-push host contracts
[47635045217](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635045217)
passed. Merge-push Windows build
[47635045212](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635045212)
was still running at the latest check. Guest producer descriptor ABI,
Android runtime and physical GPU/game validation remain outstanding.


## Chunk 78 — bounded buffer parameter query outputs

The paired `glGetBufferParameteriv` and `glGetBufferParameteri64v`
handlers decode their fixed target/pname header through the bounded
`GLenum + GLenum` decoder. A shared fail-closed contract accepts only
supported scalar buffer pnames; the 64-bit path further restricts the
allowed pnames to buffer size, map offset and map length. Each handler
checks the exact `GLint` or `GLint64` byte width and complete guest
scatter capacity before dispatch, uses checked zero-initialized storage
and copies back only the exact scalar result. DSA and target-bound
dispatch are preserved.

Portable C99 tests cover exact 32-bit and 64-bit capacities, truncation,
excess descriptor capacity, unsupported pnames and width mismatch.
PR-head host contracts [47635999883](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635999883),
PR-head Windows Trinity/QEMU
[47635999884](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635999884),
branch-push host contracts
[47635995853](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635995853)
and merge-push host contracts
[47637139401](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47637139401)
passed. PR #32 merged at
`1f9def54ece57dfe2309a1b67943f4f0a1e749cc`. Merge-push Windows
Trinity/QEMU [47637139422](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47637139422)
was still compiling at the latest check. Guest producer descriptor ABI,
Android runtime and physical GPU/game validation remain outstanding.


## Chunk 79 — bounded vertex attribute value getters

The `glGetVertexAttribfv`, `glGetVertexAttribiv`,
`glGetVertexAttribIiv` and `glGetVertexAttribIuiv` handlers now decode
the fixed `GLuint index + GLenum pname` header with the bounded typed
decoder and aligned `memcpy`. A fail-closed pname mapper recognizes the
OpenGL vertex-attrib array state pnames; `GL_CURRENT_VERTEX_ATTRIB`
requires four result components while the other supported pnames require
one. The pointer pname is intentionally excluded because it belongs to
`glGetVertexAttribPointerv`, not these value getters.

Each getter validates its exact `GLfloat`, `GLint` or `GLuint` byte
capacity and the complete guest scatter payload before host GL dispatch.
It allocates checked zero-initialized storage and copies back only the
required scalar or vec4 result bytes. The C99 contract checks cover all
scalar pnames, all three value widths, scalar and vec4 sizing, truncation,
excess descriptor capacity, pointer-pname rejection, unknown pnames and
invalid widths.

No guest command IDs, argument ordering or transport layout changed.
PR-head host-contract [47638259237](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638259237),
branch-push host-contract
[47638233057](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638233057),
and PR Windows Trinity/QEMU
[47638259184](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47638259184)
passed. Merge-push host-contract
[47639027549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639027549)
passed; merge-push Windows Trinity/QEMU
[47639027455](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639027455)
was still building at the latest check. Merged through
[PR #33](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/33) at
`64107ef6dfb9cb19ae8b08ad568c4b42edffcb2e`. Guest producer descriptor
conventions, Android runtime and physical GPU/game validation remain
outstanding.


## Chunk 80 — bounded program-name lookup getters

The `glGetAttribLocation`, `glGetUniformLocation` and
`glGetFragDataLocation` host handlers now decode the fixed program
`GLuint` through a bounded payload helper and materialize the name
argument only after validating one NUL-terminated C string in the full
guest payload. The bounded string helper supports both direct guest
memory and scatter-backed descriptors, rejects missing terminators,
and releases only host-allocated temporary storage.

All three handlers validate an exact scalar `GLint` output descriptor
and its complete guest scatter capacity before invoking the host GL
lookup. They copy back only the single result value, rather than the
entire output descriptor. No guest command IDs, parameter order or
transport layout changed. Chunk 80 branch-push host contracts
[47639701039](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639701039),
PR host contracts
[47639738039](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639738039),
PR Windows Trinity/QEMU
[47639738036](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47639738036),
merge-push host contracts
[47640673103](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47640673103)
and merge-push Windows Trinity/QEMU
[47640673089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47640673089)
all passed. PR #34 merged at
`8d638694bb7df02f748e814adddca49bf19562a9`. Matching guest
name-string descriptor ABI, Android runtime and physical GPU/game
validation remain outstanding.


## Chunk 81 — bounded program resource scalar lookups

The `glGetUniformBlockIndex`, `glGetProgramResourceIndex` and
`glGetProgramResourceLocation` handlers now use the existing bounded
program-ID decoders (a single `GLuint` or `GLuint + GLenum`) and the
Chunk 80 single-NUL-terminated name materializer. The resource-interface
enum is decoded from guest payload with aligned `memcpy` rather than a
direct pointer cast.

The three output types are validated independently: the uniform-block
and resource-index handlers return one `GLuint`, while the resource
location handler returns one `GLint`. Each path validates the exact
scalar capacity and complete guest scatter destination before host GL
dispatch, then copies back only the exact result bytes. Temporary name
storage is freed only when owned by the host translator.

Portable C99 tests exercise exact, truncated and oversized scalar
`GLuint`/`GLint` result capacities. No guest function IDs, argument
order or transport layout changed. Matching guest producer program/name/
output descriptor ABI, Android runtime and physical GPU/game validation
remain outstanding.


## Latest development checkpoint — 7 December 2026

Chunk 106 (`glShaderBinary`) merged through [PR #60](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/60) at `427629fe3cdc5c172cec2079d05243545fb9a008`; branch and PR-head host-contract, MergeGuard, full Windows Trinity/QEMU, and merge-push host-contract and Windows Trinity/QEMU checks passed.

Chunk 107 (`glProgramBinary_special`) merged through [PR #61](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/61) at `d587a25ed0e27452d74666415da39beba40738db`; branch and PR-head host-contract, MergeGuard, full Windows Trinity/QEMU, and merge-push host-contract and Windows Trinity/QEMU checks passed.

Chunk 108 (`glDrawBuffers`) merged through [PR #62](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/62) at `b557919969c635ae00f8e273f8c67f560d52f69a`. Branch-push host-contract [47791879411], PR-head host-contract [47791905552], MergeGuard [47791905585] and full Windows Trinity/QEMU [47791905424] passed. Merge-push host-contract [47794164860] passed; merge-push Windows Trinity/QEMU [47794164839] remained in progress.

Chunk 109 is active on `chunk-109-bounded-draw-arrays-headers` and submitted as [PR #63](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/63). PR-head Express host-contract [47794947562] and full Windows Trinity/QEMU [47794947641] are running; MergeGuard [47794947628] completed its initial run. The chunk bounds and alignment-safely decodes fixed headers for `glDrawArrays_origin` and `glDrawArraysInstanced_origin`, preserving the original signed GL arguments.

The proprietary guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

## Latest checkpoint — 8 December 2026

Chunk 134 (`glBindFramebuffer`) merged through [PR #88](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/88) at `a9d134cd570b36467912e9a4a97a4ef612399cfc`. Exact-head Express host-contract [48076632271](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076632271), full Windows Trinity/QEMU [48076630845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076630845), merge-push Express host-contract [48079184756](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079184756) and merge-push Windows Trinity/QEMU [48079184740](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079184740) passed.

Chunk 135 (`glBindProgramPipeline`) merged through [PR #89](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/89) at `91e1d0f109b32c23610ae18fd3583d4d76fadfe6`. Branch-push Express host-contract runs [48079880643](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079880643), [48079895967](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079895967) and [48079908700](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079908700), exact-head Express host-contract [48080521338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521338), MergeGuard [48080521419](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521419), full Windows Trinity/QEMU [48080521305](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521305) and merge-push Express host-contract [48082611411](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48082611411) passed. Merge-push Windows Trinity/QEMU [48082611451](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48082611451) remained in progress at the latest check.

Chunk 136 is active on `chunk-136-bounded-bind-transform-feedback`. It replaces the raw input reads in `FUNID_glBindTransformFeedback` with the existing bounded enum/index path. The shared `glv3_get_enum_index_params` now uses the existing C99 two-`uint32_t` decoder with explicit type-width checks. Parameter order and guest-to-host feedback-ID translation are preserved. Initial exact-head Express host-contract passed. Initial Windows Trinity/QEMU failed at link time because the new decoder source was missing from `hw/express-gpu/Makefile.objs`; the object registration has now been added on the PR branch and CI rerun is pending.

The proprietary guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.
## Current checkpoint: 8 December 2026

Chunk 136 (glBindTransformFeedback) exact-head Express host-contract,
MergeGuard and full Windows Trinity/QEMU checks passed on
ae83c1efa18bd6752e3d7846516fc368eecb6348. PR #90 is merged.

Chunk 137 is active on chunk-137-bounded-bind-attrib-location.
It replaces the unaligned fixed-header casts and unbounded name scan in
FUNID_glBindAttribLocation with the shared bounded payload materializer,
the C99 two-uint32_t header decoder and an in-range NUL-terminator check.
Guest-to-host program translation and GL dispatch remain unchanged.
Branch and PR validation are pending.

The proprietary guest producer ABI, Android runtime, physical GPU rendering
and application compatibility remain unverified.
## Current checkpoint: 8 December 2026 (Chunk 143)

Chunk 142 (glTexStorage2DMultisample) merged through PR #96 at merge commit
e1353b0fa1fa910ef5f461f7fbc93adfd324b9be. Branch-push Express host-contract
48126129299, exact-head Express host-contract 48126190885, MergeGuard
48126190545, full Windows Trinity/QEMU 48126190864 and merge-push Express
host-contract 48128247369 all passed. Merge-push full Windows Trinity/QEMU
48128246986 was still running at this checkpoint.

Chunk 143 is active on chunk-143-bounded-discard-framebuffer.
It replaces raw unaligned target/count reads and fallback allocation in
FUNID_glDiscardFramebufferEXT with bounded decoding of the target/count
prefix and counted attachment array. The C99 decoder checks total extent
with checked prefix-plus-array arithmetic and copies each GLenum with memcpy.
Negative GLsizei counts are preserved for normal OpenGL error handling;
zero counts require only the fixed header. Positive attachments are copied
into aligned host storage before the existing enum remapping and
glInvalidateFramebuffer dispatch. C99 coverage includes unaligned input,
field order, array values, descriptor tails, truncation, output capacity,
null/missing outputs, zero count and negative-count passthrough.
Branch and PR validation are pending.

The proprietary guest producer ABI, Android runtime, physical GPU rendering
and application compatibility remain unverified.


## Current checkpoint: 11 December 2026 (Chunk 211)

Chunk 210 (`FUNID_glProgramUniformMatrix4x2fv`, function ID 355) merged
through [PR #164](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/164)
at `9ee8f5888e916e3b8dbd1babd841e3c58a29bb79`. Exact-head Express
host-contract [48809176719](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48809176719),
MergeGuard [48809176512](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48809176512)
and full Windows Trinity/QEMU [48809176531](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48809176531)
passed. Post-merge Express host-contract
[48810759959](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48810759959)
and Windows Trinity/QEMU
[48810759840](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48810759840)
also passed. The verified main baseline for Chunk 211 is
`9ee8f5888e916e3b8dbd1babd841e3c58a29bb79`.

Chunk 211 is active on `chunk-211-bounded-program-uniform-matrix3x4fv`.
It replaces the unchecked input reads in
`FUNID_glProgramUniformMatrix3x4fv` (function ID 356) with the bounded
matrix materializer using component width twelve. Its host-observed record
has a 16-byte header followed by twelve 32-bit `GLfloat` values per matrix.
C99 coverage checks unaligned input, exact sizing, signed location,
transpose, raw float bits, descriptor tails, truncation, negative/zero counts
and output clearing. Branch and PR validation are pending.

The proprietary guest producer ABI, Android runtime, physical GPU rendering
and application compatibility remain unverified.


## Current checkpoint: 11 December 2026 (Chunk 212)

Chunk 211 (`FUNID_glProgramUniformMatrix3x4fv`, function ID 356) merged
through [PR #165](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/165)
at `59e5bf290ed57d38b626526f285c5c7f65478cc1`. Exact-head Express
host-contract [48816085048](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085048),
MergeGuard [48816085047](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085047)
and full Windows Trinity/QEMU [48816085124](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085124)
passed. Post-merge Express host-contract
[48818720018](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818720018)
passed; post-merge Windows Trinity/QEMU
[48818719992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818719992)
was still in progress at this checkpoint.

Chunk 212 is active on
`chunk-212-bounded-program-uniform-matrix4x3fv`. It replaces the
unchecked input reads in `FUNID_glProgramUniformMatrix4x3fv` (function ID
357) with the bounded matrix materializer using component width twelve.
Its host-observed record has a 16-byte header followed by twelve 32-bit
`GLfloat` values per matrix. C99 coverage checks unaligned input, exact
sizing, signed location, transpose, raw float bits, descriptor tails,
truncation, negative/zero counts and output clearing. Branch and PR
validation are pending.

The proprietary guest producer ABI, Android runtime, physical GPU rendering
and application compatibility remain unverified.


## Current checkpoint: 11 December 2026 (Chunk 213)

Chunk 211 (`FUNID_glProgramUniformMatrix3x4fv`, function ID 356) merged
through [PR #165](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/165)
at `59e5bf290ed57d38b626526f285c5c7f65478cc1`. Exact-head Express
host-contract [48816085048](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085048),
MergeGuard [48816085047](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085047)
and full Windows Trinity/QEMU [48816085124](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085124)
passed. Post-merge Express host-contract
[48818720018](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818720018)
and Windows Trinity/QEMU
[48818719992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818719992)
passed.

Chunk 212 (`FUNID_glProgramUniformMatrix4x3fv`, function ID 357) merged
through [PR #166](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/166)
at `379cfe571dbebf2c763e54963a27f7be289197c9`. Exact-head Express
host-contract [48819456725](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456725),
MergeGuard [48819456916](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456916)
and full Windows Trinity/QEMU [48819456758](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456758)
passed. Post-merge Express host-contract
[48821966522](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48821966522)
passed. Post-merge Windows Trinity/QEMU
[48821966291](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48821966291)
passed after the initial checkpoint. The verified baseline for Chunk 213 is
`379cfe571dbebf2c763e54963a27f7be289197c9`.

Chunk 213 (`FUNID_glDrawTexiOES`, function ID 364) merged through
[PR #167](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/167) at
`0ecb2f1a687da1385ee5280fd91c03e2d5e510fc`. Its post-fix branch-push
Express host-contract [48826108081](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826108081),
exact-head Express host-contract
[48826210871](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210871),
MergeGuard [48826210644](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210644)
and full Windows Trinity/QEMU
[48826210642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210642)
passed. Post-merge Express host-contract
[48828711014](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711014)
passed. Post-merge Windows Trinity/QEMU
[48828711068](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711068)
was still running at this checkpoint.

Chunk 214 is active on `chunk-214-bounded-flush-mapped-range-payload`.
It hardens `FUNID_glFlushMappedBufferRange_special` (function ID 370).
The inspected host-side header is 20 bytes: a 32-bit target followed by
signed 64-bit offset and length values. The new C99 helper copies each
field with `memcpy`, rejects truncated/null input, clears outputs on
failure and ignores tail capacity. The runtime wrapper uses the bounded
guest-payload accessor and verifies that host `GLintptr` and
`GLsizeiptr` are 64-bit before conversion. The original second data
parameter, command ID, parameter guard and special GL dispatch are
preserved. A standalone C99 contract test is registered with CTest, and
the new runtime object is registered in the production Makefile.

Branch and PR validation for Chunk 214 are pending. The proprietary guest
producer ABI, Android runtime, physical GPU rendering and application
compatibility remain unverified.


## Physical Android renderer checkpoint — 17 December 2026

The local `main` branch was fast-forwarded to `origin/main` at `2bfb5fe1`.
That synchronization added the physical Android testing report and upstream
Trinity guest/launch-contract documentation; it did not modify renderer source.

A local, uncommitted V2 EGL resource-lifetime/sync patch was then applied and
built on Windows with MSYS2 UCRT64. `make -j4` returned `BUILD_EXIT=0` and QEMU
launched under WHPX, initialized WGL on the AMD Radeon host OpenGL renderer and
shut down with `QEMU_EXIT=0`. The build still emitted non-fatal compiler warnings.

In `threading-fix-v2-test.txt`, the observed counts were:

- Missing GBuffer bind errors: 0.
- `SYNC_MISSING`: 0.
- `SYNC_CREATE` and `EGL_CREATE_SYNC_DISPATCH`: present for guest sync handles
  1 through 12 in the logged process scopes.
- `IMAGE_BIND_RECOVER`: 0; no recovery-path invocation was demonstrated.
- GBuffer writer-release wait timeouts: 7, each reporting a 12 ms interval.

The screenshot showed visible icons/controls but missing text and multiple white
or grey blank surfaces. The V2 run is therefore a partial improvement in the
logged resource lookup/sync signals, not a renderer correctness pass. The writer
event/state protocol is the next investigation target. In particular, inspect
all `is_writing` transitions, event reset/signal coverage and lock ordering
between `d_glBindEGLImage()` and the producer completion path. Do not merely
increase the timeout or claim that the visual issue is fixed.

Detailed evidence and reproduction commands are in
[RENDERER_RUNTIME_TEST_2026-12-17.md](RENDERER_RUNTIME_TEST_2026-12-17.md).
The manifest-driven Android ADB smoke harness remains a separate validation
path and was not run in this manual renderer test. The local renderer patches
remain uncommitted and have not been pushed to GitHub.


## GBuffer writer protocol — V3 candidate, 17 December 2026

The V2 runtime test recorded seven writer-release timeouts of about 12 ms, while
`SYNC_MISSING` and `glBindEGLImage: missing gbuffer` were both zero. The Android
screen still had missing text and white/grey blank surfaces.

The source inspection found a lock-order defect: `d_glBindEGLImage()` held
`gbuffer->is_lock` while waiting, but `d_eglQueueBuffer()` needed the same lock
during global-map lookup before it could end the write interval. The old reader
also continued binding after its short wait expired. Competing render contexts
could begin writing the same GBuffer without being serialized.

The V3 candidate replaces the Win32 event with a per-GBuffer `GMutex`/`GCond`
protocol. Readers drop `is_lock` while waiting, and `active_bind_refs` pins the
GBuffer across reader and QueueBuffer handoffs. Writer starts are serialized
across render-context owners: a new owner waits up to one second for the active
writer to finish. If that wait expires, the incoming GL call is not dispatched.
The writer-held reference is released when `gbuffer_end_write()` closes the
interval. An image bind also fails closed rather than sampling a buffer whose
writer has not finished.

The patch passes `git apply --check` against the V2 source snapshot. It has not
been compiled with the Windows toolchain or run in QEMU/Android. New diagnostics
include `GBUFFER_WRITE_BEGIN`, `GBUFFER_WRITE_END`,
`GBUFFER_WRITE_BEGIN_WAIT_FAILED` and `GBUFFER_WRITE_WAIT_FAILED`.

Next: apply the patch, build in MSYS2 UCRT64, then repeat the same Trinity guest
test. Check writer begin/end pairing by GBuffer ID and owner, and investigate
any begin/read wait failures. Verify that Quick Settings labels, application
text, icons and the white/grey blank surfaces render correctly. Do not call the
writer protocol fixed on the basis of a successful build or clean resource
counters alone.

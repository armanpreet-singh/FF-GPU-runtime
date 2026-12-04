# GPU Backend and Adapter-Selection Design

## Purpose

FF-GPU Runtime targets compatible laptop GPUs from NVIDIA, AMD and Intel. The current implementation builds inventories from Windows DXGI and Vulkan, then correlates them using stable device identity before attempting rendering-device selection.

“Use a GPU directly” means selecting that adapter as the rendering device through an API/driver path that supports it and verifying the device actually created. It does not bypass the operating system or physical laptop hardware.

## Three identities that must not be confused

1. **Available adapter:** a GPU enumerated by Windows or a graphics API.
2. **Render adapter:** the GPU on which the emulator's graphics work is executed.
3. **Presentation adapter:** the GPU/display engine that ultimately presents the image to the laptop panel or external monitor.

On hybrid laptops, render and presentation adapters may differ. Cross-adapter copies or synchronization may be required. HDMI/USB-C routing depends on laptop design and cannot be changed by a software preference alone.

## Implemented discovery and correlation chunks

### Chunk 1 — DXGI inventory

The Windows utility at [adapter-probe](../../tools/ff-gpu/adapter-probe/README.md) uses DXGI IDXGIFactory1::EnumAdapters1 to report adapter descriptions, vendor/device IDs, adapter LUIDs, memory figures and attached desktop outputs.

Its Windows CI build and JSON smoke test passed. Physical laptop testing remains pending.

### Chunk 2 — Vulkan physical-device inventory

The Windows utility at [vulkan-probe](../../tools/ff-gpu/vulkan-probe/README.md) uses the Vulkan loader to enumerate physical devices. It reports device names, vendor/device IDs, device type, API/driver versions, memory heaps, queue-family capabilities and device/driver UUIDs when available.

On Vulkan 1.1 devices, it also queries VkPhysicalDeviceIDProperties and reports the Windows device LUID when the driver marks it valid. The Windows CI configure/build/CLI smoke test passed; physical GPU enumeration remains to be tested on laptops with Vulkan-capable drivers.

### Chunk 3 — DXGI/Vulkan LUID matcher

The Python standard-library utility at [match-adapters](../../tools/ff-gpu/match-adapters/README.md) reads both probe JSON files and joins records only on an exact normalized adapter LUID. It then checks vendor_id and device_id for consistency.

It explicitly reports unique matches, unmatched devices, invalid/missing LUIDs, duplicate/ambiguous LUIDs and identity conflicts. It never falls back to names or enumeration order. Nine synthetic unit tests and a Windows CI workflow are included; all nine tests passed on a GitHub-hosted Windows runner ([run](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47078838344)).

This is identity correlation only. It does not itself create a Vulkan logical device, render a frame or switch QEMU to that GPU.

### Chunk 4 — Explicit Vulkan logical-device creation

The Vulkan probe now accepts `--select-luid HIGH:LOW`. It normalizes the supplied Windows LUID, requires exactly one Vulkan physical-device match, rejects missing/ambiguous identity, selects a graphics-capable queue family, calls `vkCreateDevice` with one queue and verifies `vkGetDeviceQueue` returns a non-null queue. The logical device is then destroyed.

The tool emits a machine-readable `selection` result with `--json`; unsuccessful selection returns exit code 1. Invalid LUID syntax is rejected before loading Vulkan. Windows CI validates compilation and CLI parsing. CI does not guarantee a physical Vulkan GPU/driver, so it does not claim successful real-hardware device creation.

This proves selection and minimal device/queue initialization in the standalone probe only. The [Win32 Vulkan presentation probe](../../tools/ff-gpu/vulkan-probe/README.md) now also exercises surface creation, graphics/present queue-family support, swapchain creation, transfer-clear submission and a one-frame present attempt on an LUID-selected device. This remains a standalone diagnostic, not a QEMU renderer integration. Physical laptop/display verification is outstanding.

### Chunk 5 — Win32 surface, swapchain and diagnostic present

The `ff-gpu-vulkan-present-probe` executable creates a native Win32 window and Vulkan surface, selects one physical device by exact Windows LUID, queries graphics and present support independently, and prefers a queue family that supports both. If distinct queue families are needed, it requests both and uses a concurrent-sharing swapchain.

It requires `VK_KHR_swapchain` and selects a compatible swapchain usage path from actual surface/format capabilities. It prefers transfer-destination images; when unavailable, it falls back to a color-attachment render pass only if the surface advertises `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and the selected format supports optimal-tiling color attachment. If neither mode is valid, it reports the missing capability instead of guessing. It creates a FIFO swapchain, acquires an image, records layout transitions and a clear operation, submits with acquire/render semaphores and a fence, then calls `vkQueuePresentKHR`. The result reports surface/swapchain/submit/present milestones and the two queue-family indices.

The Windows CI workflow passed configuration, compilation and help/invalid-LUID CLI checks ([run 47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356)). It does not run a physical WSI display test; laptop visual/presentation verification remains pending. A surface that lacks transfer-destination usage can use the color-attachment fallback when supported by the surface and selected format. JSON reports the selected `clear_method`. This is capability fallback in a standalone diagnostic, not proof that every driver/display path works.

### Chunk 6 — Read-only selection-readiness evaluation

The standard-library tool in tools/ff-gpu/selection-readiness evaluates an explicit render-adapter LUID against the combined host inventory. It accepts a Vulkan candidate only when a unique exact DXGI/Vulkan LUID match exists, vendor/device IDs agree, the Vulkan LUID is valid and a graphics queue is reported.

The evaluator never auto-selects a GPU or falls back by name, vendor, enumeration order, memory size or display-output count. A ready result only authorizes an attempt with the standalone Vulkan probe; it does not establish that vkCreateDevice succeeds.

For WGL, the result remains wgl_runtime_selection_not_implemented. NVIDIA/AMD affinity extension advertisement is surfaced as a capability signal, not invoked. Unknown WGL extension data remains unknown. Render and presentation adapter identities remain null. Sixteen synthetic unit tests cover exact-match readiness, conflicts, ambiguity, no-preference behavior, graphics-queue gating, NVIDIA/AMD/Intel handling and CLI provenance.

### Chunk 7 — LUID-bound Vulkan device-creation validation runner

The opt-in runner at tools/ff-gpu/vulkan-validation verifies that the standalone Vulkan probe attempts the exact adapter that passed the read-only readiness gate. It checks that the readiness report references the exact supplied inventory bytes, then invokes the built probe with --json and the explicit HIGH:LOW LUID using an argument array without a shell.

The JSON evidence records inventory, readiness and probe executable SHA-256 values, process exit/timeout, stdout/stderr, selected device record, exact LUID, vendor/device IDs, graphics queue and logical-device result. A success requires all checks and a zero process exit. Eighteen mock-driven tests pass in Windows CI run [47169091840](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47169091840), covering transfer-clear and color-attachment paths, stale/non-ready readiness, identity mismatch, missing present milestones, invalid metadata, invalid JSON and timeout.

This is a standalone Vulkan logical-device creation validation only. It does not connect Vulkan to the inherited QEMU renderer, render a frame, present a window or identify the display adapter. QEMU runtime selection remains false and render/presentation LUIDs remain unresolved.

### Chunk 8 — LUID-bound Win32 Vulkan presentation validation runner

The opt-in wrapper at tools/ff-gpu/vulkan-validation/run_present_probe.py reuses the same inventory hash and explicit LUID readiness gate as the device-creation runner. It invokes ff-gpu-vulkan-present-probe.exe with --json and --luid HIGH:LOW, without a shell.

A successful report requires the returned LUID and PCI vendor/device IDs to match the candidate; surface and swapchain creation; frame submission and queue-present success; valid graphics and present queue-family indices (which may differ); a positive swapchain image count and extent; a known transfer_clear or color_attachment_render_pass clear path; zero VkResult and a zero process exit. Provenance includes hashes of inventory, readiness and executable plus stdout/stderr and timeout status.

This still does not prove the frame was visibly displayed to a human or identify the physical monitor's presentation adapter. The result sets visual_output_human_verified=false, display_routing_identity=unresolved and QEMU runtime adapter selection=false. It does not connect the probe device to the inherited QEMU OpenGL/WGL renderer.

### Chunk 9 — Cross-report Vulkan evidence-pack validator

The Python standard-library utility at tools/ff-gpu/vulkan-validation/assemble_evidence_pack.py consumes the exact host inventory and readiness JSON used by both existing runner captures, plus the device-creation and presentation validation outputs. It verifies each report kind/schema, byte-exact inventory/readiness SHA-256 provenance, common normalized LUID and PCI vendor/device identity, required per-runner verification flags, and consistency between the presentation runner summary and its native probe payload. It also requires the input reports to preserve the existing non-claims for QEMU runtime selection, visual output and display routing.

A successful pack means the two standalone Vulkan evidence reports are internally consistent and each runner reported success for the same inventory/readiness candidate. The captures may come from different processes, sessions or workloads; the tool does not establish simultaneity. It does not prove a human-visible frame, identify the physical presentation adapter or integrate Vulkan into QEMU. The 16 synthetic evidence-pack unit tests passed in Windows CI, with all 48 combined Vulkan validation tests green in [run 47265703454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703454). Physical laptop validation is still required.

### Chunk 10 — Windows active display topology and DXGI LUID join

The new native C++20 tool at tools/ff-gpu/display-topology-probe uses `GetDisplayConfigBufferSizes` and `QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)` to capture the active Windows desktop paths. It calls `DisplayConfigGetDeviceInfo` for source GDI names, target monitor names/device paths, and adapter device paths; records source and target adapter LUIDs, IDs, output technology, rotation, scaling, refresh rate, target availability and individual query errors; and retries when the path buffers become stale during a topology change.

The host inventory assembler accepts an optional `--display-topology` report and correlates both endpoint LUIDs against DXGI using exact normalized LUIDs. It reports matched, unmatched and ambiguous outcomes without name/index fallback. The existing QEMU render/presentation adapter identity fields remain unresolved because active desktop topology is not an HWND-specific render/present trace.

The Windows native MSVC build and JSON smoke passed in [47268339642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268339642), and host-inventory Python CI passed 17 tests in [47268225355](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268225355). Physical internal-panel/external-monitor tests remain outstanding. The API may require an interactive console desktop and WDDM driver; query errors and unavailable monitor friendly names are retained rather than inferred. This work does not reveal physical MUX wiring or guarantee QEMU's window uses the source adapter.

### Chunk 11 — Per-window monitor and active display-path correlation

The display-topology probe supports optional `--hwnd HWND` and `--pid PID`. A supplied HWND is captured directly. PID mode enumerates top-level windows, filters to visible unowned windows belonging to the process, and chooses the largest bounding-rectangle area. The tool resolves the selected window's monitor using `MonitorFromWindow(MONITOR_DEFAULTTONEAREST)` and `GetMonitorInfoW`, records the GDI monitor device name/rectangles, and matches that name (case-insensitively) to active QueryDisplayConfig source GDI names. For a window crossing displays, the MonitorFromWindow largest-intersection rule selects one monitor (nearest fallback when the rectangle intersects none).

The optional window_context in the topology report includes HWND/PID, title/class, visibility, window bounds, monitor bounds/name/primary flag, matched path indices and an explicit no-match status. The host inventory assembler validates those indices and that the selected monitor's GDI name matches each indexed path source, then adds full path records plus exact-LUID DXGI correlations. Five additional tests passed as part of the 22 host-inventory tests in [47283869421](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47283869421).

This resolves the monitor/path associated with a window's current position; it does not establish the GPU rendering that window's GL context or identify the QEMU render adapter/present queue. It is not proof of physical MUX wiring or cross-adapter-copy behaviour. The native Windows build/API-JSON self-test and regular topology JSON smoke passed in [47284325208](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325208). The self-test covers decimal/hex/invalid selector parsing, a hidden test HWND, monitor resolution, GDI source-path matching and serialized JSON output.

## Inherited Express graphics path

The current host renderer does not consume Vulkan commands. The host-side path is a custom VirtIO descriptor transport with packed function IDs, an EGL decoder, GL v1/v3 decoders, per-thread OpenGL contexts, graphic-buffer/FBO management, GL synchronization and a separate GLFW/WGL composer/presenter. The source-level call flow and integration requirements are documented in [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md).

The guest-visible GL vendor/renderer strings are synthesized constants (ARM / Mali-G77) and must not be used as physical render-adapter telemetry. The host source separately queries actual GL vendor/renderer/version strings for logging.

The imported repository contains the host transport and decoder sources, but not the corresponding guest-side Express producer/driver source. Its structure layout, function IDs and ABI version must be located and pinned before transport changes or an integration claim.

The standalone LUID-selected Vulkan probe is not connected to this path. A Vulkan swapchain is only one small piece of a renderer backend; resource identity, GL state translation, EGL contexts/surfaces, graphic-buffer sharing, readback, synchronization and composition must also be handled.

## Backend choices

| Mechanism | What it provides | Important limitation |
| --- | --- | --- |
| DXGI adapter enumeration | Windows adapter inventory, vendor/device IDs and adapter LUIDs | Enumeration alone does not create a rendering device |
| Vulkan physical-device enumeration | Devices visible through installed Vulkan ICDs, properties, queues, memory and optional LUID | Enumeration alone does not create a logical device |
| Standalone Vulkan logical-device probe | Selects a unique LUID-matched physical device, creates a minimal logical device and verifies a graphics queue | No surface, swapchain, rendering or QEMU integration yet |
| DXGI/Vulkan LUID matcher | Exact adapter identity correlation across the two APIs | Cannot match when Vulkan does not expose a valid LUID |
| Vulkan device creation | Create a logical device for a selected compatible physical device | Requires renderer integration, features/extensions and a presentation strategy |
| Direct3D device creation with DXGI | Select a DXGI adapter for a D3D device | Requires a D3D renderer integration; not a drop-in replacement for inherited OpenGL |
| Existing OpenGL/WGL path | Reuses inherited Trinity renderer and Windows context path | Actual host adapter is not yet controlled/reported by an FF-GPU adapter preference; guest GL identity strings are synthesized |
| Inherited Direct-Express transport | Preserves the existing guest EGL/GL call contract | Guest-side producer ABI is not present in this source tree; do not change function IDs or descriptor layout without locating it |
| Standalone Vulkan diagnostic | Proves selected-device logical-device/surface/swapchain operations in isolation | Does not implement the Express GL/EGL renderer or consume its guest command stream |

A Vulkan backend is a candidate for explicit multi-vendor selection, not a predetermined implementation choice. Compare guest graphics compatibility, GLES translation/features, driver quality, performance and presentation costs before deciding. The current OpenGL path may remain useful as a fallback.

## Proposed runtime behaviour

1. Enumerate adapters from DXGI and Vulkan.
2. Correlate records by valid LUID and check vendor/device IDs.
3. Present Auto and user-preferred adapter options.
4. Create the rendering device through the selected backend.
5. Query/log the actual device after creation and compare it with the requested device.
6. Establish a presentation path to the target window/display.
7. Record whether rendering and presentation use the same adapter.
8. Fall back only with a clear diagnostic message and observable device change.

## Hybrid graphics and MUX constraints

- Windows graphics preference and vendor driver policy may influence adapter choice.
- Laptop firmware and physical MUX wiring determine which GPU directly drives some displays.
- Cross-adapter presentation may require copies and synchronization.
- Software cannot rewire a display connector or bypass a hardware MUX.
- 100% GPU utilization is not a correctness criterion; evaluate workload, frame cap, CPU bottlenecks and synchronization.

## Acceptance tests

For each validated GPU configuration, record laptop/CPU, GPU vendor/model and IDs, driver, Windows build, graphics API/backend, requested and actual render adapter, presentation adapter, guest image, workload, resolution, refresh rate, power mode, thermal state, FPS, frame-time percentiles, CPU/GPU activity and memory use.

The initial multi-vendor claim requires at least one Intel, one AMD and one NVIDIA test configuration. Hybrid configurations need separate validation.

The standalone logical-device probe must be exercised on physical Intel, AMD and NVIDIA configurations. Successful device creation must be followed by surface/swapchain and actual render/presentation validation before it is treated as a runtime backend. Exercise both the transfer-clear and color-attachment paths where supported and record the JSON `clear_method`.

## Non-goals

- Bypassing Windows, vendor drivers or laptop firmware restrictions.
- Promising compatibility with every GPU ever made.
- Claiming the installed dGPU is used without runtime evidence.
- Treating enumeration or identity matching as proof of rendering.
- Modifying target application APKs or bypassing game-integrity systems.

## Guest ABI availability and host-side contract checks

The upstream Trinity project website states that the guest-side implementation is proprietary and not included with the public host source release. No guest producer/driver revision or versioned ABI can currently be pinned from public source. The host-side reference and the limits of what can be verified are recorded in [PROTOCOL_CONTRACT.md](PROTOCOL_CONTRACT.md).

A QEMU-independent header now exposes the existing host function-ID macros and the host-declared call metadata structure. C++20 tests assert the host metadata size/alignment/offsets and bitfield extraction. These checks protect against accidental changes to the host's expected contract, but they do not show that the missing guest producer emits identical bytes or follows identical descriptor/synchronization semantics. Do not modify the guest transport or claim guest ABI compatibility on this evidence alone.


## Initial host backend seam

The first versioned C99 renderer boundary now wraps the current native context
lifecycle (initialization, shared WGL pbuffer context, independent GLFW child
context, make-current/unbind and destruction). Only the existing OpenGL/WGL
backend is wired. This is a step toward isolation, not a Vulkan or Direct3D
implementation and not explicit adapter selection.

Surface ownership, GL resource translation, graphic-buffer transfer, FBOs,
readback, sync, composition and present remain coupled to the legacy GL
renderer. No DXGI LUID or selected Vulkan device is passed into this backend.
See [RENDERER_BACKEND.md](RENDERER_BACKEND.md).


## Main WGL HDC association diagnostic (Chunk 39)

The inherited WGL renderer now attempts the documented D3DKMT HDC-to-adapter
mapping for the verified main compositor context. On success it records the
adapter LUID and VidPN source ID, then closes the temporary adapter handle.
This gives a native-DC association that can be compared with same-session DXGI
inventory and active display topology. It is not the actual GL render-adapter
identity, does not select a GPU and must not be used as a render-LUID
substitute on hybrid systems. The log therefore retains
`render_adapter_luid=unresolved`. See [RENDERER_BACKEND.md](RENDERER_BACKEND.md).


## Joining the main WGL HDC record into host inventory (Chunk 40)

The main renderer writes its HDC-to-adapter D3DKMT result and GL identity to
stdout and flushes the stream. The optional `--emulator-log` input in the host
inventory assembler hashes that raw log, parses exactly one HDC association
record, joins its LUID to DXGI by exact LUID, and joins its (LUID,
`VidPnSourceId`) pair to active QueryDisplayConfig source paths. This establishes
a native device-context/output association, not the GPU executing GL work; the
emulator render-adapter LUID remains unresolved.

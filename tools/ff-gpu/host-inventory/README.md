# FF-GPU host graphics inventory assembler

This standard-library Python tool combines the existing DXGI adapter, Vulkan physical-device and WGL capability probe reports into one provenance-aware JSON report.

## One-command capture (recommended)

After building the native probe executables, use the capture runner to pass one
session ID to every probe and assemble the aggregate automatically. Supply an
explicit ID when the QEMU log was captured with the same value:

~~~powershell
$sessionId = "ffgpu-laptop-a-2026-12-04"
# Set this before launching QEMU so its startup log carries the same ID.
$env:FF_GPU_CAPTURE_SESSION_ID = $sessionId

python tools/ff-gpu/host-inventory/capture_host_inventory.py --dxgi-probe build/ff-gpu-adapter-probe/Release/ff-gpu-adapter-probe.exe --vulkan-probe build/ff-gpu-vulkan-probe/Release/ff-gpu-vulkan-probe.exe --wgl-probe build/ff-gpu-wgl-capability-probe/Release/ff-gpu-wgl-capability-probe.exe --display-topology-probe build/ff-gpu-display-topology-probe/Release/ff-gpu-display-topology-probe.exe --emulator-log qemu-runtime.log --capture-session-id $sessionId --output-directory ff-gpu-captures
~~~

The runner creates a fresh ID with the ffgpu- prefix when the ID argument is
omitted. It invokes each executable with the JSON and capture-session arguments,
checks the exit code, JSON schema, UTC timestamp and exact returned session ID,
then saves each report under ff-gpu-captures/ID/ and writes
ff-gpu-host-inventory.json plus capture-manifest.json. The display-topology executable is optional; DXGI,
Vulkan and WGL executables are required. An optional QEMU log is hashed and
included in the assembler's session consistency check. A missing or mismatched
QEMU session remains visible in the aggregate rather than being silently
corrected.

The capture runner fails closed on a missing executable, failed probe,
malformed JSON, invalid capture metadata, mismatched ID or probe timeout. Each
probe has a 30-second default timeout; use the timeout-seconds argument to set a
value from 1 to 300 seconds. Previously written reports remain available for
diagnostics if a later probe fails, but no aggregate is written for an
incomplete capture. Each session directory is created exclusively; if it
already exists, the runner stops rather than overwriting earlier evidence.
Choose a new session ID or remove an earlier partial directory before retrying.
The capture manifest records the session ID, UTC capture boundaries, monotonic
elapsed durations, Python/platform context, each executable's filename and
SHA-256, each probe's arguments/exit code/timestamps, each raw probe report's
SHA-256, and the aggregate report's SHA-256. When a QEMU log is supplied, its
filename, hash and parsed runtime capture metadata are also included. The
manifest deliberately stores executable basenames rather than absolute local
paths so the record is portable and does not disclose local directory names.
SHA-256 values fingerprint file bytes; they do not attest publisher identity,
binary safety or physical GPU behavior. The manifest itself is written last,
after the aggregate report, and is not included in its own hash.

The runner does not start QEMU, select a GPU or claim render-adapter identity.

## Verify a completed capture (Chunk 47)

Run the offline verifier against the manifest. It hashes every probe report and
the aggregate report from the capture directory, checks each report's session
metadata against the manifest, and cross-checks aggregate input report filenames
and hashes against the corresponding probe records:

~~~powershell
python tools/ff-gpu/host-inventory/verify_capture_manifest.py ff-gpu-captures/$sessionId/capture-manifest.json
~~~

The command prints a JSON verification report and exits with code 0 when all
capture-directory files match, code 1 when an integrity or consistency check
fails, and code 2 when the manifest is malformed or unsafe to interpret.
Manifest artifact names must be simple filenames in the capture directory;
absolute paths, parent-directory traversal and symlink targets outside that
directory are rejected.

Probe executables and the optional QEMU log are external inputs, not copied into
the session directory. Supply their current paths to re-hash those bytes too:

~~~powershell
python tools/ff-gpu/host-inventory/verify_capture_manifest.py ff-gpu-captures/$sessionId/capture-manifest.json `
  --probe-executable dxgi=build/ff-gpu-adapter-probe/Release/ff-gpu-adapter-probe.exe `
  --probe-executable vulkan=build/ff-gpu-vulkan-probe/Release/ff-gpu-vulkan-probe.exe `
  --probe-executable wgl=build/ff-gpu-wgl-capability-probe/Release/ff-gpu-wgl-capability-probe.exe `
  --probe-executable display_topology=build/ff-gpu-display-topology-probe/Release/ff-gpu-display-topology-probe.exe `
  --emulator-log qemu-runtime.log
~~~

Unspecified external files are listed as not rechecked; this does not invalidate
verification of files stored in the capture directory. The verifier never
executes probes or modifies evidence. It does not authenticate publishers,
establish binary safety, identify the OpenGL render adapter or prove physical
display behavior. The manifest is not self-hashed or signed.

## Capture the source reports

Create one session label for the complete probe collection and reuse it for every probe command below:

~~~powershell
$captureSessionId = "ffgpu-$([guid]::NewGuid().ToString('N'))"
~~~

The session ID accepts 1-64 ASCII letters, digits, periods, underscores and hyphens, and must begin with a letter or digit.

Build and run the DXGI probe:

~~~powershell
cmake -S tools/ff-gpu/adapter-probe -B build/ff-gpu-adapter-probe -A x64
cmake --build build/ff-gpu-adapter-probe --config Release
.\build\ff-gpu-adapter-probe\Release\ff-gpu-adapter-probe.exe --json --capture-session-id $captureSessionId |
    Set-Content -Encoding utf8 dxgi-report.json
~~~

Build and run the Vulkan probe (requires vcpkg and the Vulkan setup described in the Vulkan probe README):

~~~powershell
cmake -S tools/ff-gpu/vulkan-probe -B build/ff-gpu-vulkan-probe -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/ff-gpu-vulkan-probe --config Release
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --json --capture-session-id $captureSessionId |
    Set-Content -Encoding utf8 vulkan-report.json
~~~

Build and run the WGL capability probe:

~~~powershell
cmake -S tools/ff-gpu/wgl-capability-probe -B build/ff-gpu-wgl-capability-probe -A x64
cmake --build build/ff-gpu-wgl-capability-probe --config Release
.\build\ff-gpu-wgl-capability-probe\Release\ff-gpu-wgl-capability-probe.exe --json --capture-session-id $captureSessionId |
    Set-Content -Encoding utf8 wgl-report.json
~~~

Every probe JSON report includes `capture_metadata.captured_at_utc` (UTC, millisecond precision, sampled immediately before the probe starts collecting data) and the supplied `capture_session_id`. The assembler publishes `probe_capture_consistency`, including whether IDs agree, which inputs are missing metadata, and the timestamp span. Legacy reports without this metadata remain accepted and are explicitly marked unknown. The session ID is an operator-supplied label, not a machine identity or proof that the hardware state stayed unchanged.


## Capture active Windows display topology (optional)

Build and run the Windows-only [display topology probe](../display-topology-probe/README.md):

~~~powershell
cmake -S tools/ff-gpu/display-topology-probe -B build/ff-gpu-display-topology-probe -A x64
cmake --build build/ff-gpu-display-topology-probe --config Release
.\\build\\ff-gpu-display-topology-probe\\Release\\ff-gpu-display-topology-probe.exe --json --capture-session-id $captureSessionId |
    Set-Content -Encoding utf8 display-topology-report.json
~~~

This captures active `QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)` source-to-target paths, source/target adapter LUIDs, source GDI names, monitor names/device paths, connector technology, target availability and the current reported refresh rate. Run it in the interactive Windows desktop session; the API may fail from a remote/non-console session or when the display driver does not provide WDDM support. A monitor name may be empty when Windows cannot provide friendly-name data.

## Capture the emulator's main WGL HDC association (optional)

Before starting QEMU, set the same operator-supplied session label used
for the standalone probes:

~~~powershell
$env:FF_GPU_CAPTURE_SESSION_ID = $captureSessionId
~~~

Capture QEMU's combined stdout/stderr to `qemu-runtime.log` (for example, pipe
the normal invocation through PowerShell `Tee-Object`). Immediately before
querying the main compositor WGL context identity, QEMU emits one
`[FF-GPU] emulator capture metadata` record containing a UTC timestamp with
millisecond precision and the `FF_GPU_CAPTURE_SESSION_ID` environment value.
If the environment variable is unset, the timestamp is still recorded and
the session ID is null; an invalid supplied value is marked invalid and is
rejected by the assembler. The startup diagnostics are written directly to
stdout and flushed; they do not depend on the inherited debug-only
`express_printf` macro. The log then contains exactly one main GL identity
result. When that query succeeds, it is followed by exactly one
`[FF-GPU] main WGL context HDC adapter association` line recording either a
successful D3DKMT adapter LUID/VidPn source ID mapping or an explicit mapping
failure. When the main GL identity query itself fails, QEMU emits an explicit
identity-unavailable line and intentionally does not attempt the HDC query.

Pass `--emulator-log qemu-runtime.log` when assembling. The assembler hashes
the original log, validates its runtime capture metadata when present, and
includes the emulator timestamp/session ID in `probe_capture_consistency`.
Older logs without the metadata remain accepted but are represented as a
missing input in the consistency check. The assembler also distinguishes a
successful identity query, a failed identity query (HDC mapping not attempted),
and a successful identity query whose HDC mapping was unavailable. Only a
successful HDC mapping is joined to DXGI by exact LUID and to active
QueryDisplayConfig source paths by the exact (source adapter LUID,
`VidPnSourceId`) pair. Capture DXGI and display topology during the same
Windows session for meaningful comparison.

The HDC association identifies the adapter/output associated with the main
WGL device context. It is not proof of the GPU executing OpenGL work on a
hybrid system; the report always keeps the emulator render-adapter LUID null.

The assembler also cross-checks the successfully mapped HDC source-path
indices against the active path indices resolved for the QEMU window monitor
from the same display-topology report. It reports whether the two evidence
sets share a path, point to different active paths, or one side is unavailable.
This is a presentation-path consistency check only; it does not identify the
GPU executing OpenGL work or prove a physical MUX route.

The log input is optional, and earlier reports remain buildable without it. Its raw bytes remain SHA-256 hashed. When supplied, a legacy log without the metadata is included as a missing input so the aggregate cannot overstate same-session provenance.


## Assemble

Run from the repository root:

~~~powershell
python tools/ff-gpu/host-inventory/assemble_host_report.py --dxgi dxgi-report.json --vulkan vulkan-report.json --wgl wgl-report.json --display-topology display-topology-report.json --emulator-log qemu-runtime.log --output ff-gpu-host-inventory.json
~~~

The report records SHA-256 hashes and source filenames for each input, UTC assembly time, full DXGI/Vulkan device records, exact LUID correlations, all unmatched/ambiguous/conflicting records, WGL context identity/capability state, and DXGI attached-output counts.

## Interpretation

- DXGI/Vulkan correlation is accepted only on a unique exact adapter LUID plus matching vendor/device IDs. The assembler invokes the existing matcher; no display name, vendor-only or enumeration-index fallback is introduced.
- dxgi_output_inventory is only an inventory of DXGI output attachment counts. It is not a mapping of the emulator HWND to the monitor or presentation adapter.
- The GL vendor/renderer strings stay attached to the default WGL context and are not joined to a DXGI adapter by name. Its render-adapter LUID remains null.
- The emulator's main WGL context identity is a separate input from the standalone default-WGL capability probe. Its HDC-associated adapter LUID is joined to DXGI and, when supplied, to active display source paths by exact adapter LUID plus source ID. This DC association must not be relabelled as the GL render adapter.
- An unavailable WGL extension string preserves affinity capability as JSON null (unknown); it is not converted to false.
- The report always leaves emulator_render_adapter_luid and emulator_presentation_adapter_luid null. An exact DXGI/Vulkan match proves API identity correlation only, not QEMU renderer selection, rendering or presentation.

## Tests

~~~powershell
python -m unittest discover -s tools/ff-gpu/host-inventory/tests -v
~~~


When `--display-topology` is supplied, the assembler validates the active path records and joins both source and target adapter LUIDs to DXGI records using exact normalized LUIDs only. Duplicate DXGI LUIDs are marked ambiguous; unmatched values remain unresolved. This describes Windows' active desktop topology, not the actual adapter used to render or present a particular QEMU window. The report therefore continues to leave emulator render/presentation LUIDs unset.


The expanded Windows host-inventory workflow passed in [run 47268225355](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268225355): 17 host-inventory tests, 9 matcher tests, 16 readiness tests and 48 Vulkan validation tests. The 17 host-inventory tests include exact LUID display-path joins, unmatched targets, duplicate-LUID ambiguity, malformed paths, optional-input compatibility and CLI input hashing.


## Capture the display path associated with a particular window

The native topology probe accepts optional `--pid PID` or `--hwnd HWND` arguments. PID mode chooses the largest visible unowned top-level window in that process; explicit HWND mode targets one exact window. It uses `MonitorFromWindow` and `GetMonitorInfoW` to resolve the selected monitor's GDI device name, then maps that name to active QueryDisplayConfig source paths.

When a window context is present, the assembler validates the matched path indices and source GDI names, then includes `windows_display_topology.window_context.matched_active_paths` with exact-LUID DXGI joins. This identifies the Windows monitor/source path associated with window placement; it does not identify the GPU rendering the window.


The per-window display-path feature passed the expanded Windows Python workflow in [run 47284325254](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325254): compileall, 22 host-inventory tests, 9 matcher tests, 16 readiness tests and 48 Vulkan validation tests. The 22 inventory tests include five window-context validation cases.

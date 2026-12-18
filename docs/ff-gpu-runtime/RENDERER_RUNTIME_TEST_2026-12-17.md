# Android x86_64 Renderer Runtime Test: 17 December 2026

## Result

The V2 EGL resource-lifetime and sync patch built and launched successfully, and
this run no longer logged missing GBuffer lookups or missing EGL sync handles.
The Android UI was still visually incomplete: text was not rendered and several
surfaces appeared as solid white or grey rectangles. Seven GBuffer writer-release
waits timed out. This is a partial improvement, not a rendering pass.

## Test environment

- Host: Windows, launched from the MSYS2 UCRT64 environment.
- QEMU source version: `5.0.50 (-dirty)`.
- Accelerator: WHPX; QEMU logged `Windows Hypervisor Platform accelerator is operational`.
- Host OpenGL vendor: `ATI Technologies Inc.`.
- Host OpenGL renderer: `AMD Radeon (TM) Graphics`.
- Host OpenGL version: `4.6.0 Compatibility Profile Context 23.19.23.12.250714`.
- Exposed guest-facing GL string: OpenGL ES 3.1.
- WGL startup capability report: `startup_ready=1`.
- Guest media: local Trinity Android x86_64 `hda.img` plus `android_x86_64.iso`.
- QEMU configuration: 4 GiB RAM, 4 vCPUs, SDL display, `direct-express-pci`,
  USB keyboard/tablet, host ADB TCP forwarding on loopback port 5555 and `-snapshot`.
- Runtime log capture: `captured_at_utc=2026-12-17T18:23:05.636Z`.

The guest image's checksum, Android fingerprint, release and API level were not
captured in this manual renderer run. This run did not execute the repository's
manifest-driven guest smoke harness or verify ADB properties.

## Build and launch result

The V2 patch applied successfully with `git apply --check` and `git apply` on
the developer's local checkout. The MSYS2 UCRT64 `make -j4` build completed
with `BUILD_EXIT=0`. Compiler warnings remained, including inherited EGL macro
redefinitions, pointer signedness warnings and a printf-format warning in
`offscreen_render_thread.c`; no fatal compile or link error was reported.

QEMU launched with `-L ./pc-bios`, initialized WHPX and completed a normal
shutdown with `QEMU_EXIT=0`.

## Runtime log observations

| Diagnostic | Observed count/result | Interpretation |
|---|---:|---|
| `error! glBindEGLImage: missing gbuffer` | 0 | No missing-GBuffer bind error was logged in this run. |
| `SYNC_MISSING` | 0 | No missing EGL sync mapping was logged in this run. |
| `SYNC_CREATE` | Present | Guest sync handles 1 through 12 were created and mapped in the logged process scopes. |
| `EGL_CREATE_SYNC_DISPATCH` | Present | EGL create-sync requests reached the dispatch path. |
| `IMAGE_BIND_RECOVER` | 0 | The recovery marker was not emitted; this run does not demonstrate that the fallback path executed. |
| `waiting gbuffer(release writing) out of time 12` | 7 | Seven writer-release waits exceeded the logged 12 ms interval. |

The writer timeout is emitted from the `d_glBindEGLImage()` path after waiting on
`gbuffer->writing_ok_event`. The observed log establishes that the wait timed
out; it does not by itself prove that this timeout is the sole cause of missing
text or blank surfaces. The code path should be inspected to determine whether
the producer clears `is_writing` and signals the event on every completion path,
and whether the consumer holds a lock needed by the producer while waiting.

## Visual result

The captured QEMU screenshot showed partially rendered Android UI elements:

- Some icons and graphical controls were visible.
- Text labels and other text content were absent.
- Several interface regions appeared as white surfaces.
- Several background/content areas appeared as grey rectangular placeholders.

Therefore, a zero count for the two missing-resource diagnostics must not be
interpreted as correct rendering. The screenshot and log still show a functional
rendering defect.

## Current interpretation

The V2 run is better than the preceding trace in two specific respects: no
missing GBuffer bind errors and no missing EGL sync lookups were recorded, while
EGL sync creation is now visible in the trace. The remaining writer-release
timeouts are the next concrete synchronization lead. They are correlated with
the same run as the visual defect, but causality has not yet been demonstrated.

Do not increase the timeout as a substitute for fixing the producer/consumer
protocol. Do not claim that text rendering, texture sampling, framebuffer
composition, physical GPU selection or application compatibility is fixed.

## Next investigation

1. Trace every transition of `Graphic_Buffer.is_writing`, including the producer
   start and all success, error and cancellation release paths.
2. Verify that the `writing_ok_event` is reset before a write and signaled after
   every transition back to `is_writing == 0`.
3. Check lock ordering around `gbuffer->is_lock`, the event wait in
   `d_glBindEGLImage()` and the producer's completion path. In particular,
   determine whether the consumer waits while holding a lock the producer needs.
4. Keep the GBuffer lifetime protection intact while correcting the writer
   notification protocol. Avoid replacing the timed wait with an unbounded wait
   until shutdown and cancellation behavior are proven safe.
5. Re-run the same guest and capture the same counters and screenshot. If writer
   timeouts disappear but text/white surfaces remain, continue with texture
   upload, sampling, font atlas and framebuffer composition diagnostics.

## Reproduction command

Run from the repository root in MSYS2 UCRT64:

```bash
log=/c/Android/Guests/Trinity-official/threading-fix-v2-test.txt
set -o pipefail

./x86_64-softmmu/qemu-system-x86_64.exe \
    -L ./pc-bios \
    -accel whpx \
    -cpu android64 \
    -m 4096 \
    -smp 4 \
    -machine usb=on \
    -device usb-kbd \
    -device usb-tablet \
    -boot menu=on \
    -soundhw hda \
    -net nic \
    -net user,hostfwd=tcp:127.0.0.1:5555-:5555 \
    -device direct-express-pci \
    -display sdl \
    -hda /c/Android/Guests/Trinity-official/hda.img \
    -cdrom /c/Android/Guests/Trinity-official/android_x86_64.iso \
    -snapshot 2>&1 | tee "$log"

qemu_status=${PIPESTATUS[0]}
echo "QEMU_EXIT=$qemu_status"
```

After normal shutdown, collect:

```bash
grep -cF "error! glBindEGLImage: missing gbuffer" "$log"
grep -cF "SYNC_MISSING" "$log"
grep -cF "waiting gbuffer(release writing) out of time 12" "$log"
grep -nE "SYNC_CREATE|EGL_CREATE_SYNC_DISPATCH|IMAGE_BIND_RECOVER" "$log" | tail -100
```


## Writer protocol investigation and V3 candidate

The V2 runtime log recorded seven `waiting gbuffer(release writing) out of time
12` messages, zero `SYNC_MISSING`, and zero `glBindEGLImage: missing gbuffer`
messages. EGL sync creation was logged for guest handles 1 through 12. The
screenshot still showed absent text and multiple white/grey blank surfaces.

Source inspection found that the writer state was a plain integer paired with
an auto-reset Win32 event. `gl3_decode_invoke()` started writes and reset the
event; QueueBuffer and the old-surface MakeCurrent path signaled completion.
The reader waited while holding `gbuffer->is_lock`, whereas QueueBuffer needed
the same lock during global-map lookup before it could reach writer completion.
The reader also continued binding after its 12 ms wait timed out. This is a
concrete lock-order defect and a plausible explanation for the timeouts, though
it does not by itself explain every missing visual element.

The current V3 candidate changes the protocol as follows:

- Replace the Win32 event with a per-GBuffer `GMutex` and `GCond`.
- Release `gbuffer->is_lock` while a consumer waits for writer completion.
- Use `active_bind_refs` to defer global GBuffer destruction while the reader,
  writer, or QueueBuffer handoff has temporarily released the lifetime lock.
- Serialize writer starts across render-context owners. A new owner waits up to
  one second for the active writer to end its interval.
- If writer-start waiting expires, do not dispatch that incoming GL call. If
  the image-reader wait expires, do not bind a possibly changing texture.

The patch passes `git apply --check` against the V2 source snapshot. It has not
been compiled with the Windows toolchain or tested in QEMU/Android. The source
changes are a candidate, not a verified fix.

### V3 validation procedure

After applying the patch, build with `make -j4` in MSYS2 UCRT64 and run the same
Trinity Android guest. Record the build and QEMU exit codes. Inspect
`GBUFFER_WRITE_BEGIN`, `GBUFFER_WRITE_END`,
`GBUFFER_WRITE_BEGIN_WAIT_FAILED`, and `GBUFFER_WRITE_WAIT_FAILED`; match begin
and end events by GBuffer ID and owner. Also confirm that `SYNC_MISSING` and
`glBindEGLImage: missing gbuffer` remain zero. Finally check Quick Settings
labels, application text, icons and the previously blank white/grey surfaces.
A successful compile or clean resource counters alone do not constitute
Android compatibility.

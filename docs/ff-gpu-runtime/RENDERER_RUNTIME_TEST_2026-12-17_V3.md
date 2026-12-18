# FF-GPU Runtime V3 Android Runtime Test

**Test date:** 2026-12-17  
**Runtime log:** `threading-fix-v3-test.txt`  
**Guest:** Android x86_64 Trinity  
**Result:** Android boots and remains interactive, but UI rendering is still incomplete.

## Observed screen output

The supplied screenshots show that the wallpaper/background, status and navigation bars, and some controls render. Several other surfaces remain incorrect:

- Home-screen shortcuts appear as solid white rectangles.
- Quick Settings and notification content areas are largely blank or white.
- Text labels and other UI content are missing.
- The app/test screen shows some recognizable icons, but multiple icon bodies are rendered as plain white squares.

This is broader than a text-only or font-atlas failure. It affects multiple UI image/content surfaces. The screenshots do not, by themselves, identify the responsible GL operation.

## Runtime and trace observations

- The QEMU process reported `QEMU_EXIT=0`, indicating a normal process exit. This does not establish graphics correctness.
- The post-run shell output contained no matches for `GBUFFER_WRITE_BEGIN_WAIT_FAILED` or `GBUFFER_WRITE_WAIT_FAILED`.
- The post-run resource-error search returned no matches for `SYNC_MISSING`, `missing gbuffer`, or `waiting gbuffer`.
- The shell summary reported 10,064 `GBUFFER_WRITE_BEGIN` matches and 10,206 `GBUFFER_WRITE_END` matches. The latter command used the substring `GBUFFER_WRITE_END`, which also matches `GBUFFER_WRITE_END_IGNORED`; these two totals are therefore not a valid begin/end balance.
- The uploaded text capture does not reproduce those aggregate totals when counted independently. Its embedded trace excerpt contains 3,139 `GBUFFER_WRITE_BEGIN` lines, 3,122 `GBUFFER_WRITE_END id=` lines, and 79 `GBUFFER_WRITE_END_IGNORED` lines. Treat writer-pair totals as unverified until the exact live log is recounted with separate patterns.

## Assessment

V3 builds and boots, and the captured post-run searches show no reported writer-wait failures or missing GBuffer/sync diagnostics. However, the screenshots confirm that the user-visible rendering defect remains.

The current evidence does **not** prove that the writer protocol is fully correct, nor does it identify a definitive root cause for the white/blank surfaces. Avoid another broad writer-lock change based only on this run. The next investigation should focus on the texture/image path: guest texture uploads and updates, EGLImage import/binding, texture format and sampling state, and shader compile/link or sampling failures. Add narrow diagnostics and GL error checks around those operations before changing synchronization again.

## Exact follow-up counters

Run these in the MSYS2 UCRT64 shell after the test:

```bash
log=/c/Android/Guests/Trinity-official/threading-fix-v3-test.txt

printf 'BEGIN: '
grep -c 'GBUFFER_WRITE_BEGIN ' "$log"

printf 'END (real): '
grep -c 'GBUFFER_WRITE_END id=' "$log"

printf 'END_IGNORED: '
grep -c 'GBUFFER_WRITE_END_IGNORED ' "$log"

printf 'WRITER FAILURES: '
grep -cE 'GBUFFER_WRITE_BEGIN_WAIT_FAILED|GBUFFER_WRITE_WAIT_FAILED' "$log"

printf 'RESOURCE ERRORS: '
grep -cE 'SYNC_MISSING|missing gbuffer|waiting gbuffer' "$log"
```

The `END (real)` and `END_IGNORED` counts are deliberately separate so that ignored make-current transitions are not mistaken for completed writer handoffs.

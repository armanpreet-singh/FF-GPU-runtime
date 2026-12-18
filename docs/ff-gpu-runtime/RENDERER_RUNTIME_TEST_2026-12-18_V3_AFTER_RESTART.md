# Renderer Runtime Test: V3 After Windows Restart

**Test date:** 2026-12-18
**Runtime log:** `threading-fix-v3-after-restart.txt`
**Guest:** Android x86_64 Trinity
**Host:** Windows, AMD Radeon host OpenGL 4.6

## Result

The guest runtime completed and QEMU shut down normally with `QEMU_EXIT=0`. The captured log contained 10,628 lines.

| Diagnostic | Result |
|---|---:|
| `GBUFFER_WRITE_BEGIN` | 4,979 |
| Real `GBUFFER_WRITE_END id=` | 4,965 |
| `GBUFFER_WRITE_END_IGNORED` | 111 |
| Writer wait failures | 0 |
| Resource lookup/sync error search | 0 |
| Selected texture/shader/framebuffer error search | 0 |

There were 14 more writer-begin events than real writer-end events in the aggregate counts. Ignored end transitions are not counted as completions. This aggregate difference does not establish whether writers were still active at shutdown or a completion path was missed. The next lifecycle check should pair events by `(id, buffer)` and inspect remaining active writers at shutdown.

The zero error-search counts mean only that the selected message patterns were not found in this log. They do not prove texture upload, EGLImage import, shader execution, or rendering correctness. `QEMU_EXIT=0` confirms normal process shutdown, not successful graphics output.

No new screenshot accompanied this second-run log. Therefore, the previous visual assessment remains the latest supplied visual evidence: Android boots and remains usable, but missing labels and white/grey UI surfaces remain unresolved.

## Next investigation

1. Correlate writer begin/end transitions by both GBuffer ID and buffer pointer, including ignored-end events.
2. Add targeted runtime tracing for texture uploads and EGLImage binding/import paths.
3. Capture a screenshot from this exact run before deciding whether the visual result changed.
4. Do not treat a clean selected error search or normal QEMU exit as a graphics pass.

## 0. Current checkpoint: Chunk 159 next (2026-12-09)

- Verified main baseline: `07da029b42342e8aadb46e368c87f4b9a7a1639c`, Chunk 158 merged through [PR #112](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/112).
- Chunk 158 exact-head Express host-contract [48325244636](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244636), MergeGuard [48325245005](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325245005) and full Windows Trinity/QEMU [48325244697](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244697) passed. Merge-push Express host-contract [48326988120](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988120) and merge-push full Windows Trinity/QEMU [48326988089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988089) both passed.
- Chunk 158 hardened `FUNID_glLoadMatrixxOES` (330) and `FUNID_glMultMatrixxOES` (332) with exact 64-byte bounded guest payload materialization, aligned stack matrices and C99 layout tests. PR #112 is merged.
- Next candidate: Chunk 159, `FUNID_glAlphaFuncxOES` (fixed 8-byte `GLenum func + GLfixed ref` record). The handler at the verified main source still uses raw guest-pointer casts and whole-descriptor fallback allocation. Confirm exact generated function ID/parameter constants and source before editing.
- Preserve function ID, parameter count guard, field order, signed fixed-point bit pattern, existing `glAlphaFuncxOES` dispatch and transport layout. Reuse existing bounded helper and fixed-width decoder where they are semantically exact. Add C99 tests for unaligned input, exact extent, descriptor tail, truncation, null payload, field order and bit preservation.
- Update the chunk plan, protocol map, host-contract coverage inventory, roadmap, status and this handoff.
- Do not assume Android guest producer ABI compatibility from host-only tests. Physical GPU rendering, Android runtime and target-application compatibility remain unverified.

## Historical checkpoint — Chunk 158 (2026-12-09)

- PR [#112](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/112) merged at `07da029b42342e8aadb46e368c87f4b9a7a1639c`.
- It hardened the unprefixed 64-byte fixed-point matrix payloads for `FUNID_glLoadMatrixxOES` (330) and `FUNID_glMultMatrixxOES` (332).
- Branch-push Express host-contract [48325227938](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325227938), exact-head PR Express host-contract [48325244636](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244636), MergeGuard [48325245005](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325245005) and full Windows Trinity/QEMU [48325244697](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244697) passed.
- Merge-push Express host-contract [48326988120](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988120) and full Windows Trinity/QEMU [48326988089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988089) passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or application compatibility.


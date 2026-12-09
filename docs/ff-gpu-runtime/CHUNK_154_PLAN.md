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
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass exact-head PR Express host-contract CI, MergeGuard and full
  Windows Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

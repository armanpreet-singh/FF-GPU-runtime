## Bounded fixed-point light model vector payload (Chunk 153)

- [x] Replace raw guest-pointer casts and whole-descriptor fallback allocation
  in `FUNID_glLightModelxvOES` (function ID 328).
- [x] Reuse the bounded single-`GLenum` vector materializer and the existing
  `gl_pname_size(pname)` value-count rule.
- [x] Copy the complete signed `GLfixed` vector into aligned host storage
  before the existing `glLightModelxvOES` dispatch.
- [x] Preserve function ID, pname/value ordering, parameter guard and
  transport layout.
- [x] Add C99 coverage for unaligned payloads, signed fixed-point values,
  descriptor tails, truncation, null input, overflow and scalar/vector pnames.
- [x] Update graphics protocol map and host-contract coverage inventory.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass exact-head PR Express host-contract CI, MergeGuard and full
  Windows Trinity/QEMU CI.
- [ ] Pass merge-push Express host-contract and full Windows Trinity/QEMU CI.

No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.

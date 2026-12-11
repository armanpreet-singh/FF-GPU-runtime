# Chunk 216 — bounded glMapBufferRange write input

## Verified baseline

Chunk 215 merged through PR #169 at
`1b60346943a774f1ff713794171d160d12ce11c4`. Its exact-head Express
host-contract, MergeGuard and Windows Trinity/QEMU PR workflows passed.
Post-merge Express host-contract passed; the post-merge Windows Trinity/QEMU
workflow was still running at the start of this chunk.

## Target

- Function: `FUNID_glMapBufferRange_write`
- Function ID: `116`
- Existing parameter guard: `PARA_NUM_MIN_glMapBufferRange_write`
- Existing dispatch: `d_glMapBufferRange_write`
- Header size: 24 bytes
- Host-observed field layout:
  - byte 0..3: 32-bit `GLenum target`
  - byte 4..11: signed 64-bit `GLintptr offset`
  - byte 12..19: signed 64-bit `GLsizeiptr length`
  - byte 20..23: 32-bit `GLbitfield access`

The legacy handler performed unaligned typed-pointer reads for the
64-bit fields and used a descriptor-sized fallback allocation/copy.

## Implementation

- Add a standalone C99 decoder using `memcpy` for all four fields.
- Preserve signed 64-bit offset/length and all 32 access bits.
- Reject null/truncated payloads and missing outputs; clear supplied
  outputs on failure and ignore trailing descriptor capacity.
- Add a typed runtime wrapper that materializes exactly 24 bytes through
  `glv3_get_guest_payload` and validates host GL field widths.
- Replace the legacy handler reads without changing function ID, parameter
  guard or GL dispatch.
- Register production object and standalone CTest executable.
- Update protocol-contract documentation, development handoff, status,
  roadmap and graphics protocol map.

## Contract coverage

Unaligned exact 24-byte input, field order, signed offset/length,
`INT64_MIN`/`INT64_MAX`, access-bit preservation, trailing capacity,
truncation, null input, output clearing and each missing output pointer.

## Validation status

- [x] Inspect merged Chunk 215 baseline and legacy handler.
- [x] Add alignment-safe C99 decoder and regression tests.
- [x] Integrate bounded runtime materialization and preserve dispatch.
- [x] Register production object and standalone CTest target.
- [x] Update project documentation.
- [ ] Branch-push Express host-contract CI.
- [ ] Exact-head Express host-contract CI and MergeGuard.
- [ ] Full Windows Trinity/QEMU CI.
- [ ] Merge and post-merge Express/Windows validation.

The proprietary Android guest producer ABI remains unverified. Host-side
contract/build tests do not establish Android runtime compatibility,
physical GPU rendering, display routing or application compatibility.

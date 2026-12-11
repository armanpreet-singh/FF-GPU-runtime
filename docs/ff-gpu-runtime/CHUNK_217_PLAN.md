# Chunk 217 — bounded glBufferData input

## Verified baseline

Chunk 216 merged through PR #170 at
`0f6f5ade31738be5901152ddd7f45f779a35925e`. Its exact-head Express
host-contract, MergeGuard and Windows Trinity/QEMU PR workflows passed.
Post-merge Express host-contract passed; post-merge Windows Trinity/QEMU
was still running at the start of this chunk.

## Target

- Function: `FUNID_glBufferData_custom`
- Function ID: `371`
- Existing parameter guard: `PARA_NUM_MIN_glBufferData_custom`
- Existing dispatch: `d_glBufferData_custom`
- Header size: 16 bytes
- Host-observed field layout:
  - byte 0..3: 32-bit `GLenum target`
  - byte 4..11: signed 64-bit `GLsizeiptr size`
  - byte 12..15: 32-bit `GLenum usage`
- The separate data argument remains `all_para[1].data`.

The legacy handler used direct typed-pointer reads and, when the
descriptor was not directly accessible, allocated and copied the entire
descriptor even though only the fixed 16-byte header was needed.

## Implementation

- Add a standalone C99 decoder using `memcpy` for target, signed size and
  usage.
- Preserve the signed 64-bit size representation.
- Reject null/truncated payloads and missing outputs; clear supplied
  outputs on failure and ignore trailing descriptor capacity.
- Add a typed runtime wrapper that materializes exactly 16 bytes through
  `glv3_get_guest_payload` and validates host GL field widths.
- Replace the legacy handler reads without changing function ID, parameter
  guard, separate data parameter or GL dispatch.
- Register production object and standalone CTest executable.
- Update protocol-contract documentation, development handoff, status,
  roadmap and graphics protocol map.

## Contract coverage

Unaligned exact 16-byte input, field order, signed size values including
`INT64_MIN`/`INT64_MAX`, trailing capacity, truncation, null input,
output clearing and each missing output pointer.

## Validation status

- [x] Inspect merged Chunk 216 baseline and legacy handler.
- [x] Add alignment-safe C99 decoder and regression tests.
- [x] Integrate bounded runtime materialization and preserve dispatch.
- [x] Register production object and standalone CTest target.
- [ ] Update all project continuation documentation.
- [ ] Pass branch-push Express host-contract CI.
- [ ] Pass exact-head Express host-contract CI and MergeGuard.
- [ ] Pass full Windows Trinity/QEMU CI.
- [ ] Merge and pass post-merge Express/Windows validation.

The proprietary Android guest producer ABI remains unverified. Host-side
contract/build tests do not establish Android runtime compatibility,
physical GPU rendering, display routing or application compatibility.

# Chunk 215 — bounded glUnmapBuffer input

## Verified baseline

Chunk 214 is merged into main at `ae592673d2708879625397ed547f5d9943a046ae`.
The target remains in the same bounded guest-payload hardening series as
Chunk 214. No open PRs or issues were present at the start of this chunk.

## Target

- Function: `FUNID_glUnmapBuffer_special`
- Function ID: `117`
- Existing parameter guard: `PARA_NUM_MIN_glUnmapBuffer_special`
- Existing dispatch: `d_glUnmapBuffer_special`
- Host-observed fixed header: 4 bytes
- Host-observed field: one 32-bit `GLenum target`

The legacy handler used `get_direct_ptr`, copied the full descriptor into
the global temporary allocation fallback, and read the target through a
typed pointer. The read did not need descriptor-tail bytes and could be
unaligned.

## Implementation

- Add a standalone C99 decoder using `memcpy` for the fixed 32-bit target.
- Reject null input, truncated payloads and missing output pointers.
- Clear the output when decoding fails; ignore trailing descriptor capacity.
- Add a typed runtime wrapper that materializes exactly four bytes through
  `glv3_get_guest_payload` and checks host `GLenum` width.
- Replace the legacy handler reads without changing function ID, parameter
  guard or OpenGL dispatch.
- Register the production object and standalone CTest executable.
- Update protocol-contract documentation, development handoff, status,
  roadmap and graphics protocol map.

## Contract coverage

Unaligned input, exact four-byte sizing, target value preservation, ignored
trailing capacity, truncated input, null input, output clearing and missing
output pointer.

## Validation status

- [x] Inspect main baseline and legacy handler.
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

# Chunk 214 — bounded glFlushMappedBufferRange input

## Verified baseline

Chunk 213 merged into `main` at
`0ecb2f1a687da1385ee5280fd91c03e2d5e510fc`. Its PR-head Express contract
and Windows Trinity/QEMU workflows passed. Post-merge Express contracts
passed; post-merge Windows Trinity/QEMU was still running when this chunk
started.

## Target

- Function: `FUNID_glFlushMappedBufferRange_special`
- Function ID: `370`
- Existing parameter guard: `PARA_NUM_MIN_glFlushMappedBufferRange_special`
- Existing dispatch: `d_glFlushMappedBufferRange_special`
- Header size: 20 bytes
- Host-observed field layout:
  - byte 0..3: 32-bit `GLenum target`
  - byte 4..11: signed 64-bit `GLintptr offset`
  - byte 12..19: signed 64-bit `GLsizeiptr length`
- The independent data payload remains in `all_para[1].data`.

The legacy handler checked for 20 bytes, then directly dereferenced
`GLenum *`, `GLintptr *` and `GLsizeiptr *` at offsets 0, 4 and 12.
The latter two reads may be unaligned. Its fallback materialization also
used a global temporary pointer and an unbounded descriptor copy.

## Implementation

- Add a standalone C99 payload-layout decoder. It must use `memcpy`,
  preserve signed 64-bit values, clear any supplied outputs on failure,
  reject null/missing outputs and truncated payloads, and ignore trailing
  descriptor bytes.
- Add a runtime wrapper that validates the expected 32-bit target and
  64-bit host `GLintptr`/`GLsizeiptr` widths, materializes exactly the
  fixed 20-byte header with `glv3_get_guest_payload`, then converts the
  decoded values to GL types.
- Replace the raw handler reads without changing the function ID,
  parameter-count guard, data parameter, GL dispatch or transport.
- Register the decoder object in `hw/express-gpu/Makefile.objs`.
- Add an isolated C99 test executable and register it with CTest.
- Update the development handoff, status, roadmap and protocol map.

## Contract coverage

Unaligned input, exact 20-byte sizing, target/offset/length order, signed
negative values, `INT64_MIN`/`INT64_MAX`, trailing descriptor capacity,
truncation, null input, output clearing and each missing output pointer.

## Validation status

- [x] Target and host-observed header inspected.
- [x] C99 decoder and contract tests added.
- [x] Runtime wrapper and handler integration added.
- [x] Production Makefile object and CTest target registered.
- [x] Roadmap, status, handoff and protocol map updated.
- [ ] Branch-push Express host-contract CI.
- [ ] Exact-head Express host-contract CI and MergeGuard.
- [ ] Full Windows Trinity/QEMU CI.
- [ ] Merge and post-merge Express/Windows validation.

The proprietary Android guest producer ABI and physical GPU/display behavior
remain unverified.

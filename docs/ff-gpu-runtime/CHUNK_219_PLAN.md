# Chunk 219: bounded glCompressedTexImage2D input

## Verified baseline

- Main baseline: Chunk 218 merge commit
  `0a72cccc96037ac636e28e4fa59a547e6a5b7d02`, merged through
  [PR #172](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/172).
- Chunk 218 exact-head host-contract, MergeGuard and full Windows
  Trinity/QEMU workflows all passed. Post-merge Express host-contract
  run [48849068530](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48849068530)
  passed; post-merge Windows Trinity/QEMU run
  [48849068601](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48849068601)
  was still running when this plan was written.

## Target and inspected host layout

- Target: `FUNID_glCompressedTexImage2D_without_bound`, function ID 373.
- Parameter guard: `PARA_NUM_MIN_glCompressedTexImage2D_without_bound` (2).
- The inspected host handler reads a fixed 28-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 32-bit `GLint level`
  3. 32-bit `GLenum internalformat`
  4. signed 32-bit `GLsizei width`
  5. signed 32-bit `GLsizei height`
  6. signed 32-bit `GLint border`
  7. signed 32-bit `GLsizei imageSize`
- Compressed image bytes remain a separate second parameter at
  `all_para[1].data`.
- Existing host dispatch:
  `d_glCompressedTexImage2D_without_bound(opengl_context, target, level,
  internalformat, width, height, border, imageSize, data)`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all seven fields.
- Reject null/truncated payloads and missing output pointers; clear any
  supplied outputs on failure and ignore descriptor-tail capacity.
- Add a typed runtime wrapper that checks the host GL field widths and
  materializes exactly 28 bytes through `glv3_get_guest_payload`.
- Replace direct typed-pointer reads and descriptor-sized fallback allocation
  in the legacy handler.
- Preserve function ID, parameter-count guard, field order, separate data
  parameter, dispatch and transport.
- Register the production decoder and standalone CTest executable.
- Update the protocol-contract test inventory, status, roadmap and handoff.

## Regression coverage

- Unaligned exact-size input and field ordering.
- All signed fields retain their full 32-bit representations, including
  `INT32_MIN` and `INT32_MAX`; enum fields preserve high-bit patterns.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointers for each decoded field.

## Compatibility boundary

This validates the inspected host-side byte layout only. It does not prove
the proprietary Android guest producer ABI, guest descriptor conventions,
Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

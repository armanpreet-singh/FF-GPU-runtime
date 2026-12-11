# Chunk 222: bounded glCompressedTexSubImage3D input

## Verified baseline

- Main baseline: Chunk 221 merge commit
  `0746d50dd47cc80a4b3fcf875b83a819a74afea5`, merged through
  [PR #175](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/175).
- Chunk 221 exact-head host-contract, MergeGuard and full Windows
  Trinity/QEMU workflows passed. Post-merge Express host-contract
  [48861408870](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408870)
  passed; post-merge Windows Trinity/QEMU
  [48861408769](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408769)
  was still running at this checkpoint.

## Target and inspected host layout

- Target: `FUNID_glCompressedTexSubImage3D_without_bound`, function ID 376.
- Parameter guard: `PARA_NUM_MIN_glCompressedTexSubImage3D_without_bound` (2).
- The inspected host handler reads a fixed 40-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 32-bit `GLint level`
  3. signed 32-bit `GLint xoffset`
  4. signed 32-bit `GLint yoffset`
  5. signed 32-bit `GLint zoffset`
  6. signed 32-bit `GLsizei width`
  7. signed 32-bit `GLsizei height`
  8. signed 32-bit `GLsizei depth`
  9. 32-bit `GLenum format`
  10. signed 32-bit `GLsizei imageSize`
- Compressed sub-image bytes remain a separate second parameter at
  `all_para[1].data`.
- Existing host dispatch:
  `d_glCompressedTexSubImage3D_without_bound(opengl_context, target, level,
  xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data)`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all ten fields.
- Reject null/truncated payloads and missing output pointers; clear any
  supplied outputs on failure and ignore descriptor-tail capacity.
- Add a typed runtime wrapper that checks host GL field widths and
  materializes exactly 40 bytes through `glv3_get_guest_payload`.
- Replace direct typed-pointer reads and descriptor-sized fallback allocation
  in the legacy handler.
- Preserve function ID, parameter-count guard, field order, separate data
  parameter, dispatch and transport.
- Register the production decoder and standalone CTest executable.
- Update the protocol-contract test inventory, status, roadmap and handoff.

## Regression coverage

- Unaligned exact-size input and field ordering.
- Signed 32-bit boundaries for level, offsets, dimensions and image size;
  enum high-bit patterns for target and format.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointers for each decoded field, including clearing of all
  remaining supplied outputs.

## Compatibility boundary

The implementation preserves the inspected host decoder's byte-level
expectations. It does not establish the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

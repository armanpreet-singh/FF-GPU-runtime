# Chunk 226: bounded glTexSubImage3D input

## Verified baseline

- Chunk 224 merged through
  [PR #178](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/178)
  at `cf2ae74c7c96295405f86788984a98ffe7b68a7b`.
- Chunk 225 was rebased onto that main checkpoint as
  `08bbb9b9d879e1a9a074c3b89b880cc8f027edb2`, with PR #179 open at the
  Chunk 226 start. Its exact-head Express host-contract and MergeGuard passed;
  full Windows Trinity/QEMU was still running.
- Work branch: `chunk-226-bounded-tex-sub-image-3d`, stacked on the Chunk 225
  rebased feature commit. Do not merge Chunk 226 until Chunk 225 merges.

## Target and inspected host layout

- Target: `FUNID_glTexSubImage3D_without_bound`, function ID 380.
- Parameter guard: `PARA_NUM_MIN_glTexSubImage3D_without_bound` (2).
- The inspected host dispatcher reads a fixed 44-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 32-bit `GLint level`
  3. signed 32-bit `GLint xoffset`
  4. signed 32-bit `GLint yoffset`
  5. signed 32-bit `GLint zoffset`
  6. signed 32-bit `GLsizei width`
  7. signed 32-bit `GLsizei height`
  8. signed 32-bit `GLsizei depth`
  9. 32-bit `GLenum format`
  10. 32-bit `GLenum type`
  11. signed 32-bit `GLint buf_len`
- Pixel bytes remain a separate second parameter at `all_para[1].data`.
- Existing dispatch:
  `d_glTexSubImage3D_without_bound(opengl_context, target, level, xoffset,
  yoffset, zoffset, width, height, depth, format, type, buf_len, pixels)`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all eleven fields.
- Reject null/truncated payloads and missing output pointers; clear every
  supplied output on failure and ignore descriptor-tail capacity.
- Add a typed runtime wrapper that checks host GL field widths and
  materializes exactly 44 bytes through `glv3_get_guest_payload`.
- Replace direct typed-pointer reads and descriptor-sized fallback allocation
  in the legacy handler.
- Preserve function ID, parameter-count guard, field order, separate pixel
  parameter, dispatch and transport.
- Register the production decoder and standalone CTest executable.
- Update workflow path filters, test inventory, status, roadmap, graphics
  protocol map and development handoff.

## Regression coverage

- Unaligned exact-size input and field ordering.
- Signed 32-bit boundaries for level, all offsets, dimensions and buffer
  length; enum high-bit patterns for target, format and type.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointers for each decoded field, including clearing of all
  remaining supplied outputs.

## Compatibility boundary

The implementation preserves the inspected host decoder's byte-level
expectations. It does not establish the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

# Chunk 225: bounded glTexSubImage2D input

## Verified baseline

- Chunk 223 merged through
  [PR #177](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/177)
  at `a9e9be04a5c71ed2fb8b2b84340dc7c720665cbc`.
- Chunk 224 implementation is on `chunk-224-bounded-tex-image-3d`,
  commit `b850afd77411a3dae82da0a26e264343df97a986`, with PR #178
  open when Chunk 225 work began. Its PR host-contract and MergeGuard
  passed; full Windows Trinity/QEMU was still running at the checkpoint.
- Work branch: `chunk-225-bounded-tex-sub-image-2d`, based on Chunk 224's
  feature commit. Do not merge Chunk 225 until Chunk 224 merges.

## Target and inspected host layout

- Target: `FUNID_glTexSubImage2D_without_bound`, function ID 379.
- Parameter guard: `PARA_NUM_MIN_glTexSubImage2D_without_bound` (2).
- The inspected host dispatcher reads a fixed 36-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 32-bit `GLint level`
  3. signed 32-bit `GLint xoffset`
  4. signed 32-bit `GLint yoffset`
  5. signed 32-bit `GLsizei width`
  6. signed 32-bit `GLsizei height`
  7. 32-bit `GLenum format`
  8. 32-bit `GLenum type`
  9. signed 32-bit `GLint buf_len`
- Pixel bytes remain a separate second parameter at `all_para[1].data`.
- Existing dispatch:
  `d_glTexSubImage2D_without_bound(opengl_context, target, level, xoffset,
  yoffset, width, height, format, type, buf_len, pixels)`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all nine fields.
- Reject null/truncated payloads and missing output pointers; clear every
  supplied output on failure and ignore descriptor-tail capacity.
- Add a typed runtime wrapper that checks host GL field widths and
  materializes exactly 36 bytes through `glv3_get_guest_payload`.
- Replace direct typed-pointer reads and descriptor-sized fallback allocation
  in the legacy handler.
- Preserve function ID, parameter-count guard, field order, separate pixel
  parameter, dispatch and transport.
- Register the production decoder and standalone CTest executable.
- Update workflow path filters, test inventory, status, roadmap, graphics
  protocol map and development handoff.

## Regression coverage

- Unaligned exact-size input and field ordering.
- Signed 32-bit boundaries for level, offsets, dimensions and buffer length;
  enum high-bit patterns for target, format and type.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointers for each decoded field, including clearing of all
  remaining supplied outputs.

## Compatibility boundary

The implementation preserves the inspected host decoder's byte-level
expectations. It does not establish the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

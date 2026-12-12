# Chunk 223: bounded glTexImage2D input

## Verified baseline

- Main baseline: Chunk 222 merge commit
  `5e76ca61d5a95f821aa64d933f8a8fa481706084`, merged through
  [PR #176](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/176).
- Post-merge Express host-contract [48864904989] and full Windows
  Trinity/QEMU [48864904878] both completed successfully.
- Work branch: `chunk-223-bounded-tex-image-2d`.

## Target and inspected host layout

- Target: `FUNID_glTexImage2D_without_bound`, function ID 377.
- Parameter guard: `PARA_NUM_MIN_glTexImage2D_without_bound` (2).
- The inspected host dispatcher reads a fixed 36-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 32-bit `GLint level`
  3. signed 32-bit `GLint internalformat`
  4. signed 32-bit `GLsizei width`
  5. signed 32-bit `GLsizei height`
  6. signed 32-bit `GLint border`
  7. 32-bit `GLenum format`
  8. 32-bit `GLenum type`
  9. signed 32-bit `GLint buf_len`
- Pixel bytes remain a separate second parameter at `all_para[1].data`.
- Existing host dispatch:
  `d_glTexImage2D_without_bound(opengl_context, target, level, internalformat,
  width, height, border, format, type, buf_len, pixels)`.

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
- Update the protocol-contract workflow path filters, test inventory, status,
  roadmap and development handoff.

## Regression coverage

- Unaligned exact-size input and field ordering.
- Signed 32-bit boundaries for level, internalformat, dimensions, border and
  buffer length; enum high-bit patterns for target, format and type.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointers for each decoded field, including clearing of all
  remaining supplied outputs.

## Compatibility boundary

The implementation preserves the inspected host decoder's byte-level
expectations. It does not establish the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

# Chunk 228: bounded glBindEGLImage input

## Verified baseline

- Latest merged main is Chunk 226 at
  `174d630b85d2ce524b9e547a281216dd6ad05ba1`, through PR #181.
- Chunk 227 branch is `chunk-227-bounded-gl-printf`, commit
  `57928420caaaf518ae49deaa187cded38997ad4f`, PR #182 open and retargeted
  to main. Pre-retarget push/PR host-contract and MergeGuard passed; checks
  need refreshing against the main base before merge.
- Work branch: `chunk-228-bounded-bind-egl-image`, stacked on the Chunk 227
  head. Do not merge Chunk 228 before Chunk 227 merges.

## Target and inspected host layout

- Target: `FUNID_glBindEGLImage`, function ID 382.
- Parameter guard: `PARA_NUM_MIN_glBindEGLImage` (1).
- The inspected host dispatcher reads exactly 28 bytes in this order:
  1. 32-bit `GLenum target`
  2. 64-bit `uint64_t image`
  3. 32-bit `GLuint texture`
  4. 32-bit `GLuint share_texture`
  5. 64-bit `EGLContext` token. The project header declares this as
     `void *`, and the legacy dispatcher consumes eight bytes.
- The record is a single input parameter. There is no separate data payload.
- Existing dispatch:
  `d_glBindEGLImage(r_context, target, image, texture, share_texture,
  share_ctx)`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all five fields.
- Reject null/truncated payloads and missing output pointers; clear each
  supplied output on failure and ignore descriptor-tail capacity.
- Add a typed runtime wrapper that checks the widths of `GLenum`,
  `GLuint`, `EGLContext` and `uintptr_t` against the inspected wire
  widths, then materializes exactly 28 bytes via
  `glv3_get_guest_payload`.
- Convert the decoded 64-bit context token through `uintptr_t` only after
  verifying the host pointer width is 64-bit.
- Preserve function ID, single-parameter guard, field ordering and existing
  `d_glBindEGLImage` dispatch.
- Register the production decoder, standalone C99 CTest executable and
  workflow header path filter.
- Update test inventory, development handoff, status, roadmap and graphics
  protocol map.

## Regression coverage

- Unaligned exact 28-byte input and field ordering.
- 32-bit and 64-bit high-bit/max-value preservation.
- Ignoring descriptor-tail capacity.
- Null and truncated input with output clearing.
- Missing output pointers for each of the five fields, including clearing
  every other supplied output.

## Compatibility boundary

The implementation preserves the inspected host decoder's byte-level
expectations and rejects unsupported host pointer widths instead of
silently mis-decoding the context token. It does not establish the
proprietary Android guest producer ABI, Android runtime behavior, physical
GPU rendering, display routing or target-application compatibility.

# Chunk 221: bounded glCompressedTexImage3D input

## Verified baseline

- Main baseline: Chunk 220 merge commit
  `d86754ec3359149fc9c4c0a0b4ad7d4ffe56d783`, merged through
  [PR #174](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/174).
- Chunk 220 exact-head host-contract, MergeGuard and full Windows
  Trinity/QEMU workflows passed. Post-merge Express host-contract
  [48856041920](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48856041920)
  and Windows Trinity/QEMU
  [48856041829](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48856041829)
  also passed.

## Target and inspected host layout

- Target: `FUNID_glCompressedTexImage3D_without_bound`, function ID 375.
- Parameter guard: `PARA_NUM_MIN_glCompressedTexImage3D_without_bound` (2).
- The inspected host handler reads a fixed 32-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 32-bit `GLint level`
  3. 32-bit `GLenum internalformat`
  4. signed 32-bit `GLsizei width`
  5. signed 32-bit `GLsizei height`
  6. signed 32-bit `GLsizei depth`
  7. signed 32-bit `GLint border`
  8. signed 32-bit `GLsizei imageSize`
- Compressed image bytes remain a separate second parameter at
  `all_para[1].data`.
- Existing host dispatch:
  `d_glCompressedTexImage3D_without_bound(opengl_context, target, level,
  internalformat, width, height, depth, border, imageSize, data)`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all eight fields.
- Reject null/truncated payloads and missing output pointers; clear any
  supplied outputs on failure and ignore descriptor-tail capacity.
- Add a typed runtime wrapper that checks host GL field widths and
  materializes exactly 32 bytes through `glv3_get_guest_payload`.
- Replace direct typed-pointer reads and descriptor-sized fallback allocation
  in the legacy handler.
- Preserve function ID, parameter-count guard, field order, separate data
  parameter, dispatch and transport.
- Register the production decoder and standalone CTest executable.
- Update the protocol-contract test inventory, status, roadmap and handoff.

## Regression coverage

- Unaligned exact-size input and field ordering.
- Signed 32-bit boundaries for level, dimensions, border and image size;
  enum high-bit patterns for target and internalformat.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointers for each decoded field, including clearing of all
  remaining supplied outputs.

## Compatibility boundary

The implementation preserves the inspected host decoder's byte-level
expectations. It does not establish the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

 
## Completion record

- PR [#175](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/175)
  merged at `0746d50dd47cc80a4b3fcf875b83a819a74afea5`.
- Exact-head Express host-contract
  [48859490559](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490559),
  MergeGuard
  [48859490443](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490443)
  and Windows Trinity/QEMU
  [48859490338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490338)
  passed.
- Post-merge Express host-contract
  [48861408870](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408870)
  passed. Post-merge Windows Trinity/QEMU
  [48861408769](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408769)
  remained in progress at the Chunk 222 checkpoint.

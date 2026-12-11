# Chunk 220: bounded glCompressedTexSubImage2D input

## Verified baseline

- Main baseline: Chunk 219 merge commit
  `6a6ba94856305372c762b502b686f1bfe313a646`, merged through
  [PR #173](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/173).
- Chunk 219 exact-head host-contract, MergeGuard and full Windows
  Trinity/QEMU workflows all passed. Post-merge Express host-contract
  run [48851559140](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48851559140)
  passed; post-merge Windows Trinity/QEMU run
  [48851558931](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48851558931)
  was still running when this plan was written.

## Target and inspected host layout

- Target: `FUNID_glCompressedTexSubImage2D_without_bound`, function ID 374.
- Parameter guard: `PARA_NUM_MIN_glCompressedTexSubImage2D_without_bound` (2).
- The inspected host handler reads a fixed 32-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 32-bit `GLint level`
  3. signed 32-bit `GLint xoffset`
  4. signed 32-bit `GLint yoffset`
  5. signed 32-bit `GLsizei width`
  6. signed 32-bit `GLsizei height`
  7. 32-bit `GLenum format`
  8. signed 32-bit `GLsizei imageSize`
- Compressed sub-image bytes remain a separate second parameter at
  `all_para[1].data`.
- Existing host dispatch:
  `d_glCompressedTexSubImage2D_without_bound(opengl_context, target, level,
  xoffset, yoffset, width, height, format, imageSize, data)`.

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
- Signed 32-bit boundaries for level, offsets, dimensions and image size;
  enum high-bit patterns for target and format.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointers for each decoded field, including clearing of all
  remaining supplied outputs.

## Compatibility boundary

This validates the inspected host-side byte layout only. It does not prove
the proprietary Android guest producer ABI, guest descriptor conventions,
Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.


## Completion record

- PR [#174](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/174)
  merged at `d86754ec3359149fc9c4c0a0b4ad7d4ffe56d783`.
- Exact-head Express host-contract
  [48853676274](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48853676274),
  MergeGuard
  [48853676470](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48853676470)
  and Windows Trinity/QEMU
  [48853676299](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48853676299)
  passed.
- Post-merge Express host-contract
  [48856041920](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48856041920)
  and Windows Trinity/QEMU
  [48856041829](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48856041829)
  passed.

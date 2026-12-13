# Chunk 230: bounded glReadGraphicBuffer input and output

## Verified baseline

- `main` includes Chunk 229 plus the delayed Chunk 228 integration at merge commit `7efe504d520c9cf3a137ffeb69d641e972d4d886`.
- PR #184 exact-head Express host-contract [49023131544](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49023131544), Windows Trinity/QEMU [49023131745](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49023131745), and MergeGuard [49023131639](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49023131639) all passed.
- Post-merge main Express host-contract [49024476702](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49024476702) and Windows Trinity/QEMU [49024476638](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49024476638) both passed.
- Work branch: `chunk-230-bounded-read-graphic-buffer`, based on merge commit `7efe504d520c9cf3a137ffeb69d641e972d4d886`.

## Target and inspected host layout

- Target: `FUNID_glReadGraphicBuffer`, function ID 384 with the existing operation flag bit preserved in its function-ID macro.
- Parameter guard: `PARA_NUM_MIN_glReadGraphicBuffer` (2).
- Parameter 0 uses the same fixed 36-byte header as Chunk 229: 64-bit EGLContext token, 64-bit graphic-buffer ID, then signed 32-bit width, height, buffer length, row byte length and stride.
- Parameter 1 is a guest output `Guest_Mem`. The inspected `guest_read()` implementation copies mapped host buffer bytes back into guest scatter/gather memory (`guest_to_host = 0` in the underlying exchange helper).

## Implementation

- Reuse the Chunk 229 alignment-safe 36-byte decoder and 64-bit context-token width guard.
- Reuse the shared overflow-safe layout calculator for the mapped GL buffer extent and final padded guest output extent.
- Validate parameter 1's `data_len`, `all_len`, descriptor count and total scatter capacity before calling the existing `d_glReadGraphicBuffer`.
- Do not read/materialize the second parameter on the host: it is the destination of readback.
- Preserve function ID, operation flag, two-parameter guard, header layout, readback destination and existing dispatch.
- Add a dedicated C99 CTest target that covers the shared header, padded/unpadded readback extents, undersized output allocations, invalid dimensions/stride and overflow.

## Regression coverage

- Unaligned exact 36-byte header and field order.
- Correct preservation of the 64-bit context and graphic-buffer tokens.
- Padded rows: 120 mapped bytes require 136 bytes in the guest destination for width 10, height 3, row bytes 40 and stride 4.
- Reject output allocation shorter than the final padded-row write.
- Reject header buffer length shorter than either mapped or guest output extent.
- Reject zero dimensions/stride and overflowing multiplication.

## Compatibility boundary

These checks validate the inspected public host implementation and its helper direction. They do not prove the proprietary Android guest producer ABI, Android runtime behavior, physical GPU rendering, display routing or target-application compatibility.
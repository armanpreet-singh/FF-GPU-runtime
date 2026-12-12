# Chunk 229: bounded glGraphicBufferData input

## Verified baseline

- Chunk 227 (FUNID_glPrintf, function ID 381) merged into main through PR #182 at `04da0f600062ade7ff77c86ef54c8c5af9516443`.
- Chunk 228 (FUNID_glBindEGLImage, function ID 382) merged through PR #183 into the Chunk 227 feature branch at `7974700b3be66c207378512d725f8705977cf749`. It is not yet integrated into main.
- Work branch: `chunk-229-bounded-graphic-buffer-data`, based on `7974700b3be66c207378512d725f8705977cf749`.
- PR #183 post-merge Express host-contract run 48965457836 passed. It did not run the full Windows Trinity/QEMU build.

## Target and inspected host layout

- Target: `FUNID_glGraphicBufferData`, function ID 383.
- Parameter guard: `PARA_NUM_MIN_glGraphicBufferData` (2).
- Parameter 0 is a fixed 36-byte header: 64-bit EGLContext token, 64-bit graphic-buffer ID, followed by signed 32-bit width, height, buffer length, row byte length and stride.
- Parameter 1 is the separate guest pixel-data allocation passed to `d_glGraphicBufferData`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all seven fields.
- Check host `EGLContext` and `uintptr_t` widths before converting the 64-bit context token, and check all signed host `int` widths.
- Materialize exactly the fixed 36-byte header through `glv3_get_guest_payload`.
- Preserve function ID, two-parameter guard, field order, separate pixel-data Guest_Mem and existing `d_glGraphicBufferData` dispatch.
- Validate positive width, height, row-byte length, buffer length and stride before legacy division and modulo operations.
- Calculate padded guest-row extent using checked wide arithmetic. Require both the mapped extent (`row_byte_len * height`) and final source-read extent (`(height - 1) * guest_row_byte_len + row_byte_len`) to fit signed legacy limits, header buffer length and actual second Guest_Mem capacity.
- Register production decoder, standalone C99 CTest executable, Makefile object and workflow path filter.

## Regression coverage

- Unaligned exact 36-byte header and field order.
- 32-bit signed boundaries and 64-bit handle preservation.
- Descriptor-tail capacity ignored.
- Null and truncated input with output clearing.
- Padded and unpadded source row sizing.
- Reject zero/negative width, height, buffer length, row pitch and stride.
- Reject mapped/source extents beyond header buffer length or guest allocation.
- Reject signed multiplication and padded-width overflow.

## Integration and compatibility boundary

PR #183 is merged into the Chunk 227 feature branch, not main. This work branch contains both Chunk 228 and Chunk 229. The resulting PR should target main and explicitly disclose that it integrates Chunk 228 together with Chunk 229. Do not claim Chunk 228 is already on main.

These checks validate the inspected public host implementation only. The proprietary Android guest producer ABI, Android runtime behavior, physical GPU rendering, display routing and target-application compatibility remain unverified.
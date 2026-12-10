# Chunk 180 Plan: Bound glSampleCoveragexOES Input

## Objective

Harden `FUNID_glSampleCoveragexOES` (function ID 268) in the host
decoder without changing its function ID, field offsets, payload width,
dispatch or transport layout.

## Verified host record

The existing host handler consumes an 8-byte record. It reads a signed
32-bit `GLclampx value` at byte offset 0, reads one `GLboolean invert`
byte at byte offset 4, and advances to byte offset 8. Therefore, bytes
5 through 7 are skipped padding within the second 32-bit parameter slot.
This is the host decoder expectation, not proof of the proprietary
Android guest producer ABI.

## Implementation

Add a bounded portable decoder for the fixed 8-byte record. It copies
the fixed-point value and boolean byte with `memcpy`, ignores the
remaining three bytes in the second parameter slot, clears outputs on
failure, and ignores descriptor tail bytes.

Use a host payload materializer to validate descriptor/scatter capacity,
copy non-direct guest payloads into bounded temporary storage, and free
temporary storage on both success and decoder failure.

Preserve function ID 268, the minimum parameter-count guard, field
offsets, payload width, `glSampleCoveragexOES` dispatch and transport
layout.

## Regression coverage

Extend the portable C99 GL query/output contract with an explicit
`glSampleCoveragexOES` case covering:

- Exact 8-byte input at an unaligned address.
- Signed fixed-point bit preservation.
- Boolean byte at offset 4, with bytes 5 through 7 ignored.
- Descriptor-tail capacity.
- Truncated input with output clearing.
- Null input with output clearing.
- Missing output pointers.

## Validation gates

All exact-head PR checks must pass before merge:

- FF-GPU Express host-contract workflow.
- MergeGuard Auto-Merge workflow.
- Full Windows Trinity/QEMU workflow.

After merge, verify both post-merge Express host-contract and full
Windows Trinity/QEMU workflows. Host-side tests do not establish Android
guest ABI compatibility or physical GPU rendering.

## Compatibility boundary

No function IDs, argument order, field offsets, payload width, dispatch
or transport layout are changed. The proprietary Android guest producer
ABI, Android runtime, physical GPU rendering, display routing and
target-application compatibility remain unverified.

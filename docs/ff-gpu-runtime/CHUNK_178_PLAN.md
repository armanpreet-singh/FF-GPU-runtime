# Chunk 178 Plan: Bound glTranslatexOES Fixed-Point Input

## Objective

Harden `FUNID_glTranslatexOES` (function ID 266) in the host decoder
without changing the guest-visible function ID, argument order, payload
width, dispatch or transport layout.

## Verified host record

The existing host handler consumes an unprefixed 12-byte payload
containing three signed 32-bit `GLfixed` values in `x/y/z` order.
The function ID and minimum parameter count are already defined in
`include/express-gpu/glv3_trans.h`. The matching proprietary guest
producer source is not in this public repository, so this records the
current host decoder expectation, not proof of the guest ABI.

## Implementation

Replace the legacy unaligned casts and descriptor-sized fallback
allocation with the existing `glv3_copy_fixed_vector_payload` helper.
It validates the complete three-element payload against descriptor and
scatter capacity, then copies the values into aligned host storage before
the existing `glTranslatexOES` dispatch.

Preserve the current parameter-count guard, function ID 266, 12-byte
payload width, `x/y/z` ordering, dispatch and transport layout.

## Regression coverage

Extend the portable C99 fixed-vector layout contract with an explicit
`glTranslatexOES` case covering:

- Exact 12-byte input at an unaligned address.
- `x/y/z` ordering and signed fixed-point bit preservation.
- Descriptor-tail capacity.
- Truncated input with output clearing.
- Null input with output clearing.
- Zero count, invalid element width and overflowing element count.

## Validation gates

All exact-head PR checks must pass before merge:

- FF-GPU Express host-contract workflow.
- MergeGuard Auto-Merge workflow.
- Full Windows Trinity/QEMU workflow.

After merge, verify both post-merge Express host-contract and full
Windows Trinity/QEMU workflows. Host-side CI does not establish Android
guest ABI compatibility or physical GPU rendering.

## Compatibility boundary

No guest function IDs, argument ordering, payload width, dispatch or
transport layout are changed. The proprietary Android guest producer ABI,
Android runtime, physical GPU rendering, display routing and target-
application compatibility remain unverified.

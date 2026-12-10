# Chunk 179 Plan: Bound glPointParameterxOES Fixed-Point Input

## Objective

Harden `FUNID_glPointParameterxOES` (function ID 267) in the host
decoder without changing the guest-visible function ID, argument order,
payload width, dispatch or transport layout.

## Verified host record

The current host handler consumes an unprefixed 8-byte payload containing
one `GLenum pname` followed by one signed 32-bit `GLfixed param`.
The function ID and minimum parameter count are already declared in
`include/express-gpu/glv3_trans.h`. The proprietary guest producer source
is not in this public repository, so this records the host decoder
expectation, not proof of the guest ABI.

## Implementation

Replace the legacy unaligned guest-pointer casts and descriptor-sized
fallback allocation with the existing
`glv3_get_enum_fixed_vector_payload` helper, passing a one-element
`GLfixed` output. The helper validates the complete enum-plus-value
record against descriptor/scatter capacity and copies the fixed-point
value into aligned host storage before the existing
`glPointParameterxOES` dispatch.

Preserve the current parameter-count guard, function ID 267, 8-byte
payload width, `pname/param` order, dispatch and transport layout.

## Regression coverage

Extend the portable C99 GL query/output contract with an explicit
`glPointParameterxOES` case covering:

- Exact 8-byte input at an unaligned address.
- `pname/param` ordering and signed fixed-point bit preservation.
- Descriptor-tail capacity.
- Truncated input with output clearing.
- Null input with output clearing.
- Zero value count and overflowing value count.

## Validation gates

All exact-head PR checks must pass before merge:

- FF-GPU Express host-contract workflow.
- MergeGuard Auto-Merge workflow.
- Full Windows Trinity/QEMU workflow.

After merge, verify both post-merge Express host-contract and full
Windows Trinity/QEMU workflows. Host-side tests do not establish Android
guest ABI compatibility or physical GPU rendering.

## Compatibility boundary

No guest function IDs, argument ordering, payload width, dispatch or
transport layout are changed. The proprietary Android guest producer ABI,
Android runtime, physical GPU rendering, display routing and target-
application compatibility remain unverified.

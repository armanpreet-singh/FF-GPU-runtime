# Chunk 177 Plan: Bound glTexEnvxOES Scalar Input

## Objective

Harden `FUNID_glTexEnvxOES` (function ID 265) in the host decoder without
changing the guest-visible command ID, argument order, payload width,
dispatch or transport layout.

## Verified wire record

The current handler consumes an unprefixed 12-byte record:

1. `GLenum target` (32 bits)
2. `GLenum pname` (32 bits)
3. `GLfixed param` (signed 32-bit fixed-point value)

The function ID and minimum parameter count are already defined in
`include/express-gpu/glv3_trans.h`. The matching guest producer source
is not present in this public repository, so this is the host decoder's
existing declared expectation, not proof of the proprietary guest ABI.

## Implementation

Replace the legacy direct guest-pointer casts and descriptor-sized
fallback allocation with the existing
`glv3_get_enum_enum_glint_params` bounded materializer. It validates
the complete 12-byte header and the 32-bit widths of the GL fields,
uses the shared alignment-safe three-word decoder, and preserves the
signed fixed-point bits. Copy those bits into aligned `GLfixed` storage
before calling the existing `glTexEnvxOES` entry point.

Keep the existing parameter-count guard, function ID 265, target/pname/
parameter ordering, GL dispatch and transport layout unchanged.

## Regression coverage

Extend the portable C99 query/output contract suite with an explicit
`glTexEnvxOES` case covering:

- Unaligned exact 12-byte input.
- Target and pname ordering.
- Signed fixed-point bit preservation.
- Descriptor-tail capacity.
- Truncated input and output-field clearing.
- Null input and missing output-pointer rejection.

The shared three-word decoder already has sibling coverage for related
fixed-point scalar entry points. The additional case names the OES
entry point and ties this record shape to the new handler.

## Validation gates

Require all exact-head PR gates to pass before merge:

- FF-GPU Express host-contract workflow.
- MergeGuard Auto-Merge workflow.
- Full Windows Trinity/QEMU workflow.

After merge, verify both post-merge Express host-contract and Windows
Trinity/QEMU workflows. Do not infer Android runtime or guest ABI
compatibility from host-only CI.

## Compatibility boundary

No guest function IDs, argument ordering, payload width, dispatch or
transport layout are changed. The proprietary Android guest producer ABI,
Android runtime, physical GPU rendering, display routing and target-
application compatibility remain unverified.

# Chunk 176 plan: bounded `glScalexOES` input

## Baseline

- Main commit: `492515e6eec64df306a88f6d2cb205cfc8aaabe4`.
- Prior chunk: Chunk 175, merged through PR #129 at
  `492515e6eec64df306a88f6d2cb205cfc8aaabe4`.
- Target handler: `FUNID_glScalexOES`, function ID 264.
- Branch: `chunk-176-bounded-scale`.

## Wire layout and scope

The existing host handler consumes one unprefixed 12-byte record
containing three signed 32-bit `GLfixed` values in `x/y/z` order.

Replace the raw guest-pointer casts and descriptor-sized fallback
allocation with the existing bounded
`glv3_copy_fixed_vector_payload(&all_para[0], scale, 3)` materializer.
It validates the complete vector against descriptor/scatter capacity
and copies all three values into aligned host storage before the
unchanged `glScalexOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, value order,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned three-value input, exact x/y/z
ordering, signed fixed-point bit preservation, unused descriptor-tail
capacity, truncation, null input, zero element count, invalid element
width and overflowing element counts. Register `glScalexOES` in the
host-contract coverage inventory and graphics protocol map.

## Validation

- Branch-push Express host-contract CI.
- Exact-head PR Express host-contract CI and MergeGuard.
- Full Windows Trinity/QEMU build, smoke tests and runtime preflight.
- Post-merge Express host-contract and full Windows Trinity/QEMU workflows.

Record only workflow results actually observed. Do not mark the chunk
complete while required validation is pending.

## Compatibility boundary

These checks validate the imported host-side payload contract only. They
do not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering or target-application
compatibility. No function IDs, field order, transport layout or guest
ABI are changed.

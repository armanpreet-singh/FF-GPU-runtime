# Chunk 174 plan: bounded `glPolygonOffsetxOES` input

## Baseline

- Main commit: `f2c7c806cd1799576a6e51e07f2a9e15cec4e8cb`.
- Prior chunk: Chunk 173, merged through PR #127 at
  `f2c7c806cd1799576a6e51e07f2a9e15cec4e8cb`.
- Target handler: `FUNID_glPolygonOffsetxOES`, function ID 262.
- Branch: `chunk-174-bounded-polygon-offset`.

## Wire layout and scope

The existing host handler consumes one unprefixed 8-byte record
containing two signed 32-bit `GLfixed` values in `factor/units` order.

Replace the raw guest-pointer casts and descriptor-sized fallback
allocation with the existing bounded
`glv3_copy_fixed_vector_payload(&all_para[0], polygon_offset, 2)`
materializer. It validates the complete vector against descriptor/scatter
capacity and copies both values into aligned host storage before the
unchanged `glPolygonOffsetxOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, value order,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned two-value input, exact factor/units
ordering, signed fixed-point bit preservation, unused descriptor-tail
capacity, truncation, null input, zero element count, invalid element
width and overflowing element counts. Register `glPolygonOffsetxOES`
in the host-contract coverage inventory and graphics protocol map.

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

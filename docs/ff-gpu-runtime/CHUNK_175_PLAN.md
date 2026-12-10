# Chunk 175 plan: bounded `glRotatexOES` input

## Baseline

- Main commit: `d64ed121fd64ab8f098fa83cc3fc27981cfa30a6`.
- Prior chunk: Chunk 174, merged through PR #128 at
  `d64ed121fd64ab8f098fa83cc3fc27981cfa30a6`.
- Target handler: `FUNID_glRotatexOES`, function ID 263.
- Branch: `chunk-175-bounded-rotate`.

## Wire layout and scope

The existing host handler consumes one unprefixed 16-byte record
containing four signed 32-bit `GLfixed` values in `angle/x/y/z` order.

Replace the raw guest-pointer casts and descriptor-sized fallback
allocation with the existing bounded
`glv3_copy_fixed_vector_payload(&all_para[0], rotation, 4)`
materializer. It validates the complete vector against descriptor/scatter
capacity and copies all four values into aligned host storage before the
unchanged `glRotatexOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, value order,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned four-value input, exact angle/x/y/z
ordering, signed fixed-point bit preservation, unused descriptor-tail
capacity, truncation, null input, zero element count, invalid element
width and overflowing element counts. Register `glRotatexOES` in the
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

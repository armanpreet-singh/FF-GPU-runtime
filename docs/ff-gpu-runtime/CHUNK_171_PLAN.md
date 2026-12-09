# Chunk 171 plan: bounded `glNormal3xOES` input

## Baseline

- Main commit: `ebf3e9205d6aabd187c3c799022ea39dd1ebe71f`.
- Prior chunk: Chunk 170, merged through PR #124.
- Target handler: `FUNID_glNormal3xOES`, function ID 259.
- Branch: `chunk-171-bounded-normal3x`.

## Wire layout and scope

The existing host handler consumes one unprefixed 12-byte record containing
three signed 32-bit `GLfixed` values in `nx/ny/nz` order.

Replace the raw guest-pointer casts and descriptor-sized fallback
allocation with the existing bounded
`glv3_copy_fixed_vector_payload(&all_para[0], normal, 3)` materializer.
It validates the full payload against descriptor/scatter capacity and
copies the three values into aligned stack storage before the unchanged
`glNormal3xOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, component
ordering, dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned three-value input, `nx/ny/nz`
ordering, signed fixed-point bit preservation, unused descriptor-tail
capacity, truncation, null input, zero element count, invalid element
width and overflowing element counts. Register `glNormal3xOES` in the
host-contract coverage inventory and graphics protocol map.

## Validation

- Branch-push Express host-contract CI.
- Exact-head PR Express host-contract CI and MergeGuard.
- Full Windows Trinity/QEMU build, smoke tests and runtime preflight.
- Post-merge Express host-contract and full Windows Trinity/QEMU workflows.

Record only workflow results actually observed. Do not mark the chunk
complete while required validation is pending.

## Compatibility boundary

These checks validate the imported host-side payload contract only. They do
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering or target-application compatibility.
No function IDs, field order, transport layout or guest ABI are changed.

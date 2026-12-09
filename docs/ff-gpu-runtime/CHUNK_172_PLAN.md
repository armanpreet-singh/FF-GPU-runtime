# Chunk 172 plan: bounded `glOrthoxOES` input

## Baseline

- Main commit: `08e95270dc1d42c294f553270c968c89e0e4b6af`.
- Prior chunk: Chunk 171, merged through PR #125 at
  `08e95270dc1d42c294f553270c968c89e0e4b6af`.
- Target handler: `FUNID_glOrthoxOES`, function ID 260.
- Branch: `chunk-172-bounded-orthox`.

## Wire layout and scope

The existing host handler consumes one unprefixed 24-byte record containing
six signed 32-bit `GLfixed` values in `left/right/bottom/top/near/far`
order.

Replace the raw guest-pointer casts and descriptor-sized fallback
allocation with the existing bounded
`glv3_copy_fixed_vector_payload(&all_para[0], ortho, 6)` materializer.
It validates the full payload against descriptor/scatter capacity and
copies all six values into aligned stack storage before the unchanged
`glOrthoxOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, field order,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned six-value input, exact
left/right/bottom/top/near/far ordering, signed fixed-point bit
preservation, unused descriptor-tail capacity, truncation, null input,
zero element count, invalid element width and overflowing element counts.
Register `glOrthoxOES` in the host-contract coverage inventory and
graphics protocol map.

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

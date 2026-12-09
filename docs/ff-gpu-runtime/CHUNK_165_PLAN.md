# Chunk 165 plan: bounded `glFrustumxOES` input

## Baseline

- Main commit: `163ab6fc2dfb5f271f50ceb8fa32e6fae85acc4c`.
- Prior chunk: Chunk 164, merged through PR #118 at
  `163ab6fc2dfb5f271f50ceb8fa32e6fae85acc4c`.
- Target handler: `FUNID_glFrustumxOES`, function ID 253.
- Branch: `chunk-165-bounded-frustumx`.

## Wire layout and scope

The existing host handler consumes one unprefixed 24-byte record containing
six 32-bit `GLfixed` values, in this exact order:

1. `left`
2. `right`
3. `bottom`
4. `top`
5. `near`
6. `far`

Replace raw guest-pointer casts and descriptor-sized fallback allocation
with `glv3_copy_fixed_vector_payload(&all_para[0], frustum, 6)`. The shared
helper must validate the complete 24-byte guest payload and materialize it
into aligned `GLfixed[6]` stack storage before the unchanged
`glFrustumxOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, field order,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned input, all six signed fixed-point bit
patterns and their ordering, unused descriptor-tail capacity, truncated
input, null input and overflowing element counts. Register the handler in
the host-contract test inventory and graphics protocol map.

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
No function IDs, field ordering, transport layout or guest ABI are changed.

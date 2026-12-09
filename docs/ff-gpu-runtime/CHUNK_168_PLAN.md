# Chunk 168 plan: bounded `glLineWidthxOES` input

## Baseline

- Main commit: `e5728b44251ae98c90d3683fa8a99707d278bdff`.
- Prior chunk: Chunk 167, merged through PR #121 at
  `e5728b44251ae98c90d3683fa8a99707d278bdff`.
- Target handler: `FUNID_glLineWidthxOES`, function ID 256.
- Branch: `chunk-168-bounded-linewidthx`.

## Wire layout and scope

The existing host handler consumes one unprefixed 4-byte value:

1. Signed 32-bit `GLfixed width`.

Replace the raw guest-pointer cast and descriptor-sized fallback allocation
with `glv3_copy_fixed_vector_payload(&all_para[0], &width, 1)`. The shared
helper validates the full one-element payload and copies it into aligned
host storage before the unchanged `glLineWidthxOES` dispatch.

Preserve the parameter-count guard, function ID, payload width, dispatch and
transport layout.

## Contract coverage

Add portable C99 checks for unaligned input, signed fixed-point bit
preservation, unused descriptor-tail capacity, truncated input, null input
and overflowing element counts. Register the handler in the host-contract
test inventory and graphics protocol map.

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

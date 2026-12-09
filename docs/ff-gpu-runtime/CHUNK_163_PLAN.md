# Chunk 163 plan: bounded `glDepthRangexOES` input

## Baseline

- Main commit: `ceab94f156e61e7e95c99c5cfb7fa1b2e935177c`.
- Prior chunk: Chunk 162, merged through PR #116.
- Target handler: `FUNID_glDepthRangexOES`, function ID 251.

## Scope

Replace direct guest-pointer casts and descriptor-sized fallback allocation
with `glv3_copy_fixed_vector_payload(&all_para[0], range, 2)`. Copy exactly
two 32-bit `GLfixed` values into aligned stack storage before the existing
`glDepthRangexOES` dispatch.

Keep the existing parameter-count guard, near/far ordering, payload width,
function ID, dispatch and transport layout unchanged.

## Contract coverage

Add portable C99 checks for unaligned input, signed fixed-point preservation,
near/far ordering, descriptor-tail capacity, truncation and null input.
Record the operation in the host-contract inventory and graphics protocol map.

## Compatibility boundary

These tests cover only the imported host-side payload layout. They do not
establish the proprietary Android guest producer ABI, Android runtime,
physical GPU rendering or target-application compatibility.

## Validation

Branch-push Express host-contract, exact-head PR Express host-contract,
MergeGuard, full Windows Trinity/QEMU and post-merge workflows must be
reported separately. Do not mark a workflow complete before its result is
observed.

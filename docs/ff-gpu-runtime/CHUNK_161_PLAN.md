# Chunk 161 plan: bounded `glClearDepthxOES` input

## Baseline

- Main commit: `3204f9388bb812d9987a1fd1d22eb719f3b9f3f9`
- Prior chunk: Chunk 160, merged through PR #114.
- Target handler: `FUNID_glClearDepthxOES`, function ID 249.

## Scope

Replace the handler's direct guest-pointer cast and descriptor-sized fallback
allocation with `glv3_copy_fixed_vector_payload(&all_para[0], &depth, 1)`.
Keep the existing parameter-count guard, scalar `GLfixed` wire width,
`glClearDepthxOES` dispatch and transport layout unchanged.

## Contract coverage

Add portable C99 checks for unaligned input, signed fixed-point bit
preservation, ignored descriptor-tail capacity, truncation, null input and
overflowing element counts. Record the operation in the contract inventory
and graphics protocol map.

## Compatibility boundary

These checks exercise only the imported host-side payload contract. They do
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering or target-application compatibility.

## Validation

Branch-push Express host-contract, exact-head PR Express host-contract,
MergeGuard, full Windows Trinity/QEMU and post-merge workflows must be
reported separately. Do not mark any workflow complete before its result is
observed.

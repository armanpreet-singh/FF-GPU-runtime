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


## Final validation

- PR [#115](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/115) merged at `e4fbd87475011f32dec76d5226e754f968108bcb`.
- Exact-head Express host-contract [48342901019](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48342901019), MergeGuard [48342900895](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48342900895) and full Windows Trinity/QEMU [48342900981](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48342900981) passed.
- Merge-push Express host-contract [48345749875](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48345749875) passed.
- Merge-push Windows Trinity/QEMU [48345749606](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48345749606) remained in progress at the latest check, still configuring the Windows build.

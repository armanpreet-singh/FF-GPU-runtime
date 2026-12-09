# Chunk 162 plan: bounded `glColor4xOES` input

## Baseline

- Main commit: `e4fbd87475011f32dec76d5226e754f968108bcb`.
- Prior chunk: Chunk 161, merged through PR #115.
- Target handler: `FUNID_glColor4xOES`, function ID 250.

## Scope

Replace raw guest-pointer casts and descriptor-sized fallback allocation
with `glv3_copy_fixed_vector_payload(&all_para[0], color, 4)`. Copy exactly
four 32-bit `GLfixed` values into aligned stack storage before the existing
`glColor4xOES` dispatch.

Keep the existing parameter-count guard, RGBA ordering, payload width,
function ID, dispatch and transport layout unchanged.

## Contract coverage

Add portable C99 checks for unaligned input, signed fixed-point component
preservation, descriptor-tail capacity, truncation and null input. Record the
operation in the host-contract inventory and graphics protocol map.

## Compatibility boundary

These tests cover only the imported host-side payload layout. They do not
establish the proprietary Android guest producer ABI, Android runtime,
physical GPU rendering or target-application compatibility.

## Validation

Branch-push Express host-contract, exact-head PR Express host-contract,
MergeGuard, full Windows Trinity/QEMU and post-merge workflows must be
reported separately. Do not mark a workflow complete before its result is
observed.


## Final validation

- PR [#116](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/116) merged at `ceab94f156e61e7e95c99c5cfb7fa1b2e935177c`.
- Exact-head PR Express host-contract [48346468230](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48346468230), MergeGuard [48346468125](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48346468125) and full Windows Trinity/QEMU [48346468217](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48346468217) passed.
- Merge-push Express host-contract [48348729145](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48348729145) passed.
- Merge-push Windows Trinity/QEMU [48348729251](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48348729251) was still running at the latest check.

# Chunk 164 plan: bounded `glFogxOES` input

## Baseline

- Main commit: `2ec5f1f18a7cc4e11caa03dbd7a62e8a00929081`.
- Prior chunk: Chunk 163, merged through PR #117.
- Target handler: `FUNID_glFogxOES`, function ID 252.

## Wire layout and scope

The existing host handler consumes one packed 8-byte record:

1. 32-bit `GLenum pname`.
2. 32-bit signed `GLfixed param`.

Replace raw guest-pointer casts and descriptor-sized fallback allocation
with the existing bounded `glv3_get_uint_uint_params` decoder. Copy the
second word into aligned `GLfixed` storage with `memcpy` before calling
the existing `glFogxOES` dispatch.

Keep the parameter-count guard, function ID, field ordering, payload width,
dispatch and transport layout unchanged.

## Contract coverage

Add portable C99 checks for unaligned input, pname/parameter ordering,
signed fixed-point bit preservation, descriptor-tail capacity, truncation
and null input. Register the handler in the host-contract inventory and
graphics protocol map.

## Compatibility boundary

These checks validate the imported host-side payload contract only. They
do not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering or target-application compatibility.

## Validation

Branch-push Express host-contract, exact-head PR Express host-contract,
MergeGuard, full Windows Trinity/QEMU and post-merge workflows must be
reported separately. Do not mark a workflow complete before its result is
observed.

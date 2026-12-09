# Chunk 173 plan: bounded `glPointSizexOES` input

## Baseline

- Main commit: `7d114824055aa305af2c719f525f33735bee08a7`.
- Prior chunk: Chunk 172, merged through PR #126 at
  `7d114824055aa305af2c719f525f33735bee08a7`.
- Target handler: `FUNID_glPointSizexOES`, function ID 261.
- Branch: `chunk-173-bounded-point-size`.

## Wire layout and scope

The existing host handler consumes one unprefixed 4-byte record
containing a signed 32-bit `GLfixed size` value.

Replace the raw guest-pointer cast and descriptor-sized fallback
allocation with the existing bounded
`glv3_copy_fixed_vector_payload(&all_para[0], &size, 1)` materializer.
It validates the complete scalar payload against descriptor/scatter
capacity and copies the value into aligned host storage before the
unchanged `glPointSizexOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, dispatch
and transport layout.

## Contract coverage

Add portable C99 checks for unaligned scalar input, signed fixed-point
value preservation, unused descriptor-tail capacity, truncation, null
input, zero element count, invalid element width and overflowing
element counts. Register `glPointSizexOES` in the host-contract
coverage inventory and graphics protocol map.

## Validation

- Branch-push Express host-contract CI.
- Exact-head PR Express host-contract CI and MergeGuard.
- Full Windows Trinity/QEMU build, smoke tests and runtime preflight.
- Post-merge Express host-contract and full Windows Trinity/QEMU
  workflows.

Record only workflow results actually observed. Do not mark the chunk
complete while required validation is pending.

## Compatibility boundary

These checks validate the imported host-side payload contract only. They
do not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering or target-application
compatibility. No function IDs, field order, transport layout or guest
ABI are changed.

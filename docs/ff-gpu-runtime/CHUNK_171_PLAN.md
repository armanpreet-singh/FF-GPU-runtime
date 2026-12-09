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

Portable C99 checks cover unaligned three-value input, `nx/ny/nz`
ordering, signed fixed-point bit preservation, unused descriptor-tail
capacity, truncation, null input, zero element count, invalid element
width and overflowing element counts. The handler is registered in the
host-contract inventory and graphics protocol map.

## Validation outcome

- [x] Exact-head PR Express host-contract [48402936725](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936725).
- [x] MergeGuard [48402936839](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936839).
- [x] Full Windows Trinity/QEMU PR build [48402936600](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936600).
- [x] Post-merge Express host-contract [48405374975](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48405374975).
- [ ] Post-merge Windows Trinity/QEMU [48405375220](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48405375220) was still running at the latest check.

PR [#125](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/125) merged at
`08e95270dc1d42c294f553270c968c89e0e4b6af`.

## Compatibility boundary

These checks validate the imported host-side payload contract only. They do
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering or target-application compatibility.
No function IDs, field order, transport layout or guest ABI are changed.

# Chunk 166 plan: bounded `glLightModelxOES` input

## Baseline

- Main commit: `98428d888a8db8ccaba736ac939b519e512f24d3`.
- Prior chunk: Chunk 165, merged through PR #119 at
  `98428d888a8db8ccaba736ac939b519e512f24d3`.
- Target handler: `FUNID_glLightModelxOES`, function ID 254.
- Branch: `chunk-166-bounded-lightmodelx`.

## Wire layout and scope

The existing host handler consumes one packed 8-byte record:

1. 32-bit `GLenum pname`.
2. Signed 32-bit `GLfixed param`.

Replace the raw guest-pointer casts and descriptor-sized fallback
allocation with the existing bounded `glv3_get_uint_uint_params` decoder.
Decode both words into unsigned 32-bit bit containers and copy the second
word into aligned `GLfixed` storage using `memcpy` before the existing
`glLightModelxOES` dispatch.

Preserve the parameter-count guard, function ID, field order, payload width,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned input, pname/parameter order, signed
fixed-point bit preservation, unused descriptor-tail capacity, truncation,
null input and clearing of decoded outputs after truncation. Register the
handler in the host-contract test inventory and graphics protocol map.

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

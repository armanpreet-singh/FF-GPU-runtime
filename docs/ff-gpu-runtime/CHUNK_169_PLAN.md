# Chunk 169 plan: bounded `glMaterialxOES` input

## Baseline

- Main commit: `af7c9b59b1c83d7230a47ed39900b337528835ce`.
- Prior chunk: Chunk 168, merged through PR #122 at
  `af7c9b59b1c83d7230a47ed39900b337528835ce`.
- Target handler: `FUNID_glMaterialxOES`, function ID 257.
- Branch: `chunk-169-bounded-materialx`.

## Wire layout and scope

The existing host handler consumes one packed 12-byte record:

1. 32-bit `GLenum face`.
2. 32-bit `GLenum pname`.
3. Signed 32-bit `GLfixed param`.

Replace raw guest-pointer casts and descriptor-sized fallback allocation
with the bounded `glv3_get_enum_enum_glint_params` decoder, which validates
the complete three-word header through
`express_gpu_gl_three_uint_header_decode`. Copy the decoded signed word
into aligned `GLfixed` storage using `memcpy` after checking that the
destination width matches the decoded `GLint` width.

Preserve the parameter-count guard, function ID, wire width, field order,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned input, face/pname/parameter order,
signed fixed-point bit preservation, unused descriptor-tail capacity,
truncated input, null input and clearing of decoded outputs after failure.
Register the handler in the host-contract test inventory and graphics
protocol map.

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

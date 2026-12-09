# Chunk 170 plan: bounded `glMultiTexCoord4xOES` input

## Baseline

- Main commit: `f17bccb3a4e91d55b3cac61c175e608580159b07`.
- Prior chunk: Chunk 169, merged through PR #123 at
  `f17bccb3a4e91d55b3cac61c175e608580159b07`.
- Target handler: `FUNID_glMultiTexCoord4xOES`, function ID 258.
- Branch: `chunk-170-bounded-multitexcoord4x`.

## Wire layout and scope

The existing host handler consumes one packed 20-byte record:

1. 32-bit `GLenum texture`.
2. Signed 32-bit `GLfixed s`.
3. Signed 32-bit `GLfixed t`.
4. Signed 32-bit `GLfixed r`.
5. Signed 32-bit `GLfixed q`.

Introduce a reusable C99 layout validator for one packed GLenum prefix
followed by a fixed-count 32-bit fixed-point vector. Add a scatter-aware
runtime materializer using the bounded guest-payload accessor, validate the
complete record and copy the four values into aligned stack storage before
the unchanged `glMultiTexCoord4xOES` dispatch.

Preserve the parameter-count guard, function ID, wire width, field order,
dispatch and transport layout.

## Contract coverage

Add portable C99 checks for unaligned input, texture/coordinate order,
signed fixed-point bit preservation, unused descriptor-tail capacity,
truncated input, null input, zero element count and overflowing counts.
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

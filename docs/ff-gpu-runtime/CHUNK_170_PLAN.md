# Chunk 170 plan: bounded `glMultiTexCoord4xOES` input

## Baseline

- Main baseline: `f17bccb3a4e91d55b3cac61c175e608580159b07`.
- Prior chunk: Chunk 169, merged through PR #123.
- Target handler: `FUNID_glMultiTexCoord4xOES`, function ID 258.
- Branch: `chunk-170-bounded-multitexcoord4x`.

## Wire layout and scope

The existing host handler consumes one packed 20-byte record: a 32-bit
`GLenum texture` followed by four signed 32-bit `GLfixed` values in
`s/t/r/q` order. Chunk 170 introduced an enum-prefixed fixed-vector
layout validator and a scatter-aware runtime materializer, then copied
the coordinate values into aligned host storage before the unchanged GL
dispatch.

Function ID, parameter-count guard, field order, payload width, dispatch
and transport layout were preserved.

## Contract coverage

Portable C99 checks cover unaligned input, texture/coordinate order,
signed fixed-point bit preservation, unused descriptor-tail capacity,
truncation, null input, zero element count and overflowing counts.

## Validation outcome

- [x] Exact-head PR Express host-contract [48399587655](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587655).
- [x] MergeGuard [48399587951](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587951).
- [x] Full Windows Trinity/QEMU build, smoke tests and runtime preflight [48399587638](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587638).
- [x] Post-merge Express host-contract [48401591656](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48401591656).
- [ ] Post-merge Windows Trinity/QEMU [48401591757](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48401591757) was still running at the latest repository check.

PR [#124](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/124) merged at
`ebf3e9205d6aabd187c3c799022ea39dd1ebe71f`.

## Compatibility boundary

These checks validate the imported host-side payload contract only. They
do not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering or target-application
compatibility. No function IDs, field order, transport layout or guest
ABI were changed.

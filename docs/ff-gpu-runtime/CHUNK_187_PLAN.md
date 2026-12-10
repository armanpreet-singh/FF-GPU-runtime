# Chunk 187: bounded glActiveShaderProgram input

## Baseline

- Base branch: `main`
- Base commit: `b43a6c704165d95e8e0994acfd7f7a01fad37cf9`
- Previous completed chunk: Chunk 186, merged through PR #140.
- Target: `FUNID_glActiveShaderProgram`, function ID 276.

## Verified host record

The existing host handler consumes one unprefixed 8-byte record containing
two packed 32-bit fields in this order: `GLuint pipeline`, then
`GLuint program`. The legacy implementation reads them through unaligned
typed-pointer casts and uses descriptor-sized fallback allocation.

The host dispatch translates the guest pipeline name with
`get_host_pipeline_id` and the guest program name with
`get_host_program_id`. Both translations and the GL dispatch remain
unchanged.

## Implementation

- Reuse the bounded guest-payload materializer to fetch exactly two
  32-bit words.
- Decode with the existing `express_gpu_gl_two_uint_header_decode`
  through a typed wrapper with explicit host-width checks.
- Preserve parameter-count guard, function ID 276, 8-byte payload width,
  pipeline/program field order, guest-to-host ID translation, dispatch
  and transport layout.
- Remove unaligned typed-pointer reads and descriptor-sized fallback
  allocation.

## Regression coverage

- Exact unaligned 8-byte input.
- Pipeline/program field ordering and full 32-bit values.
- Descriptor tail capacity ignored.
- Truncated and null input rejected with output clearing.
- Missing output pointer rejected for each field.

## Validation

Exact-head PR validation passed:
- Express host-contract: [48640096771](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48640096771)
- MergeGuard: [48640096813](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48640096813)
- Full Windows Trinity/QEMU: [48640096808](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48640096808)

Merged through [PR #141](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/141)
at `8e5a327108175e3b0c13fd78ac677acc6c401b7d`.
Post-merge Express host-contract passed in
[48642649072](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48642649072).
Post-merge full Windows Trinity/QEMU run
[48642649205](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48642649205)
was still running when Chunk 188 started.

## Compatibility boundary

This preserves the current host decoder's byte-level expectations. It does
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering, display routing or target-application
compatibility.

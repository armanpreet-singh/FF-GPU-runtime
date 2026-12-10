# Chunk 186: bounded glUseProgramStages input

## Baseline

- Base branch: `main`
- Base commit: `4829e0fc15588ab9e5fe9627a961da2a48a69080`
- Previous completed chunk: Chunk 185, merged through PR #139.
- Target: `FUNID_glUseProgramStages`, function ID 275.

## Verified host record

The existing host handler consumes one unprefixed 12-byte record containing
three packed 32-bit fields in this order: `GLuint pipeline`,
`GLbitfield stages`, and `GLuint program`. The legacy implementation
reads these fields through unaligned typed-pointer casts and uses
descriptor-sized fallback allocation.

The host dispatch translates the guest pipeline name with
`get_host_pipeline_id`, passes the stage bitfield unchanged, and translates
the guest program name with `get_host_program_id`. Those translations and
the GL dispatch must remain unchanged.

## Implementation

- Reuse the existing bounded guest-payload materializer to fetch exactly
  three 32-bit words.
- Decode using `express_gpu_gl_three_uint_header_decode`, which uses
  `memcpy` into aligned local values and rejects truncated/null payloads.
- Add a typed wrapper with explicit 32-bit width checks for `GLuint`,
  `GLbitfield`, and `GLuint`.
- Preserve parameter-count guard, function ID 275, 12-byte payload width,
  pipeline/stages/program order, ID translation, dispatch and transport.
- Remove direct typed-pointer reads and descriptor-sized fallback allocation.

## Regression coverage

- Exact unaligned 12-byte input.
- Pipeline/stages/program order and full stage-bitfield preservation.
- Descriptor tail capacity ignored.
- Truncated and null input rejected with output clearing.
- Missing output pointer rejected for each field.

## Validation

The pull request requires exact-head FF-GPU Express host-contract,
MergeGuard and full Windows Trinity/QEMU CI. Post-merge Express and
full Windows Trinity/QEMU validation are also required.

## Compatibility boundary

This preserves the current host decoder's byte-level expectations. It does
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering, display routing or target-application
compatibility.

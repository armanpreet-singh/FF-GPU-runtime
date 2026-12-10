# Chunk 190: bounded glProgramUniform3i input

## Baseline

- Base branch: `main`
- Base commit: `cf4c4f89155e8c30c4cd1a88b41708226537afd2`
- Previous completed chunk: Chunk 189, merged through PR #143.
- Target: `FUNID_glProgramUniform3i`, function ID 279.

## Verified host record

The current host handler consumes one unprefixed 20-byte record:
`GLuint program`, signed `GLint location`, then three signed
`GLint` values. The legacy implementation reads the fields through
unaligned typed-pointer casts and allocates descriptor-sized fallback
storage when direct guest memory access is unavailable.

The existing dispatch maps the guest program name with
`get_host_program_id` before calling `glProgramUniform3i`. The
translation, function ID, field order, payload width and GL call remain
unchanged.

## Implementation

- Add a dedicated C99 decoder using `memcpy` for the unsigned program
  name and all four signed 32-bit values, rejecting null/short payloads
  and clearing outputs on failure.
- Reuse bounded guest-payload materialization through a typed wrapper with
  explicit host-width checks.
- Replace the legacy direct-pointer and descriptor-sized allocation path.
- Preserve parameter-count guard, program-ID translation and GL dispatch.

## Regression coverage

- Exact unaligned 20-byte input.
- Program/location/value0/value1/value2 ordering and signed-value preservation.
- Descriptor-tail capacity ignored.
- Truncated and null input rejected with output clearing.
- Missing program, location or any value output pointer rejected.

## Validation

Exact-head FF-GPU Express host-contract, MergeGuard and full Windows
Trinity/QEMU CI must pass before merge. Post-merge Express host-contract
and full Windows Trinity/QEMU validation are also required.

## Compatibility boundary

This preserves the current host decoder's byte-level expectations. It does
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering, display routing or target-application
compatibility.

# Chunk 189: bounded glProgramUniform2i input

## Baseline

- Base branch: `main`
- Base commit: `63123afb9da804a6427fb353172fa2f4c3f48b89`
- Previous completed chunk: Chunk 188, merged through PR #142.
- Target: `FUNID_glProgramUniform2i`, function ID 278.

## Verified host record

The current host handler consumes one unprefixed 16-byte record:
`GLuint program`, signed `GLint location`, signed `GLint value0`,
then signed `GLint value1`. The legacy implementation reads the fields
through unaligned typed-pointer casts and allocates descriptor-sized
fallback storage when direct guest memory access is unavailable.

The existing dispatch maps the guest program name with
`get_host_program_id` before calling `glProgramUniform2i`. The
translation, function ID, field order, payload width and GL call are preserved.

## Implementation

- Add a dedicated C99 decoder that uses `memcpy` for the unsigned program
  name and all three signed 32-bit fields, rejecting null or short payloads
  and clearing all outputs on failure.
- Reuse the bounded guest-payload materializer through a typed wrapper with
  explicit output-width checks.
- Replace the legacy direct-pointer and descriptor-sized allocation path.
- Keep the existing parameter-count guard, program-ID translation and GL
  dispatch unchanged.

## Regression coverage

- Exact unaligned 16-byte input.
- Program/location/value0/value1 order and signed-value preservation.
- Descriptor-tail capacity ignored.
- Truncated and null input rejected with output clearing.
- Missing program, location, value0 or value1 output pointer rejected.

## Validation

Exact-head PR validation passed:
- Express host-contract: [48652659494](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48652659494)
- MergeGuard: [48652659374](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48652659374)
- Full Windows Trinity/QEMU: [48652659333](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48652659333)

Merged through [PR #143](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/143)
at `cf4c4f89155e8c30c4cd1a88b41708226537afd2`.
Post-merge Express host-contract
[48654380789](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48654380789)
passed. Post-merge full Windows Trinity/QEMU
[48654380960](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48654380960)
was still running when Chunk 190 started.

## Compatibility boundary

This preserves the current host decoder's byte-level expectations. It does
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering, display routing or target-application
compatibility.

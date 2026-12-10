# Chunk 188: bounded glProgramUniform1i input

## Baseline

- Base branch: `main`
- Base commit: `8e5a327108175e3b0c13fd78ac677acc6c401b7d`
- Previous completed chunk: Chunk 187, merged through PR #141.
- Target: `FUNID_glProgramUniform1i`, function ID 277.

## Verified host record

The current host handler consumes one unprefixed 12-byte record:
`GLuint program`, signed `GLint location`, then signed `GLint value`.
The legacy implementation reads the fields through unaligned typed-pointer
casts and allocates descriptor-sized fallback storage when direct guest
memory access is unavailable.

The existing dispatch maps the guest program name with
`get_host_program_id` before calling `glProgramUniform1i`. The translation,
function ID, field order, payload width and GL call are preserved.

## Implementation

- Add a dedicated C99 decoder that uses `memcpy` for the unsigned program
  name and both signed 32-bit fields, rejecting null or short payloads and
  clearing valid outputs on failure.
- Reuse the bounded guest-payload materializer through a typed wrapper with
  explicit output-width checks.
- Replace the legacy direct-pointer and descriptor-sized allocation path.
- Keep the existing parameter-count guard, program-ID translation and GL
  dispatch unchanged.

## Regression coverage

- Exact unaligned 12-byte input.
- Unsigned program name and signed location/value bit preservation.
- Descriptor-tail capacity ignored.
- Truncated and null input rejected with output clearing.
- Missing program, location or value output pointer rejected.

## Validation

Exact-head PR validation passed:
- Express host-contract: [48644421450](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48644421450)
- MergeGuard: [48644421231](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48644421231)
- Full Windows Trinity/QEMU: [48644421347](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48644421347)

Merged through [PR #142](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/142)
at `63123afb9da804a6427fb353172fa2f4c3f48b89`.
Post-merge Express host-contract
[48646862733](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48646862733)
and full Windows Trinity/QEMU
[48646862747](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48646862747)
both passed.

## Compatibility boundary

This preserves the current host decoder's byte-level expectations. It does
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering, display routing or target-application
compatibility.

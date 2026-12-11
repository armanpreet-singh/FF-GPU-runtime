# Chunk 191: bounded glProgramUniform4i input

## Baseline

- Base branch: `main`
- Base commit: `112a481a1c69e67540c0f575a4ddcfbd78528206`
- Previous completed chunk: Chunk 190, merged through PR #144.
- Target: `FUNID_glProgramUniform4i`, function ID 280.

## Verified host record

The current host handler consumes one unprefixed 24-byte record:
`GLuint program`, signed `GLint location`, then four signed
`GLint` values in value0/value1/value2/value3 order. The inherited
implementation reads those fields using unaligned typed-pointer casts and
allocates descriptor-sized fallback storage when direct guest memory is
unavailable.

The existing dispatch maps the guest program name with
`get_host_program_id` before calling `glProgramUniform4i`. Function ID,
parameter-count guard, field order, payload width and GL dispatch must remain
unchanged.

## Implementation

- Add a dedicated C99 decoder using `memcpy` for the unsigned program name
  and five signed 32-bit fields; reject null/short payloads and clear outputs
  on decode failure.
- Reuse bounded guest-payload materialization in a typed wrapper with
  explicit host-width checks.
- Remove the legacy raw-pointer and descriptor-sized fallback path.
- Preserve guest-to-host program-ID translation and the existing GL call.

## Regression coverage

- Exact unaligned 24-byte record and exact field order.
- Signed location/value0/value1/value2/value3 preservation.
- Descriptor-tail capacity ignored.
- Truncated and null input rejection with output clearing.
- Missing output pointer rejection for program, location and every value.

## Validation

Exact-head FF-GPU Express host-contract, MergeGuard and full Windows
Trinity/QEMU CI are required before merge. Post-merge Express host-contract
and full Windows Trinity/QEMU validation are also required.

## Compatibility boundary

This preserves the current host decoder's byte-level expectations. It does
not establish the proprietary Android guest producer ABI, Android runtime
behavior, physical GPU rendering, display routing or target-application
compatibility.


## Merge and CI record

- PR [#145](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/145) merged at
  `618a0c5fff467bb14a70fc77fcc08fe21c43d38e`.
- Exact-head Express host-contract [48739538402], MergeGuard
  [48739538347] and Windows Trinity/QEMU [48739538394] passed.
- Post-merge Express host-contract [48741018763] and Windows
  Trinity/QEMU [48741018862] passed.

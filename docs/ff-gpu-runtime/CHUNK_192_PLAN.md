# Chunk 192: bounded glProgramUniform1ui input

## Baseline

- Base branch: `main`
- Base commit: `618a0c5fff467bb14a70fc77fcc08fe21c43d38e`
- Previous completed chunk: Chunk 191, merged through PR #145.
- Target: `FUNID_glProgramUniform1ui`, function ID 281.

## Verified host record

The current host handler consumes one unprefixed 12-byte record:
`GLuint program`, signed `GLint location`, and unsigned `GLuint value`.
The inherited implementation reads the fields using unaligned typed-pointer
casts and allocates descriptor-sized fallback storage when direct guest
memory is unavailable.

The existing dispatch maps the guest program name with
`get_host_program_id` before calling `glProgramUniform1ui`. The value must
remain unsigned, including its high bit. Function ID, parameter-count guard,
field order, payload width and GL dispatch remain unchanged.

## Implementation

- Add a dedicated C99 decoder using `memcpy` for the program name,
  signed location and unsigned value; reject null/short payloads and clear
  outputs on decode failure.
- Reuse bounded guest-payload materialization in a typed wrapper with
  explicit host-width checks.
- Remove the legacy raw-pointer and descriptor-sized fallback path.
- Preserve guest-to-host program-ID translation and the existing GL call.

## Regression coverage

- Exact unaligned 12-byte record and exact field order.
- Signed location preservation.
- Unsigned value high-bit preservation (including `0xF1234567`).
- Descriptor-tail capacity ignored.
- Truncated and null input rejection with output clearing.
- Missing output pointer rejection for program, location and value.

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

- PR [#146](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/146)
  merged at `fdca444a296d7fdb418aae8db2a5107f265fc963`.
- Exact-head Express host-contract [48743437998], MergeGuard
  [48743437942] and Windows Trinity/QEMU [48743438023] passed.
- Post-merge Express host-contract [48745003941] passed. Post-merge
  Windows Trinity/QEMU [48745004029] was still running when Chunk 193 began.

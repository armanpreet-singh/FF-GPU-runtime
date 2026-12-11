# Chunk 194: bounded glProgramUniform3ui input

## Baseline
- Base branch: `main`
- Base commit: `0d0f15b777c04a16dc67e7d3cda6a9293975dc33`
- Previous completed chunk: Chunk 193, merged through PR #147.
- Target: `FUNID_glProgramUniform3ui`, function ID 283.

## Verified host record
The host handler consumes an unprefixed 20-byte record:
`GLuint program`, signed `GLint location`, and three unsigned
`GLuint` values, in that order. The inherited implementation used
unaligned typed-pointer reads and descriptor-sized fallback allocation.

## Implementation
- Add a dedicated C99 decoder using `memcpy` for all five 32-bit fields.
- Reject null or truncated records and clear every output on failure.
- Use bounded guest-payload materialization for exactly 20 bytes.
- Validate host GL type widths in the typed wrapper.
- Preserve parameter-count guard, function ID, payload width, field order,
  guest-to-host program ID translation and the existing GL dispatch.

## Regression coverage
- Exact unaligned 20-byte input.
- Program/location/value0/value1/value2 ordering.
- Signed location and all unsigned 32-bit value representations preserved.
- Descriptor-tail capacity ignored.
- Truncated and null payload rejection with output clearing.
- Missing output pointer rejection for each field.

## Validation status
- Implementation and C99 contract coverage added.
- Exact-head Express host-contract, MergeGuard and full Windows Trinity/QEMU
  workflows required before merge.
- Post-merge Express host-contract and full Windows Trinity/QEMU validation
  required after merge.

## Compatibility boundary
This preserves the current public host decoder's byte-level expectations.
It does not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering, display routing or target-application
compatibility.

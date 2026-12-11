# Chunk 195: bounded glProgramUniform4ui input

## Baseline
- Base branch: `main`
- Base commit: `c5e39ea9c16d7bc696c87554aa03b7e240d47ea0`
- Previous completed chunk: Chunk 194, merged through PR #148.
- Target: `FUNID_glProgramUniform4ui`, function ID 284.

## Verified host record
The host handler consumes an unprefixed 24-byte record:
`GLuint program`, signed `GLint location`, and four unsigned `GLuint`
values, in that order. The inherited implementation uses unaligned
typed-pointer reads and descriptor-sized fallback allocation.

## Implementation
- Add a dedicated C99 decoder using `memcpy` for all six 32-bit fields.
- Reject null or truncated records and clear every output on failure.
- Use bounded guest-payload materialization for exactly 24 bytes.
- Validate host GL field widths in the typed wrapper.
- Preserve parameter-count guard, function ID, field order, payload width,
  guest-to-host program ID translation and the existing GL dispatch.

## Regression coverage
- Exact unaligned 24-byte input.
- Program/location/value0/value1/value2/value3 field ordering.
- Signed location and all four unsigned 32-bit value patterns preserved.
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

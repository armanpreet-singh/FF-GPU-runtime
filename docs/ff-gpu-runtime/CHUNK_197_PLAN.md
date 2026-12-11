# Chunk 197: bounded glProgramUniform2f input

## Baseline
- Main commit: `46a3d74c476c603b8cd60d517b73dd4b49679983` (Chunk 196 merge, PR #150).
- Function: `FUNID_glProgramUniform2f`, function ID 286.
- Existing host payload: unprefixed 16-byte record.

## Contract
- `GLuint program` at byte 0.
- Signed `GLint location` at byte 4.
- First `GLfloat` raw 32-bit representation at byte 8.
- Second `GLfloat` raw 32-bit representation at byte 12.
- Descriptor tail capacity is not part of the record.

## Implementation
- Add a C99 decoder that uses `memcpy` for all four fields and clears
  every output for null or truncated input.
- Carry both float fields as `uint32_t` bits during parsing to preserve
  exact IEEE-754 representations, including NaN payload bits.
- Add a typed wrapper that checks host field widths and materializes exactly
  16 bytes through `glv3_get_guest_payload`.
- Remove unaligned typed-pointer reads and descriptor-sized fallback
  allocation from the handler.
- Preserve parameter-count guard, function ID, field order, program-name
  translation, GL dispatch and transport.

## Regression coverage
- Exact unaligned 16-byte input.
- Program/location/value0/value1 field ordering.
- Signed location and exact raw bits for both floats.
- Descriptor-tail capacity ignored.
- Truncated and null payload rejection with output clearing.
- Missing output pointer rejection for every field.

## Validation status
- Implementation and portable C99 contract coverage added.
- Exact-head Express host-contract, MergeGuard and full Windows Trinity/QEMU
  workflows required before merge.
- Post-merge Express host-contract and full Windows Trinity/QEMU validation
  required after merge.

## Compatibility boundary
This preserves the current public host decoder's byte-level expectations.
It does not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering, display routing or target-application
compatibility.

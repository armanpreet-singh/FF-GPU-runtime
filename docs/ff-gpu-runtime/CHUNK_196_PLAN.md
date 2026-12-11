# Chunk 196: bounded glProgramUniform1f input

## Baseline
- Main commit: `4d10b6fb44d872e31b3a17d657b7cb681447c2f4` (Chunk 195 merge, PR #149).
- Function: `FUNID_glProgramUniform1f`, function ID 285.
- Existing host payload: unprefixed 12-byte record.

## Contract
- `GLuint program` at byte 0.
- Signed `GLint location` at byte 4.
- `GLfloat value` raw 32-bit representation at byte 8.
- Descriptor tail capacity is not part of the record.

## Implementation
- Add a C99 decoder that uses `memcpy` for each field and clears outputs
  for null or truncated input.
- Carry the float field as `uint32_t` bits through the decoder so parsing
  does not canonicalize NaN payloads or otherwise change the input pattern.
- Add a typed GL wrapper that checks host field widths and uses
  `glv3_get_guest_payload` for exactly 12 bytes.
- Remove unaligned typed-pointer reads and descriptor-sized fallback
  allocation from the handler.
- Preserve parameter-count guard, function ID, field order, program-name
  translation, GL dispatch and transport.

## Regression coverage
- Exact unaligned 12-byte input.
- Program/location/value field order.
- Signed location and exact raw 32-bit float pattern.
- Descriptor-tail capacity ignored.
- Truncated and null payload rejection with output clearing.
- Missing output pointer rejection for each decoded field.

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

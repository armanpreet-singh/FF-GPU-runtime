# Chunk 200 plan: bounded glProgramUniform1fv input

## Baseline

- Base branch: `main`
- Base commit: `70dda0aec2550abc2ae036efb59697e3d2be9ca4` (Chunk 199 merge, PR #153)
- Target: `FUNID_glProgramUniform1fv`, function ID 345.
- The neighboring `2fv`, `3fv` and `4fv` handlers remain separate follow-up work.

## Verified host record

The existing host decoder consumes an unprefixed record:

1. `GLuint program`
2. signed `GLint location`
3. signed `GLsizei count`
4. `count` consecutive 32-bit `GLfloat` values

The fixed header is 12 bytes. Meaningful payload size is
`12 + count * sizeof(GLfloat)`. Negative counts are invalid. Additional
descriptor capacity beyond the meaningful payload is not part of the record.

## Implementation

- Add QEMU-independent C99 sizing and layout helpers shared by the one-to-four
  component float-vector variants.
- Read only the fixed header with `memcpy` to compute exact required bytes,
  validating the component range, negative counts and checked prefix-plus-
  array arithmetic. Validate the full available payload separately.
- In the 1fv handler, materialize only the fixed header to obtain the count,
  then materialize only the validated full record.
- Copy float bytes into aligned host storage before OpenGL dispatch. Do not
  cast the guest payload to `GLfloat *`.
- Preserve function ID, parameter-count guard, field order, payload layout,
  program-ID translation and GL dispatch.

## Regression coverage

- Exact unaligned 12-byte header plus counted float array
- Program/location/count ordering and signed location
- Negative-zero, NaN and infinity raw bit patterns remain untouched
- Descriptor-tail capacity ignored
- Truncation, negative count, null input and missing output rejection
- Zero count with a header-only record
- Invalid component width and checked size arithmetic

## Validation gate

Require exact-head Express host-contract, MergeGuard and full Windows
Trinity/QEMU workflows to pass before merge. Verify post-merge Express
host-contract and full Windows Trinity/QEMU workflows separately.

These host-side checks do not prove the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

# Chunk 203 plan: bounded glProgramUniform4fv input

## Baseline

- Base branch: `main`
- Base commit: `0b46b7215d616582fee49615ce31550466fa7b73` (Chunk 202 merge, PR #156)
- Target: `FUNID_glProgramUniform4fv`, function ID 348.

## Verified host record

The current host handler consumes an unprefixed record:

1. `GLuint program`
2. signed `GLint location`
3. signed `GLsizei count`
4. `count * 4` consecutive 32-bit `GLfloat` values

The fixed header is 12 bytes. Required payload size is
`12 + count * 4 * sizeof(GLfloat)`. Negative counts are invalid. Extra
descriptor capacity beyond the meaningful record is ignored.

## Implementation

- Reuse `express_gpu_gl_program_uniform_fv_payload_required_bytes()` and
  `express_gpu_gl_program_uniform_fv_payload_layout()` from Chunk 200.
- Reuse `glv3_get_program_uniform_fv_params()` with component width 4.
- Replace the legacy unaligned typed-pointer reads, unchecked count
  multiplication, guest-buffer float pointer alias and descriptor-sized
  fallback allocation.
- Materialize only the validated payload and copy float bytes into aligned
  host storage before the existing `glProgramUniform4fv` dispatch.
- Preserve function ID, parameter-count guard, field order, payload layout,
  program-ID translation and GL dispatch.

## Regression coverage

- Unaligned 12-byte header and vec4 float array
- Program/location/count field order and signed location
- Negative-zero, NaN, positive/negative infinity, subnormal and finite patterns
- Exact required size and descriptor-tail ignoring
- Truncation and output clearing
- Negative count and zero count with a header-only payload

## Validation gate

Require exact-head Express host-contract, MergeGuard and full Windows
Trinity/QEMU workflows to pass before merge. Verify post-merge Express
host-contract and full Windows Trinity/QEMU workflows separately.

These host-side checks do not prove the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

# Chunk 156 plan: bounded glPointParameterxvOES payload

## Baseline

- Base branch: `main`
- Base commit: `ddf4585ade7356d84e008adc7eaab053aebd315c`
- Previous chunk: Chunk 155, merged through PR #109 with exact-head Express
  host-contract, MergeGuard and full Windows Trinity/QEMU workflows passed.
- The merge-push Express host-contract passed; the merge-push Windows
  Trinity/QEMU workflow was still running at plan creation.

## Scope

Harden only `FUNID_glPointParameterxvOES` (function ID 333).

The input is the existing packed sequence:

1. `GLenum pname`
2. pname-sized `GLfixed[]`

Reuse the existing bounded single-enum vector materializer, then copy the
validated fixed-point vector into aligned host storage before the existing
`glPointParameterxvOES` dispatch.

## Invariants

- Do not change the function ID, parameter order, parameter-count guard,
  transport layout or GL dispatch.
- Do not pass guest-provided unaligned storage directly to the GL driver.
- Do not allocate/copy the full descriptor as a fallback.
- Preserve pname sizing through the existing `gl_pname_size` table.
- Keep host-only test results distinct from proprietary guest ABI evidence.

## Validation

C99 contract tests cover unaligned three-value `GL_POINT_DISTANCE_ATTENUATION`,
scalar `GL_POINT_SIZE_MIN`, signed fixed-point bits, descriptor tails,
truncation, null input, overflow and missing outputs.

Required CI: branch-push Express host-contract, exact-head PR Express
host-contract, MergeGuard, full Windows Trinity/QEMU, then merge-push
Express host-contract and full Windows Trinity/QEMU.

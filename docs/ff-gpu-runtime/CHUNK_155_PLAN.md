# Chunk 155 plan: bounded glMaterialxvOES payload

## Baseline

- Base branch: `main`
- Base commit: `cda350fdd713166d9fdbb8e07a590f2259af2d4c`
- Previous chunk: Chunk 154, merged through PR #108 with host-contract,
  MergeGuard, Windows Trinity/QEMU and post-merge workflows passing.

## Scope

Harden only `FUNID_glMaterialxvOES` (function ID 331).

The input is the existing packed sequence:

1. `GLenum face`
2. `GLenum pname`
3. pname-sized `GLfixed[]`

Reuse the generic bounded two-enum vector materializer from Chunk 154.
Copy the validated vector into aligned host storage before invoking the
existing `glMaterialxvOES` dispatch.

## Invariants

- Do not change the function ID, parameter order, parameter-count guard,
  transport layout or GL dispatch.
- Do not pass guest-provided unaligned storage directly to the GL driver.
- Do not allocate/copy the full descriptor as a fallback.
- Preserve pname sizing through the existing `gl_pname_size` table.
- Keep host-only test results distinct from proprietary guest ABI evidence.

## Validation

C99 contract tests cover unaligned four-value `GL_AMBIENT_AND_DIFFUSE`,
scalar `GL_SHININESS`, the shared three-value `GL_SPOT_DIRECTION` sizing entry, signed fixed-point
bits, descriptor tails, truncation, null input, overflow and missing outputs. The three-value case tests the shared pname-size table only, not material API enum validity.

Required CI: branch-push Express host-contract, exact-head PR Express
host-contract, MergeGuard, full Windows Trinity/QEMU, then merge-push
Express host-contract and full Windows Trinity/QEMU.

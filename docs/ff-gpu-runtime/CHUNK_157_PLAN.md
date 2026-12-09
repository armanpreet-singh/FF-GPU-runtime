# Chunk 157 plan: bounded glClipPlanexOES payload

## Baseline

- Base branch: `main`
- Base commit: `d14d6d83d1c55a6445663e2bda1dbed02894554c`
- Previous chunk: Chunk 156, merged through PR #110. Exact-head Express
  host-contract, MergeGuard and full Windows Trinity/QEMU passed.
- Merge-push Express host-contract passed. Merge-push Windows Trinity/QEMU
  was still running when this plan was written.

## Scope

Harden only `FUNID_glClipPlanexOES` (function ID 326).

The input is a fixed 20-byte sequence:

1. `GLenum plane`
2. Four `GLfixed` equation elements

Use the bounded guest-payload materializer to acquire only these 20 bytes.
Validate the enum plus four-element vector through
`express_gpu_gl_enum_vector_payload_layout`, then copy the equation into
aligned host storage before the existing `glClipPlanexOES` dispatch.

## Invariants

- Do not change the function ID, parameter order, parameter-count guard,
  transport layout or GL dispatch.
- Do not pass guest-provided unaligned equation storage directly to GL.
- Do not allocate/copy the full descriptor as a fallback.
- Preserve four fixed-point equation values irrespective of pname sizing.
- Keep host-only test results distinct from proprietary guest ABI evidence.

## Validation

C99 tests cover unaligned input, plane enum preservation, all four signed
fixed-point values, descriptor tails, truncation, null input, overflow and
missing outputs.

Required CI: branch-push Express host-contract, exact-head PR Express
host-contract, MergeGuard, full Windows Trinity/QEMU, then merge-push
Express host-contract and full Windows Trinity/QEMU.

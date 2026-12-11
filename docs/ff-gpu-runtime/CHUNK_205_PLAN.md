# Chunk 205 plan: bounded glProgramUniformMatrix3fv input

## Baseline

- Main commit: `c03184048c8c5caf8d4e7c261fe0a38198db0837`.
- Previous chunk: PR #158 merged; exact-head Express host-contract,
  MergeGuard and full Windows Trinity/QEMU CI passed. Post-merge Express
  host-contract and full Windows Trinity/QEMU CI also passed.

## Scope

Harden only `FUNID_glProgramUniformMatrix3fv` (function ID 350).

The observed host record uses the 16-byte header already documented and
hardened for Matrix2fv:
- bytes 0..3: `GLuint program`;
- bytes 4..7: signed `GLint location`;
- bytes 8..11: signed `GLsizei count`;
- bytes 12..15: transpose slot, with the `GLboolean` value at byte 12.

The matrix data begins at byte 16 and contains nine `GLfloat` words per
matrix. Do not infer or modify guest producer behavior.

## Implementation

- Reuse the matrix-specific C99 checked sizing and layout helpers.
- Invoke the runtime materializer with component width nine.
- Require exact counted payload length, reject negative counts and ignore
  unused descriptor tail capacity.
- Copy float bytes into aligned host storage before dispatch.
- Preserve function ID, parameter-count guard, header, transpose slot,
  program translation, GL call and transport.
- Add tests for unaligned input, nine-float sizing, signed location,
  transpose, float bit patterns, tails, truncation and count edge cases.

## Validation gate

Require exact-head Express host-contract, MergeGuard and full Windows
Trinity/QEMU CI before merge. Inspect merge state and post-merge workflows
before marking the chunk complete.

Host-side tests do not establish Android guest ABI compatibility, Android
runtime behavior or physical GPU rendering.

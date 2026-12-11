# Chunk 206 plan: bounded glProgramUniformMatrix4fv input

## Baseline

- Main commit: `f3ffee4e0bcc66387b8c5613b72b0e807190e818`.
- Previous chunk: PR #159 merged; exact-head Express host-contract,
  MergeGuard and full Windows Trinity/QEMU CI passed. Post-merge Express
  host-contract passed; post-merge Windows Trinity/QEMU was still running at
  the Chunk 206 start checkpoint.

## Scope

Harden only `FUNID_glProgramUniformMatrix4fv` (function ID 351).

The observed host record retains the 16-byte matrix header:
- bytes 0..3: `GLuint program`;
- bytes 4..7: signed `GLint location`;
- bytes 8..11: signed `GLsizei count`;
- bytes 12..15: transpose slot, with `GLboolean` read from byte 12.

Matrix data begins at byte 16 and contains sixteen `GLfloat` words per
matrix. Do not infer or modify guest producer behavior.

## Implementation

- Reuse the matrix-specific C99 checked sizing and layout helpers.
- Invoke the runtime materializer with component width sixteen.
- Reject negative counts and truncated records; ignore descriptor tail
  capacity beyond the required payload.
- Copy float bytes into aligned host storage before dispatch.
- Preserve function ID, parameter-count guard, header, transpose slot,
  guest program translation, GL call and transport.
- Add tests for unaligned input, sixteen-float sizing, signed location,
  transpose, float bits, descriptor tails, truncation and count edge cases.

## Validation gate

Require exact-head Express host-contract, MergeGuard and full Windows
Trinity/QEMU CI before merge. Inspect merge state and post-merge workflows
before marking the chunk complete.

Host-side tests do not establish Android guest ABI compatibility, Android
runtime behavior or physical GPU rendering.

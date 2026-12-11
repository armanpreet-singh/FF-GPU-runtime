# Chunk 204 plan: bounded glProgramUniformMatrix2fv input

## Baseline

- Main commit: `2a9f12603cacbae7e24eab2620fdad05b59b3b00`.
- Previous work: PR #157 merged; exact-head Express host-contract,
  MergeGuard and full Windows Trinity/QEMU checks passed.
- Post-merge Express host-contract passed. Post-merge Windows Trinity/QEMU
  was still running when this chunk began.

## Scope

Harden only `FUNID_glProgramUniformMatrix2fv` (function ID 349).

The existing handler documents the observed 16-byte header:
- bytes 0..3: `GLuint program`;
- bytes 4..7: signed `GLint location`;
- bytes 8..11: signed `GLsizei count`;
- bytes 12..15: transpose slot, with the `GLboolean` value at byte 12.

The matrix data begins at byte 16 and has four `GLfloat` words per matrix.
The guest producer ABI is not available, so do not infer or change its
producer-side encoding beyond the layout directly observed in the host code.

## Implementation

- Add C99 checked sizing and layout helpers with a 16-byte fixed header.
- Reject null/short headers, negative counts and unsupported component widths.
- Ignore unused descriptor tail capacity while requiring the exact matrix data.
- Materialize the fixed header first, then the exact full record.
- Copy float bytes into aligned host storage before dispatch.
- Preserve function ID, parameter-count guard, field order, transpose slot,
  program translation, OpenGL dispatch and transport.
- Add tests for unaligned access, header/count sizing, signed location,
  transpose extraction, float bit patterns, tail capacity, truncation,
  negative and zero counts and output clearing.

## Validation gate

Require exact-head Express host-contract, MergeGuard and full Windows
Trinity/QEMU CI before merge. Inspect merge state and post-merge workflows
before marking the chunk complete.

Host-side checks do not prove Android guest ABI compatibility, Android
runtime behavior or physical GPU rendering.

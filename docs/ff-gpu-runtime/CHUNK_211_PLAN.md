# Chunk 211: bounded glProgramUniformMatrix3x4fv input

## Scope

Harden the Express host decoder for `FUNID_glProgramUniformMatrix3x4fv`
(function ID 356). Preserve the existing function ID, argument order,
16-byte host-observed header, program translation, OpenGL dispatch and
transport.

## Verified legacy record

- Four 32-bit header slots: program, signed location, signed count and a
  four-byte transpose slot whose first byte is the GLboolean value.
- Matrix values begin at byte offset 16.
- Each matrix contributes twelve 32-bit GLfloat values.
- The current legacy handler reads fields through potentially unaligned
  pointer casts and advances a 32-bit offset using an unchecked count-based
  expression.

## Implementation

Use `glv3_get_program_uniform_matrix_fv_params` with component width 12.
The shared path validates the fixed header and overflow-checked counted
payload extent, validates the descriptor capacity, and copies the values
into aligned host storage. Keep the original parameter-count guard and
`get_host_program_id` translation.

## Contract coverage

Add C99 checks for unaligned input, exact 16-byte-header plus
`count * 12 * sizeof(GLfloat)` sizing, signed location, transpose,
representative raw float bit patterns, descriptor tail capacity, truncated
payload rejection, output clearing, negative-count rejection and
zero-count header-only acceptance.

## Validation status

- [x] Implementation and contract test changes prepared.
- [x] Protocol, roadmap, status and handoff documentation updated.
- [ ] Exact-head Express host-contract CI.
- [ ] MergeGuard.
- [ ] Full Windows Trinity/QEMU CI.
- [ ] PR merge and post-merge CI.

The Android guest producer ABI and physical GPU/display behavior remain
unverified.

# Chunk 208 Plan: bounded glProgramUniformMatrix3x2fv payload

## Baseline
- Main commit: `dc7c7dad5146cd370681cb0839e92df989dfd0ec`.
- Previous chunk: PR #161, Chunk 207, function ID 352.
- Target: `FUNID_glProgramUniformMatrix3x2fv`, function ID 353.

## Observed host-side record
- Fixed header: 16 bytes.
- Fields: `GLuint program`, signed `GLint location`, signed `GLsizei count`,
  and a four-byte transpose slot whose first byte is `GLboolean`.
- Matrix data begins at byte offset 16.
- The inspected legacy handler sizes values as
  `count * sizeof(GLfloat) * 6`.

## Scope
- Reuse the Chunk 204 matrix C99 size/layout helper and runtime materializer
  with component width six.
- Replace unaligned casts, unchecked count arithmetic, direct guest value
  pointer aliasing and descriptor-sized fallback allocation.
- Preserve the function ID, parameter-count guard, record layout, transpose,
  program translation, GL dispatch and transport.
- Add C99 coverage for unaligned input, exact sizing, signed location,
  transpose, raw float words, descriptor tails, truncation, negative/zero
  counts and output clearing.

## Implementation checklist
- [x] Bounded runtime handler committed.
- [x] C99 contract tests committed.
- [x] Status, handoff, roadmap and graphics protocol documentation updated.
- [x] Seven-file branch diff reviewed with no unrelated paths.

## Validation gates
- [ ] Exact-head Express host-contract passes.
- [ ] MergeGuard passes.
- [ ] Full Windows Trinity/QEMU build and smoke CI passes.
- [ ] PR merges to main.
- [ ] Post-merge Express host-contract and Windows Trinity/QEMU pass.

## Boundary
This is host-side protocol hardening. It does not establish the proprietary
Android guest producer ABI, Android runtime compatibility, physical GPU
rendering or display routing.

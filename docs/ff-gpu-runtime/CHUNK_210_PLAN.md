# Chunk 210 Plan: bounded glProgramUniformMatrix4x2fv input

## Baseline
- Main commit: `74dc18cede63aa5e606072b695cff80548892d7d`.
- Previous chunk: PR #163, Chunk 209, function ID 354.
- Target: `FUNID_glProgramUniformMatrix4x2fv`, function ID 355.

## Observed host-side record
- Fixed header: 16 bytes.
- Fields: `GLuint program`, signed `GLint location`, signed `GLsizei count`,
  and a four-byte transpose slot whose first byte is `GLboolean`.
- Matrix data begins at byte offset 16.
- The inspected legacy handler sizes values as
  `count * sizeof(GLfloat) * 8`.

## Scope
- Reuse the Chunk 204 matrix C99 size/layout helper and runtime materializer
  with component width eight.
- Replace unaligned header/value casts, unchecked count arithmetic, direct
  guest value pointer aliasing and descriptor-sized fallback allocation.
- Preserve function ID, parameter-count guard, record layout, transpose,
  program translation, GL dispatch and transport.
- Add C99 coverage for unaligned input, exact eight-float sizing, signed
  location, transpose, raw float words, descriptor tails, truncation,
  negative/zero counts and output clearing.

## Implementation checklist
- [x] Bounded runtime handler uses the existing matrix materializer.
- [x] C99 contract tests cover the eight-float matrix record.
- [x] Status, handoff, roadmap and graphics protocol documentation updated.

## Validation gates
- [ ] Branch-push and exact-head Express host-contract pass.
- [ ] MergeGuard passes.
- [ ] Full Windows Trinity/QEMU build and smoke CI passes.
- [ ] Review the complete branch diff for unrelated paths.
- [ ] Merge the PR into `main`.
- [ ] Pass post-merge Express host-contract and Windows Trinity/QEMU.

## Boundary
This is host-side protocol hardening. It does not establish the proprietary
Android guest producer ABI, Android runtime compatibility, physical GPU
rendering or display routing.

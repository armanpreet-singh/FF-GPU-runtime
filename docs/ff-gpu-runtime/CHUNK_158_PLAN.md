# Chunk 158 plan: bounded fixed-point matrix payloads

## Baseline

- Base commit: `945857e822816a10a85c85d7466f671c2b239a99`.
- Previous chunk: Chunk 157 merged through PR #111.
- Exact-head Express host-contract, MergeGuard and full Windows Trinity/QEMU checks passed for Chunk 157.
- Merge-push Express host-contract passed; merge-push Windows Trinity/QEMU was running when this plan was recorded.

## Selected handlers

- `FUNID_glLoadMatrixxOES`, function ID 330.
- `FUNID_glMultMatrixxOES`, function ID 332.

Both handlers consume a 4x4 matrix of sixteen 32-bit `GLfixed` values. Their legacy paths cast guest memory directly to `const GLfixed *`, which is unsafe for unaligned payloads, and use a whole-descriptor fallback copy when a direct pointer is unavailable.

## Implementation

- Add `express_gpu_gl_fixed_vector_payload_layout` to validate an unprefixed fixed-width payload with overflow-safe extent calculation.
- Use the existing bounded guest-payload materializer to read exactly 64 bytes.
- Copy the complete matrix into aligned `GLfixed[16]` stack storage before calling the existing GL operation.
- Remove raw pointer casts, the legacy fallback allocation, and the stale `no_ptr_buf` path from both handlers.
- Preserve function IDs, parameter guards, matrix value order, dispatch calls and transport layout.

## Tests

Portable C99 contract checks cover unaligned input, all sixteen signed matrix values, ignored descriptor tails, truncated payloads, null input, multiplication overflow, invalid element width and missing size output.

## Validation

- Branch-push Express host-contract CI: pending.
- Exact-head PR Express host-contract, MergeGuard and full Windows Trinity/QEMU: pending.
- Merge-push Express host-contract and full Windows Trinity/QEMU: pending.

## Compatibility boundary

These tests validate the public host-side payload contract only. They do not prove the proprietary Android guest producer uses the same descriptor convention, nor do they verify Android runtime behavior, physical GPU rendering or target-application compatibility.

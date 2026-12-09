# Chunk 160 plan: bounded fixed-point clear-color input

## Baseline

- Base main commit: `975d48de4292e947119e7ebaca2122a7d5af975d`.
- Chunk 159 merged through PR #113 at the same commit.
- Chunk 159 exact-head Express, MergeGuard, full Windows Trinity/QEMU,
  merge-push Express and merge-push Windows workflows all passed.

## Selected handler

- `FUNID_glClearColorxOES`, function ID 248.
- Payload: four unprefixed 32-bit `GLfixed` values in RGBA order,
  totaling exactly 16 bytes.

The current handler decodes the values with raw guest-pointer casts and
uses a whole-descriptor fallback allocation when direct guest memory is
unavailable.

## Implementation

- Generalize the bounded fixed-point vector copy helper introduced for
  16-element matrices to accept any positive element count.
- Keep the matrix handlers using the same generalized helper with count 16.
- Decode clear color using four aligned stack `GLfixed` values.
- Preserve function ID, argument order, parameter-count guard, dispatch and
  transport layout.

## Tests

Portable C99 contract checks cover unaligned four-element input, RGBA
ordering, signed fixed-point value preservation, descriptor tail capacity,
truncation and null input. Existing generic validator tests continue to
cover overflow, invalid element width and missing output size.

## Validation

- Branch-push Express host-contract CI: pending.
- Exact-head PR Express host-contract and 12-target CTest: pending.
- MergeGuard: pending.
- Full Windows Trinity/QEMU PR CI: pending.
- Merge-push Express host-contract and full Windows Trinity/QEMU: pending.

## Compatibility boundary

These checks validate the host-side payload layout only. They do not prove
the proprietary Android guest producer ABI, Android runtime behavior,
physical GPU rendering or target-application compatibility. No guest
function ID, parameter ordering, transport layout or ABI assertion changes.

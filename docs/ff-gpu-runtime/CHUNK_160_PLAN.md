# Chunk 160 plan: bounded fixed-point clear-color input

## Baseline

- Base main commit: `975d48de4292e947119e7ebaca2122a7d5af975d`; merged main commit: `3204f9388bb812d9987a1fd1d22eb719f3b9f3f9`.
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

## Merge and validation

- PR [#114](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/114) merged at `3204f9388bb812d9987a1fd1d22eb719f3b9f3f9`.
- Branch-push Express host-contract runs [48338562856](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338562856), [48338575283](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338575283) and [48338582862](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338582862) passed.
- Exact-head PR Express host-contract [48338714917](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714917), MergeGuard [48338714924](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714924) and full Windows Trinity/QEMU [48338714690](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714690) passed.
- Merge-push Express host-contract [48340930345](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48340930345) passed. Merge-push full Windows Trinity/QEMU [48340930237](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48340930237) was still compiling at the latest check.

## Compatibility boundary

These checks validate the host-side payload layout only. They do not prove
the proprietary Android guest producer ABI, Android runtime behavior,
physical GPU rendering or target-application compatibility. No guest
function ID, parameter ordering, transport layout or ABI assertion changes.

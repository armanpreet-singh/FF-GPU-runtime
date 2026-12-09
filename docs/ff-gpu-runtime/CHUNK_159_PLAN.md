# Chunk 159 plan: bounded alpha-test fixed-point scalar input

## Baseline

- Base main head: `401598937937ca5ca14587bb9207cc1db69ab9db`.
- Latest merged feature: Chunk 158 through PR #112 at
  `07da029b42342e8aadb46e368c87f4b9a7a1639c`.
- Chunk 158 exact-head Express, MergeGuard, full Windows Trinity/QEMU and
  both merge-push workflows passed.

## Selected handler

- `FUNID_glAlphaFuncxOES`, function ID 247.
- Payload: exact 8-byte record containing `GLenum func` followed by
  `GLfixed ref`.

The current handler reads this packed record with raw guest-pointer casts
and allocates/copies the entire descriptor when a direct pointer is not
available. The fixed-point value may be negative and its bit pattern must
be preserved exactly.

## Implementation

- Reuse the existing `glv3_get_uint_uint_params` bounded materializer and
  alignment-safe `express_gpu_gl_two_uint_header_decode` implementation.
- Decode both 32-bit wire fields as unsigned bit containers, then copy the
  second field into aligned `GLfixed` storage with `memcpy`.
- Preserve function ID, parameter guard, field order, dispatch and
  transport layout. Do not introduce a new decoder for an existing layout.

## Tests

Portable C99 contract checks cover unaligned input, exact 8-byte extent,
descriptor tail capacity, truncation, null input, field ordering and
negative signed fixed-point bit preservation. Existing generic two-uint
checks continue to cover missing output pointers and output clearing.

## Validation

- Branch-push Express host-contract CI: pending.
- Exact-head PR Express host-contract and 12-target CTest: pending.
- MergeGuard: pending.
- Full Windows Trinity/QEMU PR CI: pending.
- Merge-push Express host-contract and full Windows Trinity/QEMU: pending.

## Compatibility boundary

These checks validate the public host-side decoder layout only. They do not
prove the proprietary Android guest producer ABI, Android runtime behavior,
physical GPU rendering or target-application compatibility. No guest
function ID, parameter ordering, transport layout or ABI assertion changes.

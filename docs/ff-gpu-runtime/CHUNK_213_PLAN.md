# Chunk 213: bounded glDrawTexiOES input

## Scope

Harden the Express host decoder for `FUNID_glDrawTexiOES` (function ID
364). Preserve the function ID, parameter guard, field order, host-observed
fixed record size and existing GL-special dispatch.

## Verified host record

The inspected legacy handler requires 36 bytes and reads:
- Five signed 32-bit values: x, y, z, width and height.
- Four 32-bit floating-point values: left_x, right_x, bottom_y and top_y.

The old code reads fields through potentially unaligned typed pointer casts.

## Implementation

- Add a C99 layout helper that validates the fixed 36-byte payload, copies
  all fields with `memcpy`, preserves the four float bit patterns and
  clears outputs on failure.
- Add a runtime wrapper that uses `glv3_get_guest_payload` to validate and
  materialize the 36-byte host-observed record before calling the layout
  helper. Convert raw float bits into aligned `GLfloat` objects using
  `memcpy`.
- Keep the existing parameter-count guard and
  `d_glDrawTexiOES_special` dispatch unchanged.
- Add a dedicated C99 contract test target and register it with CTest.

## Contract coverage

Unaligned input, all field values and order, float bit preservation,
descriptor tail capacity, truncated and null input, output clearing and
missing output pointers.

## Validation status

- [x] Implementation, C99 tests and CTest registration prepared.
- [x] Roadmap, status, handoff and protocol documentation updated.
- [ ] Branch-push and exact-head Express host-contract CI.
- [ ] MergeGuard.
- [ ] Full Windows Trinity/QEMU CI.
- [ ] PR merge and post-merge CI.

The Android guest producer ABI and physical GPU/display behavior remain
unverified.

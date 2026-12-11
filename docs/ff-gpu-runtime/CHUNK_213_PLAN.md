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
- Register the new runtime object in `hw/express-gpu/Makefile.objs` so the production Trinity/QEMU link includes the decoder.
- Add a dedicated C99 contract test target and register it with CTest.

## Contract coverage

Unaligned input, all field values and order, float bit preservation,
descriptor tail capacity, truncated and null input, output clearing and
missing output pointers.

## Validation status

- [x] Implementation, C99 tests, CTest registration and production Makefile object registration prepared.
- [x] Roadmap, status, handoff and protocol documentation updated.
- [x] First exact-head Express host-contract CI passed.
- [x] Diagnose the initial Windows link failure: the decoder object was absent from `hw/express-gpu/Makefile.objs`.
- [x] Register `express_gpu_gl_draw_tex_payload.o` in the Express GPU production object list.
- [x] Pass post-fix branch-push Express host-contract CI
  [48826108081](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826108081).
- [x] Pass exact-head Express host-contract CI
  [48826210871](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210871),
  MergeGuard [48826210644](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210644)
  and full Windows Trinity/QEMU
  [48826210642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210642).
- [x] Merge through [PR #167](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/167)
  at `0ecb2f1a687da1385ee5280fd91c03e2d5e510fc`.
- [x] Pass post-merge Express host-contract
  [48828711014](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711014).
- [ ] Complete post-merge Windows Trinity/QEMU
  [48828711068](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711068),
  which is still in progress at this checkpoint.

The Android guest producer ABI and physical GPU/display behavior remain
unverified.

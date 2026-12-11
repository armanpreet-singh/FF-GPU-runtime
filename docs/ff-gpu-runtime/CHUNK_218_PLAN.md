# Chunk 218: bounded glBufferSubData input

## Verified baseline

- Main baseline: Chunk 217 merge commit
  `cf0694390550567a317b6dc97c2077ae701566c2`, merged through
  [PR #171](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/171).
- Chunk 217 exact-head `build`, `host-contract` and `merge` checks passed.
  Post-merge Express host-contract run
  [48844277441](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48844277441)
  passed. The post-merge Windows Trinity/QEMU run
  [48844277523](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48844277523)
  was still running when this plan was written.

## Target and inspected host layout

- Target: `FUNID_glBufferSubData_custom`, function ID 372.
- Parameter guard: `PARA_NUM_MIN_glBufferSubData_custom` (2).
- The inspected host handler reads a fixed 20-byte header in this order:
  1. 32-bit `GLenum target`
  2. signed 64-bit `GLintptr offset`
  3. signed 64-bit `GLsizeiptr size`
- The upload bytes remain a separate second parameter at
  `all_para[1].data`.
- Existing host dispatch:
  `d_glBufferSubData_custom(opengl_context, target, offset, size, data)`.

## Implementation

- Add an alignment-safe C99 decoder using `memcpy` for all three fields.
- Reject null/truncated payloads and missing output pointers; clear any
  supplied outputs on failure and ignore descriptor-tail capacity.
- Add a typed runtime wrapper that checks the host GL field widths and
  materializes exactly 20 bytes through `glv3_get_guest_payload`.
- Replace direct typed-pointer reads and descriptor-sized fallback allocation
  in the legacy handler.
- Preserve function ID, parameter-count guard, field order, separate data
  parameter, dispatch and transport.
- Register the production decoder and a standalone CTest executable.
- Update the protocol-contract test inventory, status, roadmap and handoff.

## Regression coverage

- Unaligned exact-size input and field order.
- Negative and positive signed offset/size values, including `INT64_MIN`
  and `INT64_MAX`.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing target, offset and size output pointers.

## Compatibility boundary

This validates the inspected host-side byte layout only. It does not prove
the proprietary Android guest producer ABI, guest descriptor conventions,
Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

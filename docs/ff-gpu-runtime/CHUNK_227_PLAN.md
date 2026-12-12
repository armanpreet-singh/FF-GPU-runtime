# Chunk 227: bounded glPrintf input

## Verified baseline

- Latest merged main is Chunk 225 at
  `2c8275c90c13fb6e0a1d9beba690e91748d08cad`, through PR #179.
- Chunk 226 PR #180 merged into the Chunk 225 feature branch at
  `5baa664fab6770d5a44d4b7309b5ef36f57cd03c`, not directly into main.
- PR #181 integrates Chunk 226 into main from branch
  `chunk-226-bounded-tex-sub-image-3d`, head
  `b730d415b9c8721c73ea04ce5671c223d71c60ff`.
- Work branch: `chunk-227-bounded-gl-printf`, stacked on the Chunk 226
  integration branch. Do not merge Chunk 227 until PR #181 merges.

## Target and inspected host layout

- Target: `FUNID_glPrintf`, function ID 381.
- Parameter guard: `PARA_NUM_MIN_glPrintf` (2).
- The first parameter contains one signed 32-bit `GLint buf_len` field,
  exactly four bytes.
- The second parameter is a separate `Guest_Mem` allocation containing
  the output string. The handler passes this allocation to the existing
  `d_glPrintf` dispatch.
- The legacy helper allocates `buf_len` bytes and copies from that guest
  allocation. The new dispatcher therefore also validates the signed length
  and verifies it does not exceed `Guest_Mem.all_len`.

## Implementation

- Add a C99 decoder using `memcpy` for the one signed 32-bit field.
- Reject null/truncated payloads and a missing output pointer; clear the
  supplied output on failure and ignore descriptor-tail capacity.
- Add a length validator that accepts only positive lengths not exceeding
  the guest string allocation's `all_len`.
- Add a typed runtime wrapper that checks host `GLint` width and materializes
  exactly four bytes through `glv3_get_guest_payload`.
- Preserve function ID, two-parameter guard, independent second string
  parameter and `d_glPrintf` dispatch for valid lengths.
- Register the production decoder and standalone C99 CTest executable.
- Update workflow path filters, test inventory, status, roadmap, graphics
  protocol map and development handoff.

## Regression coverage

- Unaligned exact four-byte input and signed-value preservation.
- Signed `INT32_MIN` and `INT32_MAX` decoding.
- Ignoring bytes beyond the fixed header.
- Null and truncated input with output clearing.
- Missing output pointer rejection.
- Valid positive lengths, exact-capacity lengths, zero/negative lengths,
  and lengths exceeding the guest output capacity.

## Compatibility boundary

The implementation preserves the inspected host wire field and second
parameter for valid requests. It rejects invalid lengths that could otherwise
be converted to oversized host allocation sizes or exceed the guest memory
allocation. It does not establish the proprietary Android guest producer ABI,
Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

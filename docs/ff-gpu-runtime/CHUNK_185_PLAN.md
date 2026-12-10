# Chunk 185: bounded glRenderbufferStorageMultisampleEXT input

## Baseline

- Base branch: `main`
- Base commit: `99c4f2c0ddf3c5561d8eecf3a223e41248b9164f`
- Previous chunk: Chunk 184, merged through PR #138. Exact-head
  Express host-contract, MergeGuard, full Windows Trinity/QEMU and
  both post-merge workflows passed.
- Target: `FUNID_glRenderbufferStorageMultisampleEXT`, function ID 274.

## Verified host record

The handler consumes an unprefixed 20-byte record containing five
packed 32-bit fields in this order: GLenum target, signed GLsizei
samples, GLenum internalformat, signed GLsizei width, signed GLsizei
height. The legacy path reads these through typed pointer casts and
uses descriptor-sized fallback allocation.

The related `glTexStorage2DMultisample` decoder has an additional
GLboolean byte and is therefore not layout-compatible with this record.

## Implementation

- Add a dedicated C99 decoder for the exact five-field 20-byte record.
- Use `memcpy` for every field, preserving signed GLsizei values and
  avoiding unaligned reads.
- Reuse the bounded guest-payload capacity and scatter-read path to
  materialize exactly 20 bytes into aligned host locals.
- Preserve parameter-count guard, function ID, payload width, field
  order, dispatch and transport layout.

## Regression coverage

- Exact unaligned 20-byte input.
- Target/samples/internalformat/width/height field ordering.
- Negative and boundary signed values preserved.
- Ignored descriptor tail capacity.
- Truncation and null-payload rejection with all outputs cleared.
- Missing output pointer rejection for every field.

## Validation

The pull request must pass exact-head FF-GPU Express host-contract,
MergeGuard auto-merge and full Windows Trinity/QEMU checks.
Post-merge Express and full Windows workflows must also pass.

## Compatibility boundary

This preserves the current host decoder's byte-level behavior. It does
not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

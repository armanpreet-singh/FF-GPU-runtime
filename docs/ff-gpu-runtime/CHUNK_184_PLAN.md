# Chunk 184: bounded glOrthofOES six-float input

## Baseline

- Base branch: `main`
- Base commit: `841aaf1a400a085837447e24220c7bafa4270bdb`
- Previous chunk: Chunk 183, merged through PR #137. Exact-head
  Express host-contract, MergeGuard and full Windows Trinity/QEMU passed.
  Post-merge Express passed; post-merge Windows validation was still
  running when this chunk was prepared.
- Target: `FUNID_glOrthofOES`, function ID 273.

## Verified host record

The handler consumes an unprefixed 24-byte payload containing six
32-bit `GLfloat` values in this order: left, right, bottom, top, near,
far. The legacy path reads the fields through typed pointer casts and
uses descriptor-sized fallback allocation.

## Implementation

- Reuse Chunk 183's bounded `GLfloat` vector materializer, which
  validates and copies the exact fixed-width payload through the
  guest-payload capacity and scatter-safe read path.
- Preserve all six float bit patterns in aligned host storage.
- Preserve the parameter-count guard, function ID, 24-byte width,
  field order, dispatch and transport layout.

## Regression coverage

- Exact unaligned 24-byte input.
- Six distinct float bit patterns and left/right/bottom/top/near/far order.
- Ignored descriptor tail capacity.
- Truncation and null-payload rejection.
- Rejection of non-wire element width, zero count, overflow and missing
  required-size output.

## Validation

The pull request must pass exact-head FF-GPU Express host-contract,
MergeGuard auto-merge and full Windows Trinity/QEMU checks.
Post-merge Express and full Windows workflows must also pass.

## Compatibility boundary

This preserves the current host decoder's byte-level behavior. It does
not establish the proprietary Android guest producer ABI, Android
runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

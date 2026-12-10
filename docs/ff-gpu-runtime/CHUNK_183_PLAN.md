# Chunk 183: bounded glFrustumfOES six-float input

## Baseline

- Base branch: `main`
- Base commit: `bde4d519c641387d897a4837c0faa303be1c3aef`
- Previous chunk: Chunk 182, merged through PR #136. Exact-head
  Express host-contract, MergeGuard and full Windows Trinity/QEMU passed.
  Post-merge Express passed; post-merge Windows validation was still
  running when this chunk was prepared.
- Target: `FUNID_glFrustumfOES`, function ID 272.

## Verified host record

The handler consumes an unprefixed 24-byte payload containing six
32-bit `GLfloat` values in this order: left, right, bottom, top, near,
far. The legacy path reads the fields through typed pointer casts and
uses descriptor-sized fallback allocation.

## Implementation

- Add a bounded `GLfloat` vector materializer using the existing
  guest-payload capacity check and scatter-safe copy path.
- Validate the exact six-element, 32-bit fixed-width payload and ignore
  unused descriptor tail capacity.
- Copy bytes into aligned host storage with `memcpy` to preserve all
  floating-point bit patterns.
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

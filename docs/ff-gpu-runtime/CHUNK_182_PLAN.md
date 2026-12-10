# Chunk 182: bounded glDepthRangefOES near/far input

## Baseline

- Base branch: `main`
- Base commit: `72a070470eb900d767cd817388c7923a264fe4d3`
- Previous chunk: Chunk 181, merged through PR #135 with exact-head
  Express host-contract, MergeGuard, full Windows Trinity/QEMU and both
  post-merge workflows passing.
- Target: `FUNID_glDepthRangefOES`, function ID 271.

## Verified host record

The current handler consumes an unprefixed 8-byte payload containing
two 32-bit `GLclampf` values in near/far order. It currently reads both
fields through typed pointer casts after acquiring a direct guest pointer,
with descriptor-sized fallback allocation when no direct pointer exists.

## Implementation

- Reuse `glv3_get_uint_uint_params` for bounded materialization and
  alignment-safe decoding of the exact two-word header.
- Require both `GLclampf` values to match the 32-bit wire width.
- Copy near and far bits into aligned host values with `memcpy`.
- Preserve the existing parameter-count guard, function ID, near/far
  ordering, payload width, dispatch and transport layout.

## Regression coverage

- Exact unaligned 8-byte input.
- Near/far field ordering.
- Exact floating-point bit preservation through round-trip copies.
- Ignored descriptor tail capacity.
- Truncation and null-payload rejection with both outputs cleared.
- Missing first and second output pointer rejection.

## Validation

The pull request must pass exact-head FF-GPU Express host-contract,
MergeGuard auto-merge and full Windows Trinity/QEMU checks. Post-merge
Express and full Windows workflows must also pass.

## Compatibility boundary

This change preserves the current host decoder's byte-level behavior.
It does not establish the proprietary Android guest producer ABI,
Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

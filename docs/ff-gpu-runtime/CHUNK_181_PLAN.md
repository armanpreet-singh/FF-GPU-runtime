# Chunk 181: bounded glClearDepthfOES scalar input

## Objective

Harden `FUNID_glClearDepthfOES` (function ID 270) without changing the
guest-visible function ID, argument order, payload width, dispatch or
transport layout.

## Verified host record

The current host handler consumes one unprefixed 4-byte `GLclampf depth`
value. It currently obtains a direct guest pointer, falls back to a
descriptor-sized allocation and reads the scalar through a typed pointer
cast. The function ID and minimum parameter-count guard are declared in
`include/express-gpu/glv3_trans.h`.

## Implementation

- Reuse `glv3_get_uint_param`, which validates guest descriptor/scatter
  capacity and decodes one 32-bit field through the C99
  `express_gpu_gl_uint_header_decode` helper.
- Require `GLclampf` to match the 32-bit wire width.
- Copy the decoded bits into aligned `GLclampf` storage with `memcpy`.
- Remove the raw pointer cast and descriptor-sized fallback allocation
  from this handler only.
- Keep the existing parameter-count guard and `glClearDepthfOES` dispatch.

## Regression coverage

- Exact unaligned 4-byte scalar input.
- Exact 32-bit floating-point bit preservation through decode and
  round-trip copy.
- Extra descriptor capacity ignored.
- Truncated and null payloads rejected with decoded output clearing.
- Missing output pointer rejected.

## Validation

The pull request must pass exact-head FF-GPU Express host-contract,
MergeGuard auto-merge and full Windows Trinity/QEMU checks. Post-merge
Express and full Windows workflows must also be checked.

## Compatibility boundary

This change preserves the current host decoder's byte-level behavior.
It does not establish the proprietary Android guest producer ABI,
Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

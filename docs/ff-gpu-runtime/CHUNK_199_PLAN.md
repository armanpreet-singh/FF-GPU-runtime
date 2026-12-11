# Chunk 199 plan: bounded glProgramUniform4f input

## Scope

Harden `FUNID_glProgramUniform4f` (function ID 288) without changing the
guest-visible function ID, the existing parameter-count guard, the packed
field order, the 24-byte host record, guest-to-host program-name translation,
OpenGL dispatch or transport layout.

The unprefixed host record is six 32-bit words:

1. `GLuint program`
2. signed `GLint location`
3. four `GLfloat` bit patterns, in value0 through value3 order

## Implementation

- Add a C99 decoder that reads exactly 24 bytes using `memcpy`, preserving
  all four float values as raw `uint32_t` words.
- Add a typed wrapper that validates pointers and host field widths, uses
  bounded guest-payload materialization, and copies the decoded bit patterns
  into `GLfloat` outputs.
- Replace the legacy unaligned typed-pointer reads and descriptor-sized
  fallback allocation in the handler with the wrapper.
- Keep the existing program translation and `glProgramUniform4f` call.

## Regression coverage

- Exact unaligned 24-byte payload and field order.
- Signed location preservation.
- Negative zero, NaN payload, positive infinity and negative infinity bit
  preservation.
- Descriptor tail ignored.
- Truncated and null payload rejection with all outputs cleared.
- Rejection when any one of the six output pointers is null.

## Validation gate

Require exact-head Express host-contract, MergeGuard and full Windows
Trinity/QEMU workflows to pass before merge. After merge, verify the
post-merge Express host-contract and Windows Trinity/QEMU workflows.

These host-side checks do not prove the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

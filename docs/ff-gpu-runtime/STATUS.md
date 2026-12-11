# Project Status

**Development continuity:** See [DEVELOPMENT_HANDOFF.md](DEVELOPMENT_HANDOFF.md) for implementation history, validated CI runs and continuation instructions.

**Status date:** 2026-12-12

**Latest main:** Chunk 221, merge commit
`0746d50dd47cc80a4b3fcf875b83a819a74afea5`, merged through
[PR #175](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/175).
Exact-head Express host-contract
[48859490559](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490559),
MergeGuard
[48859490443](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490443)
and full Windows Trinity/QEMU build
[48859490338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48859490338)
passed. Post-merge Express host-contract
[48861408870](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408870)
passed. Post-merge Windows Trinity/QEMU
[48861408769](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48861408769)
is still in progress at the latest check.

**Latest merged chunk:** Chunk 221 bounded
`FUNID_glCompressedTexImage3D_without_bound` (function ID 375), decoding
the fixed 32-byte target/level/internalformat/width/height/depth/border/
imageSize header with alignment-safe C99 parsing and bounded guest-payload
materialization. The separate compressed-image data parameter, function ID,
parameter-count guard and GL dispatch remain unchanged.

**Current checkpoint:** Chunk 222 is active on
`chunk-222-bounded-compressed-tex-sub-image-3d`, based on
`0746d50dd47cc80a4b3fcf875b83a819a74afea5`. It hardens
`FUNID_glCompressedTexSubImage3D_without_bound` (function ID 376), replacing
the fixed 40-byte target/level/xoffset/yoffset/zoffset/width/height/depth/
format/imageSize header's legacy direct typed-pointer reads and
descriptor-sized fallback allocation with an alignment-safe C99 decoder and
bounded guest-payload materialization. The separate compressed image data
parameter, function ID, parameter-count guard and existing GL dispatch remain
unchanged.

**Validation:** Chunk 222 implementation is in progress on its feature branch.
The host-contract CTest target and Windows Trinity/QEMU build must pass on the
exact PR head before merge. Post-merge validation for Chunk 221 remains
pending its Windows Trinity/QEMU workflow above.

Host-side checks do not establish the proprietary Android guest producer
ABI, Android runtime behavior, physical GPU rendering, display routing or
target-application compatibility.

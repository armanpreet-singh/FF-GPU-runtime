# Project Status

**Development continuity:** See [DEVELOPMENT_HANDOFF.md](DEVELOPMENT_HANDOFF.md) for the full roadmap, implementation history, validated CI runs, local commands, blockers and continuation prompt.

**Status date:** 2026-12-09

**Latest merged main:** Chunk 158, merge commit
`07da029b42342e8aadb46e368c87f4b9a7a1639c`, merged through
[PR #112](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/112).
Exact-head Express host-contract [48325244636](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244636),
MergeGuard [48325245005](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325245005)
and full Windows Trinity/QEMU [48325244697](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244697)
passed. Merge-push Express host-contract
[48326988120](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988120)
and full Windows Trinity/QEMU
[48326988089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988089)
both passed.

**Latest completed chunk:** Chunk 158 hardened
`FUNID_glLoadMatrixxOES` (function ID 330) and
`FUNID_glMultMatrixxOES` (function ID 332), using bounded exact 64-byte
guest-payload materialization and aligned matrix copies. PR #112 is merged.
The 12/12 CTest target run and both post-merge workflows passed.

**Next chunk candidate:** Chunk 159 should continue the fixed-point scalar
marshalling audit in `hw/express-gpu/glv3_trans.c`. A suitable first scope
is the fixed 8-byte `FUNID_glAlphaFuncxOES` record
(`GLenum func + GLfixed ref`), after confirming it remains unbounded at the
current main head. Preserve function ID, field order, parameter-count guard,
dispatch and transport layout; add operation-specific C99 tests. Check the
exact source and ABI constants before implementation.

The proprietary guest producer ABI, Android runtime, physical GPU rendering,
display-route validation and target-application compatibility remain
unverified.


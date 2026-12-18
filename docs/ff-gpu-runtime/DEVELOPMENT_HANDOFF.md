## 0. Current checkpoint: Chunk 249 development (2026-12-16)

- Latest integrated main: Chunk 248, PR [#203](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/203), merge commit `774b49d2c17b39a9a6ecb7feaa783966de7ac133`.
- Chunk 248 exact-head Express host-contract [49638169796](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49638169796), MergeGuard [49638169730](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49638169730) and Windows Trinity/QEMU [49638169767](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49638169767) all passed.
- Post-merge main Express host-contract [49639839727](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49639839727) and Windows Trinity/QEMU [49639839566](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49639839566) both passed.
- Active branch: `chunk-249-bounded-egl-get-display-payload`, based on Chunk 248 merge commit `774b49d2c17b39a9a6ecb7feaa783966de7ac133`.
- Chunk 249 target: `FUNID_eglGetDisplay` (function ID 10030, one-parameter guard). The inspected handler consumes one fixed 16-byte record: 64-bit `EGLNativeDisplayType` at offset 0, followed by 64-bit guest `EGLDisplay` at offset 8.
- Chunk 249 replaces both unaligned typed reads and full-descriptor temporary allocation with an alignment-safe C99 `memcpy` decoder and fixed-prefix materialization through `egl_get_guest_payload`. The wrapper validates declared length, `Guest_Mem.all_len` and aggregate scatter/gather capacity, then verifies native-display, EGL-display and pointer widths before restoring the values.
- The existing function ID, one-parameter guard, field order and `d_eglGetDisplay` dispatch remain unchanged. The standalone C99 contract test covers unaligned input, exact and oversized descriptor lengths, ordering, zero/high-bit values, truncation and invalid pointers. Exact-head Windows CI is pending; do not record it as passed until the workflows complete.
- This is host-side input-boundary hardening only. It does not establish the proprietary Android guest producer ABI, Android runtime behavior or physical GPU rendering.

## Historical checkpoint: Chunk 248 (2026-12-16)

- PR [#203](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/203) merged Chunk 248 into main at `774b49d2c17b39a9a6ecb7feaa783966de7ac133`.
- Exact-head Express host-contract [49638169796](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49638169796), MergeGuard [49638169730](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49638169730) and Windows Trinity/QEMU [49638169767](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49638169767) passed.
- Post-merge main Express host-contract [49639839727](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49639839727) and Windows Trinity/QEMU [49639839566](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49639839566) passed.
- Chunk 248 hardens `FUNID_eglIamComposer` (function ID 10029), preserving its one-parameter contract, call-metadata process ID source and `d_eglIamComposer` dispatch while bounding its fixed eight-byte input record.

## Historical checkpoint: Chunk 247 (2026-12-16)

- PR [#202](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/202) merged Chunk 247 into main at `2f246247a5051424ffbb63cb175e2c8d473cd25e`.
- Exact-head MergeGuard [49634556640](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49634556640), Express host-contract [49634556748](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49634556748) and Windows Trinity/QEMU [49634556855](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49634556855) passed.
- Chunk 247 hardens `FUNID_eglTerminate` (function ID 10028), preserving its one-parameter contract and `d_eglTerminate` dispatch while bounding its fixed eight-byte input record.

## Historical checkpoint: Chunk 246 (2026-12-16)

- PR [#201](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/201) merged Chunk 246 into main at `867878b6868e2802567cf5e2208b0cd924fc87b6`.
- Exact-head Express host-contract [49628189680](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49628189680), MergeGuard [49628189648](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49628189648) and Windows Trinity/QEMU [49628189880](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49628189880) passed.
- Chunk 246 hardens `FUNID_eglDestroySurface` (function ID 10027), preserving the existing false return for unknown handles and deferred destruction of current surfaces while bounding its 16-byte input record.

## Historical checkpoint: Chunk 245 (2026-12-15)

- PR [#200](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/200) merged Chunk 245 into main at `8dfb0a695986dcce683ee7adbc072fb97df24b2e`.
- Exact-head MergeGuard [49602730893](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49602730893), Express host-contract [49602731064](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49602731064) and Windows Trinity/QEMU [49602731003](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49602731003) passed.
- Chunk 245 hardens `FUNID_eglDestroyContext` (function ID 10026), preserving the existing backend context-map removal behavior while bounding its fixed 16-byte input record.

## Historical checkpoint: Chunk 244 (2026-12-15)

- PR [#199](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/199) merged Chunk 244 into main at `2eb565971dbf734fd0625fea2c1db801d1dc86dd`.
- Exact-head MergeGuard [49598904488](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49598904488), Express host-contract [49598904593](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49598904593) and Windows Trinity/QEMU [49598904412](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49598904412) passed.
- Chunk 244 hardens `FUNID_eglGetSyncAttrib` (function ID 10019), including its packed 20-byte input and 12-byte output records, with bounded C99 decoding/encoding and capacity validation.

## Historical checkpoint: Chunk 239 (2026-12-15)

- PR [#194](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/194) merged Chunk 239 into main at `8735e372dfd4437ba04db2d0fa85264875eeadce`.
- Exact-head Express host-contract [49566799902](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49566799902), MergeGuard [49566799966](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49566799966) and Windows Trinity/QEMU [49566800081](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49566800081) passed. Post-merge Express host-contract [49569199260](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49569199260) and Windows Trinity/QEMU [49569199405](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49569199405) passed.
- Chunk 239 hardens the packed 12-byte `FUNID_eglQueueBuffer` (function ID 10043) record, preserving the existing one-parameter contract and `d_eglQueueBuffer` dispatch.

## Historical checkpoint: Chunk 237 (2026-12-15)

- PR [#192](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/192) merged Chunk 237 into main at `2c76d0d181b7059952f34086173a6846d8f31625`.
- Exact-head Express host-contract [49550257985](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49550257985), MergeGuard [49550257906](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49550257906) and Windows Trinity/QEMU [49550258099](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49550258099) passed. Post-merge Express host-contract [49552318342](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49552318342) and Windows Trinity/QEMU [49552318450](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49552318450) passed.
- Chunk 237 hardens the fixed 12-byte `FUNID_glTexBuffer` (function ID 407) record with an alignment-safe C99 decoder and exact bounded guest-payload materialization. The field order, guest buffer translation and DSA/non-DSA dispatch remain unchanged.

## Historical checkpoint: Chunk 236 (2026-12-15)

- PR [#191](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/191) merged Chunk 236 into main at `5ee5c02065397452ec11a33575373b36d92f0029`.
- Exact-head Express host-contract [49547191971](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49547191971), MergeGuard [49547191717](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49547191717), Windows Trinity/QEMU [49547191826](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49547191826) and post-merge Express host-contract [49548880170](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49548880170) passed. Post-merge Windows Trinity/QEMU [49548879532](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49548879532) was still running at the latest check.
- Chunk 236 hardens the fixed eight-byte signed `GLintptr` payload for `FUNID_glDispatchComputeIndirect` (function ID 394), preserving negative and boundary offsets for the existing OpenGL dispatch.

## Historical checkpoint: Chunk 235 (2026-12-15)

- PR [#190](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/190) merged Chunk 235 into main at `1b278c4c60afef0a9c9b28ccfc33b36f36f35677`.
- Exact-head Express host-contract [49543704312](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49543704312), MergeGuard [49543704503](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49543704503) and Windows Trinity/QEMU [49543704106](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49543704106) passed. Post-merge Express host-contract [49546278119](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49546278119) passed; post-merge Windows Trinity/QEMU [49546278231](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49546278231) was still running at the latest check.
- Chunk 235 hardens the fixed 12-byte `FUNID_glDispatchCompute` (function ID 393) header using an alignment-safe C99 decoder and exact bounded payload materialization. X/Y/Z ordering and the original GL dispatch are unchanged.

## Historical checkpoint: Chunk 234 (2026-12-15)

- PR [#189](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/189) merged Chunk 234 into main at `25fad170c5bb8bc9ff85a00b2372c759e0e930c8`.
- Exact-head Express host-contract [49537203607](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49537203607), MergeGuard [49537203661](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49537203661) and Windows Trinity/QEMU [49537203553](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49537203553) passed. Post-merge Express host-contract [49539619481](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49539619481) and Windows Trinity/QEMU [49539619321](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49539619321) passed.
- Chunk 234 hardens the packed 25-byte `FUNID_glBindImageTexture` (function ID 388) record with alignment-safe decoding and exact bounded payload materialization. Its ABI field order and texture-ID translation are unchanged.

## Historical checkpoint: Chunk 233 (2026-12-14)

- PR [#188](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/188) merged Chunk 233 into main at `8a643e88e2b4f1bd8c944759c2971373339ba0a5`.
- Exact-head Express host-contract [49223935260](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49223935260), MergeGuard [49223935278](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49223935278), and Windows Trinity/QEMU [49223935281](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49223935281) passed. Post-merge main host-contract [49225041925](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49225041925) and Windows Trinity/QEMU [49225041931](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49225041931) passed.
- Chunk 233 bounds host program metadata snapshot sizing, serialization and saved-snapshot readback for the existing program-data protocol. The guest-visible metadata layout and function IDs remain unchanged.

## Historical checkpoint: Chunk 231 (2026-12-13)

- PR [#186](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/186) merged Chunk 231 into main at `0e80ea72f54984a65c178d34eeebe9f6dd476f21`.
- Exact-head Express host-contract [49091039472](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49091039472), Windows Trinity/QEMU [49091039577](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49091039577) and MergeGuard [49091039459](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49091039459) passed. Post-merge main host-contract [49092047037](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49092047037) and Windows Trinity/QEMU [49092046997](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49092046997) passed.
- Chunk 231 hardens `FUNID_glGetStaticValues` (function ID 385 plus its operation flag), validates the first guest output descriptor against the bounded host snapshot size, and prevents fall-through into `glGetProgramData`.

## Historical checkpoint: Chunk 230 (2026-12-13)

- PR [#185](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/185) merged Chunk 230 into main at `08e97d8bb558e12ae52125598e23d875ebf6261f`.
- Exact-head Express host-contract [49087186098](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49087186098), Windows Trinity/QEMU [49087186274](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49087186274) and MergeGuard [49087186149](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49087186149) passed. Post-merge main host-contract [49088136083](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49088136083) and Windows Trinity/QEMU [49088136219](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49088136219) passed.
- Chunk 230 hardens `FUNID_glReadGraphicBuffer` (function ID 384 plus its operation flag) by reusing Chunk 229's 36-byte header decoder and validating both mapped and padded guest-output extents before readback.

## Historical checkpoint: Chunk 229 (2026-12-12)

- PR #184 integrated Chunk 228 and Chunk 229 into main at `7efe504d520c9cf3a137ffeb69d641e972d4d886`.
- Exact-head Express host-contract [49023131544](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49023131544), Windows Trinity/QEMU [49023131745](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49023131745) and MergeGuard [49023131639](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49023131639) passed.
- Post-merge main Express host-contract [49024476702](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49024476702) and Windows Trinity/QEMU [49024476638](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/49024476638) passed.
- Chunk 229 hardens `FUNID_glGraphicBufferData` (function ID 383), the fixed 36-byte header and the separate pixel-data input allocation. It checks both the mapped GL extent and final padded guest source-read extent.

## Historical checkpoint: Chunk 228 (2026-12-12)

- PR #183 was merged into the Chunk 227 feature branch; its code was subsequently integrated into main through PR #184.
- Chunk 228 hardens `FUNID_glBindEGLImage` (function ID 382) with alignment-safe decoding of its fixed 28-byte record.
## Historical checkpoint: Chunk 227 (2026-12-12)

- PR #182 merged Chunk 227 into main at `04da0f600062ade7ff77c86ef54c8c5af9516443`.
- Chunk 227 hardens function ID 381 with alignment-safe C99 decoding of the four-byte signed length and rejects lengths outside the separate second output allocation.
- Main push validation for that merge, Express host-contract [48958871369](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48958871369) and Windows Trinity/QEMU [48958871567](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48958871567), passed.

## Historical checkpoint: Chunk 226 (2026-12-12)

- Implementation commit `8ff5205b10ced2d739cc6b60b3c58abdb0112148`,
  merged through PR [#180](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/180)
  as `5baa664fab6770d5a44d4b7309b5ef36f57cd03c`. It merged into the
  Chunk 225 feature branch, not main. PR #181 is the explicit main
  integration step.
- PR-head Express host-contract [48953851813], MergeGuard [48953851812],
  push host-contract [48953824054] and merged-feature-branch push
  host-contract [48955804649] passed.
- It hardens function ID 380 with bounded decoding of the 44-byte
  target/level/xoffset/yoffset/zoffset/width/height/depth/format/type/buf_len
  record and preserves the separate pixel-data parameter.

## Historical checkpoint: Chunk 225 (2026-12-12)

- PR [#179](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/179)
  merged into main at `2c8275c90c13fb6e0a1d9beba690e91748d08cad`.
- Exact-head Express host-contract [48953514911], MergeGuard [48953514914],
  Windows Trinity/QEMU [48953514918] and push host-contract [48953503632]
  passed. Post-merge Express host-contract [48954467130] and Windows
  Trinity/QEMU [48954467239] passed.
- It hardens function ID 379 with bounded decoding of the 36-byte
  target/level/xoffset/yoffset/width/height/format/type/buf_len record and
  preserves the separate pixel-data parameter.

## Historical checkpoint: Chunk 224 (2026-12-12)

- PR [#178](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/178)
  merged at `cf2ae74c7c96295405f86788984a98ffe7b68a7b`.
- PR-head Express host-contract [48951969691], full Windows Trinity/QEMU
  [48951969726] and MergeGuard [48951969711] passed. Post-merge Express
  host-contract [48952960508] and Windows Trinity/QEMU [48952960484] passed.
- It hardens function ID 378 with bounded decoding of the 40-byte
  target/level/internalformat/width/height/depth/border/format/type/buf_len
  record and preserves the separate pixel-data parameter.

## Historical checkpoint: Chunk 223 (2026-12-12)

- PR [#177](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/177)
  merged at `a9e9be04a5c71ed2fb8b2b84340dc7c720665cbc`.
- PR-head Express host-contract [48950047126], full Windows Trinity/QEMU
  [48950046964] and MergeGuard [48950046911] all passed.
- Post-merge Express host-contract [48950789250] passed. Post-merge Windows
  Trinity/QEMU [48950789171] was still running at the Chunk 224 start check.
- It hardened `FUNID_glTexImage2D_without_bound` (function ID 377) with
  alignment-safe decoding of the 36-byte nine-field header while preserving
  the separate pixel-data parameter.

## Historical checkpoint: Chunk 222 (2026-12-12)

- PR [#176](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/176)
  merged at `5e76ca61d5a95f821aa64d933f8a8fa481706084`.
- Post-merge Express host-contract [48864904989] and full Windows
  Trinity/QEMU [48864904878] both passed.
- It hardened `FUNID_glCompressedTexSubImage3D_without_bound` (function
  ID 376) with bounded decoding of the 40-byte ten-field header while
  preserving the separate compressed-data parameter.

## Historical checkpoint: Chunk 221 (2026-12-12)

- PR [#175](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/175)
  merged at `0746d50dd47cc80a4b3fcf875b83a819a74afea5`.
- Exact-head Express host-contract [48859490559], MergeGuard [48859490443]
  and Windows Trinity/QEMU [48859490338] passed.
- Post-merge Express host-contract [48861408870] passed. Post-merge Windows
  Trinity/QEMU [48861408769] was in progress at the latest checkpoint.
- It hardened `FUNID_glCompressedTexImage3D_without_bound`
  (function ID 375) with a bounded 32-byte decoder and kept compressed
  image data in the separate second parameter.

## Historical checkpoint: Chunk 220 (2026-12-12)

- PR [#174](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/174)
  merged at `d86754ec3359149fc9c4c0a0b4ad7d4ffe56d783`.
- Exact-head Express host-contract [48853676274], MergeGuard [48853676470]
  and full Windows Trinity/QEMU [48853676299] passed.
- Post-merge Express host-contract [48856041920] and Windows Trinity/QEMU
  [48856041829] passed.
- It hardened `FUNID_glCompressedTexSubImage2D_without_bound`
  (function ID 374) with a bounded 32-byte decoder and kept compressed
  image data in the separate second parameter.

## Historical checkpoint: Chunk 219 (2026-12-12)

- PR [#173](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/173)
  merged at `6a6ba94856305372c762b502b686f1bfe313a646`.
- Exact-head Express host-contract [48849823876], MergeGuard [48849823976]
  and full Windows Trinity/QEMU [48849824114] passed.
- Post-merge Express host-contract [48851559140] passed; post-merge Windows
  Trinity/QEMU [48851558931] also passed by the Chunk 220 checkpoint.
- It hardened `FUNID_glCompressedTexImage2D_without_bound` (function
  ID 373) with a bounded 28-byte decoder and kept image data in the separate
  second parameter.

point: Chunk 218 (2026-12-11)

- PR [#172](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/172)
  merged at `0a72cccc96037ac636e28e4fa59a547e6a5b7d02`.
- Exact-head host-contract [48846440034], MergeGuard [48846440126] and
  full Windows Trinity/QEMU [48846440110] passed.
- Post-merge Express host-contract [48849068530] passed; post-merge Windows
  Trinity/QEMU [48849068601] was still running at the Chunk 219 checkpoint.
- It hardened `FUNID_glBufferSubData_custom` (function ID 372) with a
  bounded 20-byte target/offset/size decoder and kept upload data as the
  separate second parameter.

## Historical checkpoint: Chunk 207 (2026-12-11)

- PR [#161](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/161)
  merged at `dc7c7dad5146cd370681cb0839e92df989dfd0ec`.
- Exact-head Express host-contract [48798921870], MergeGuard [48798921901]
  and full Windows Trinity/QEMU [48798921833] all passed.
- Post-merge Express host-contract [48800995642] passed; post-merge Windows
  Trinity/QEMU [48800995626] was still in progress at the Chunk 208 start
  check.
- It hardened `FUNID_glProgramUniformMatrix2x3fv` (function ID 352) with
  the bounded matrix helpers at component width six.

## Historical checkpoint: Chunk 206 (2026-12-11)

- PR [#160](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/160)
  merged at `df65a2f4c19424f12930ee1db0278d6a1c4b3005`.
- Exact-head Express host-contract [48795479299], MergeGuard [48795479188]
  and full Windows Trinity/QEMU [48795479310] passed.
- Post-merge Express host-contract [48797772206] passed; post-merge Windows
  Trinity/QEMU [48797772147] was still running at the Chunk 207 start check.
- It hardened `FUNID_glProgramUniformMatrix4fv` (function ID 351) using
  the bounded matrix payload helpers with component width sixteen.

## Historical checkpoint: Chunk 205 (2026-12-11)

- PR [#159](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/159)
  merged at `f3ffee4e0bcc66387b8c5613b72b0e807190e818`.
- Exact-head Express host-contract [48792327618], MergeGuard [48792327855]
  and full Windows Trinity/QEMU [48792327689] passed.
- Post-merge Express host-contract [48793757653] passed; post-merge Windows
  Trinity/QEMU [48793757648] was still running at the Chunk 206 start check.
- It hardened `FUNID_glProgramUniformMatrix3fv` (function ID 350) using
  the bounded matrix payload helpers with component width nine.

## Historical checkpoint: Chunk 204 (2026-12-11)

- PR [#158](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/158)
  merged at `c03184048c8c5caf8d4e7c261fe0a38198db0837`.
- Exact-head Express host-contract [48782721946], MergeGuard [48782721882]
  and full Windows Trinity/QEMU [48782722011] passed.
- Post-merge Express host-contract [48784939756] and full Windows
  Trinity/QEMU [48784939765] also passed.
- It hardened `FUNID_glProgramUniformMatrix2fv` (function ID 349) using
  the bounded 16-byte-header matrix payload helper with component width four.

## Historical checkpoint: Chunk 203 (2026-12-11)

- PR [#157](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/157)
  merged at `2a9f12603cacbae7e24eab2620fdad05b59b3b00`.
- Exact-head Express host-contract [48780063207], MergeGuard [48780063115]
  and full Windows Trinity/QEMU [48780063109] passed.
- Post-merge Express host-contract [48782076956] passed; post-merge Windows
  Trinity/QEMU [48782076959] was still running at the Chunk 204 start check.
- It hardened `FUNID_glProgramUniform4fv` (function ID 348) using the
  bounded counted-vector helper with component width four.

## Historical checkpoint: Chunk 202 (2026-12-11)

- PR [#156](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/156)
  merged at `0b46b7215d616582fee49615ce31550466fa7b73`.
- Exact-head Express host-contract [48777479788], MergeGuard [48777479894]
  and full Windows Trinity/QEMU [48777479800] passed.
- It hardened `FUNID_glProgramUniform3fv` (function ID 347) using the
  bounded counted-vector helper with component width 3.


## Historical checkpoint: Chunk 201 (2026-12-11)

- PR [#155](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/155)
  merged at `03a2799130541b50f4d70a0256247c27797fc5bc`.
- Exact-head Express host-contract [48775201548], MergeGuard [48775201580]
  and full Windows Trinity/QEMU [48775201539] passed.
- It hardened `FUNID_glProgramUniform2fv` (function ID 346) using the
  bounded counted-vector helper with component width 2.


## Historical checkpoint: Chunk 199 (2026-12-11)

- PR [#153](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/153)
  merged at `70dda0aec2550abc2ae036efb59697e3d2be9ca4`.
- Exact-head Express host-contract [48764293424], MergeGuard [48764293117]
  and full Windows Trinity/QEMU [48764293082] passed. Post-merge Express
  [48766419626] and full Windows Trinity/QEMU [48766419638] also passed.
- It hardened `FUNID_glProgramUniform4f` (function ID 288) using a bounded
  24-byte decoder that preserves all four raw 32-bit GLfloat patterns.


## Historical checkpoint: Chunk 198 (2026-12-11)

- PR [#152](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/152)
  merged at `5a65d597184deabb5d2310960007c1e95c9d06da`.
- Exact-head Express host-contract [48760343700], MergeGuard [48760343627]
  and full Windows Trinity/QEMU [48760343676] passed.
- Post-merge Express [48761606892] and full Windows Trinity/QEMU
  [48761606939] passed.
- It hardened `FUNID_glProgramUniform3f` (function ID 287) with bounded
  20-byte decoding that preserves three raw 32-bit float representations.


## Historical checkpoint: Chunk 197 (2026-12-11)

- PR [#151](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/151)
  merged at `41e9df2e3c7e79a18a00ec67c08a06f5c86d8ac3`.
- Exact-head Express host-contract [48757560954], MergeGuard
  [48757560943] and full Windows Trinity/QEMU [48757560810] passed.
- Post-merge Express host-contract [48759247848] passed. Post-merge full
  Windows Trinity/QEMU [48759247844] was still running when Chunk 198 began.
- It hardens `FUNID_glProgramUniform2f` (function ID 286) with bounded
  16-byte decoding of program, signed location and two raw 32-bit GLfloat
  representations, preserving program-name translation and GL dispatch.

## Historical checkpoint: Chunk 196 (2026-12-11)

- PR [#150](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/150)
  merged at `46a3d74c476c603b8cd60d517b73dd4b49679983`.
- Exact-head Express host-contract [48754713358], MergeGuard
  [48754713396] and full Windows Trinity/QEMU [48754713657] passed.
- Post-merge Express host-contract [48756846169] passed. Post-merge full
  Windows Trinity/QEMU [48756846425] was still running when Chunk 197 began.
- It hardens `FUNID_glProgramUniform1f` (function ID 285) with bounded
  12-byte decoding of program, signed location and one raw 32-bit GLfloat
  representation, preserving program-name translation and GL dispatch.

## Historical checkpoint: Chunk 195 (2026-12-11)

- PR [#149](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/149)
  merged at `4d10b6fb44d872e31b3a17d657b7cb681447c2f4`.
- Branch-push Express host-contract [48752057298], PR-head Express
  host-contract [48752093265], MergeGuard [48752093281] and full Windows
  Trinity/QEMU [48752093378] passed.
- Post-merge Express host-contract [48753453890] passed. Post-merge full
  Windows Trinity/QEMU [48753453984] was still running at the latest check.
- It hardens `FUNID_glProgramUniform4ui` (function ID 284) with bounded
  24-byte decoding of program, signed location and four unsigned values,
  preserving full value bits, guest-to-host program translation and GL
  dispatch.

## Historical checkpoint: Chunk 194 (2026-12-11)

- PR [#148](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/148)
  merged at `c5e39ea9c16d7bc696c87554aa03b7e240d47ea0`.
- Exact-head Express host-contract [48749524822], MergeGuard [48749524946]
  and full Windows Trinity/QEMU [48749524835] passed.
- Post-merge Express host-contract [48751133233] passed; post-merge Windows
  Trinity/QEMU [48751133279] was still running when Chunk 195 began.
- It hardens `FUNID_glProgramUniform3ui` (function ID 283) with bounded
  20-byte decoding of program, signed location and three unsigned values,
  preserving full value bits, program-ID translation and GL dispatch.

## Historical checkpoint: Chunk 193 (2026-12-11)



- Verified `main` baseline: `fdca444a296d7fdb418aae8db2a5107f265fc963`,
  with Chunk 192 merged through
  [PR #146](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/146).
- Chunk 192 exact-head Express host-contract
  [48743437998](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48743437998),
  MergeGuard
  [48743437942](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48743437942)
  and full Windows Trinity/QEMU
  [48743438023](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48743438023)
  passed. Post-merge Express host-contract
  [48745003941](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48745003941)
  passed; post-merge full Windows Trinity/QEMU
  [48745004029](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48745004029)
  was still running when Chunk 193 began.
- Chunk 192 hardened `FUNID_glProgramUniform1ui` (function ID 281)
  through bounded 12-byte decoding of program, signed location and unsigned
  value, preserving all 32 bits of the value and preserving program-ID
  translation and GL dispatch.
- Chunk 193 branch: `chunk-193-bounded-program-uniform-2ui`, based on
  the verified main merge above.
- Target: harden `FUNID_glProgramUniform2ui` (function ID 282). The host
  record is an unprefixed 16-byte payload containing `GLuint program`,
  signed `GLint location` and two unsigned `GLuint` values.
- Replace unaligned typed-pointer reads and descriptor-sized fallback
  allocation with bounded guest-payload materialization and a typed
  wrapper around a dedicated C99 decoder.
- Preserve function ID, parameter-count guard, field order, payload width,
  guest-to-host program-ID translation and GL dispatch. Regression tests
  cover unaligned input, signed location, both unsigned high-bit values,
  descriptor tails, truncation, null input, output clearing and missing
  output pointers.
- Host-side checks do not establish the proprietary Android guest producer
  ABI, Android runtime behavior, physical GPU rendering, display routing
  or target-application compatibility.

## Historical checkpoint — Chunk 192 (2026-12-11)

- PR [#146](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/146)
  merged at `fdca444a296d7fdb418aae8db2a5107f265fc963`.
- Exact-head Express host-contract [48743437998], MergeGuard
  [48743437942] and full Windows Trinity/QEMU [48743438023] passed.
  Post-merge Express [48745003941] passed; full Windows Trinity/QEMU
  [48745004029] was still running when Chunk 193 began.
- It hardens `FUNID_glProgramUniform1ui` (function ID 281) with bounded
  12-byte decoding of program, signed location and unsigned value,
  preserving the value's high bit, program-ID translation and GL dispatch.

## Historical checkpoint — Chunk 191 (2026-12-11)

- PR [#145](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/145) merged at
  `618a0c5fff467bb14a70fc77fcc08fe21c43d38e`.
- Exact-head Express host-contract [48739538402], MergeGuard
  [48739538347] and full Windows Trinity/QEMU [48739538394] passed.
  Post-merge Express [48741018763] and Windows Trinity/QEMU [48741018862]
  also passed.
- It hardens `FUNID_glProgramUniform4i` (function ID 280) with bounded
  24-byte decoding of program, signed location and four signed values,
  preserving program-ID translation and GL dispatch.

## Historical checkpoint — Chunk 189 (2026-12-11)

- PR [#143](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/143)
  merged at `cf4c4f89155e8c30c4cd1a88b41708226537afd2`.
- Exact-head Express host-contract [48652659494], MergeGuard
  [48652659374] and full Windows Trinity/QEMU [48652659333] passed.
  Post-merge Express [48654380789] passed; Windows Trinity/QEMU
  [48654380960] was still running when Chunk 190 began.
- It hardens `FUNID_glProgramUniform2i` (function ID 278) through a
  bounded 16-byte decoder for program, signed location and two values,
  preserving guest program-name translation and GL dispatch.

## Historical checkpoint — Chunk 188 (2026-12-11)

- PR [#142](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/142)
  merged at `63123afb9da804a6427fb353172fa2f4c3f48b89`.
- Exact-head Express host-contract [48644421450], MergeGuard
  [48644421231] and Windows Trinity/QEMU [48644421347] passed.
  Post-merge Express [48646862733] and Windows Trinity/QEMU
  [48646862747] also passed.
- It hardens `FUNID_glProgramUniform1i` (function ID 277) with a
  bounded 12-byte decoder for program, signed location and signed value,
  preserving program-ID translation and OpenGL dispatch.

## Historical checkpoint — Chunk 187 (2026-12-11)

- PR [#141](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/141)
  merged at `8e5a327108175e3b0c13fd78ac677acc6c401b7d`.
- Exact-head Express host-contract [48640096771], MergeGuard
  [48640096813] and Windows Trinity/QEMU [48640096808] passed.
- Post-merge Express host-contract [48642649072] passed; full Windows
  Trinity/QEMU [48642649205] was compiling when Chunk 188 began.
- It hardens `FUNID_glActiveShaderProgram` (function ID 276) using the
  bounded 8-byte pipeline/program decoder while preserving host ID
  translation and GL dispatch.

## Historical checkpoint — Chunk 184 (2026-12-10)

- PR [#138](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/138)
  merged at `99c4f2c0ddf3c5561d8eecf3a223e41248b9164f`.
- It hardened `FUNID_glOrthofOES` (function ID 273), replacing six
  unaligned float reads and descriptor-sized fallback allocation with
  Chunk 183's bounded float-vector materializer.
- Exact-head Express host-contract [48566984498], MergeGuard
  [48566984505] and Windows Trinity/QEMU [48566984585] passed.
  Post-merge Express [48568783865] and Windows [48568783953] passed.
- Host-side checks do not establish proprietary Android guest ABI
  compatibility, Android runtime behavior, physical GPU rendering or
  application compatibility.

## Historical checkpoint — Chunk 183 (2026-12-10)

- PR [#137](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/137)
  merged at `841aaf1a400a085837447e24220c7bafa4270bdb`.
- It hardened `FUNID_glFrustumfOES` (function ID 272), replacing
  unaligned six-float reads and descriptor-sized fallback allocation with
  bounded 24-byte payload materialization and aligned bit-preserving copies.
- Exact-head Express host-contract [48563607787], MergeGuard
  [48563607879] and Windows Trinity/QEMU [48563607908] passed.
  Post-merge Express [48566180008] passed; post-merge Windows
  [48566180137] was still running at the latest check.
- Host-side checks do not establish proprietary Android guest ABI
  compatibility, Android runtime behavior, physical GPU rendering or
  application compatibility.

## Historical checkpoint — Chunk 182 (2026-12-10)

- PR [#136](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/136)
  merged at `bde4d519c641387d897a4837c0faa303be1c3aef`.
- It hardened `FUNID_glDepthRangefOES` (function ID 271), replacing
  unaligned near/far reads and descriptor-sized fallback allocation with
  bounded two-word decoding and bit-preserving aligned float copies.
- Exact-head Express host-contract [48559542011], MergeGuard
  [48559542163] and Windows Trinity/QEMU [48559541933] passed.
  Post-merge Express [48562206885] passed; post-merge Windows
  [48562206966] was still running at the latest check.
- Host-side checks do not establish proprietary Android guest ABI
  compatibility, Android runtime behavior, physical GPU rendering or
  application compatibility.

## Historical checkpoint — Chunk 181 (2026-12-10)

- PR [#135](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/135)
  merged at `72a070470eb900d767cd817388c7923a264fe4d3`.
- It hardened `FUNID_glClearDepthfOES` (function ID 270), replacing
  unaligned scalar reads and descriptor-sized fallback allocation with
  exact 4-byte bounded decoding and bit-preserving float materialization.
- Exact-head Express host-contract [48555522579], MergeGuard
  [48555522760] and Windows Trinity/QEMU [48555522784] passed.
  Post-merge Express [48557093801] and Windows [48557094203] passed.
- Host-side checks do not establish proprietary Android guest ABI
  compatibility, Android runtime behavior, physical GPU rendering or
  application compatibility.

## Historical checkpoint — Chunk 180 (2026-12-10)

- PR [#134](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/134)
  merged at `90f1a796da66c37da477f2ee39f525a4a16e8aa7`.
- It hardened `FUNID_glSampleCoveragexOES` (function ID 268), preserving
  the 8-byte `GLclampx + GLboolean` record and removing unaligned reads
  plus descriptor-sized fallback allocation.
- Exact-head Express host-contract [48552309743], MergeGuard
  [48552309755] and Windows Trinity/QEMU [48552309920] passed.
  Post-merge Express [48554783954] and Windows Trinity/QEMU
  [48554784542] both passed.
- Host-side checks do not establish proprietary Android guest ABI
  compatibility, Android runtime behavior, physical GPU rendering or
  application compatibility.

## Historical checkpoint — Chunk 179 (2026-12-10)

- PR [#133](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/133)
  merged at `c85a94667d78fdd5758c72778eeb0686b27360e6`.
- It hardened `FUNID_glPointParameterxOES` (function ID 267), replacing
  raw pointer casts and descriptor-sized fallback allocation for the
  unprefixed 8-byte `GLenum pname + GLfixed param` record with the
  bounded enum-plus-fixed-vector materializer.
- Exact-head Express host-contract [48549381690], MergeGuard
  [48549381610] and Windows Trinity/QEMU [48549381615] passed.
  Post-merge Express [48551309076] passed; post-merge Windows
  [48551309253] was still in progress at the latest check.
- Host-side checks do not establish proprietary Android guest ABI
  compatibility, Android runtime behavior, physical GPU rendering or
  application compatibility.

## Historical checkpoint — Chunk 178 (2026-12-10)

- PR [#132](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/132)
  merged at `0f8d1fdb604fe88388efdb0f05bbe91c055f8d39`.
- It hardened `FUNID_glTranslatexOES` (function ID 266), replacing raw
  guest-pointer casts and descriptor-sized fallback allocation for the
  unprefixed 12-byte three-`GLfixed` `x/y/z` payload with the bounded
  fixed-vector materializer.
- Exact-head Express host-contract [48545991871], MergeGuard
  [48545991979] and full Windows Trinity/QEMU [48545991889] passed.
  Post-merge Express [48548352845] and Windows Trinity/QEMU
  [48548352802] passed.
- Host-side checks do not establish proprietary Android guest ABI
  compatibility, Android runtime behavior, physical GPU rendering or
  application compatibility.

## Historical checkpoint — Chunk 177 (2026-12-10)

- PR [#131](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/131)
  merged at `388904ade195c3c2d362a7f2d9ffa631cb4dd5f4`.
- It hardened `FUNID_glTexEnvxOES` (function ID 265), replacing raw
  guest-pointer casts and descriptor-sized fallback allocation for the
  unprefixed 12-byte `GLenum target + GLenum pname + GLfixed param`
  record with the existing bounded three-word header decoder.
- Exact-head Express host-contract
  [48505186453](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48505186453),
  MergeGuard
  [48505186443](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48505186443)
  and full Windows Trinity/QEMU
  [48505186400](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48505186400)
  passed. Post-merge Express host-contract
  [48506876141](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48506876141)
  and Windows Trinity/QEMU
  [48506876219](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48506876219)
  also passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility,
  Android runtime behavior, physical GPU rendering or application
  compatibility.

## Historical checkpoint — Chunk 176 (2026-12-10)

- PR [#130](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/130)
  merged at `6a44b608299ee29eed2624cff658f4b8e0225e09`.
- It hardened `FUNID_glScalexOES` (function ID 264), replacing raw
  guest-pointer casts and descriptor-sized fallback allocation for the
  unprefixed 12-byte three-`GLfixed` `x/y/z` payload with the bounded
  fixed-vector materializer.
- Exact-head Express host-contract
  [48499551173](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48499551173),
  MergeGuard
  [48499551219](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48499551219)
  and full Windows Trinity/QEMU
  [48499551135](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48499551135)
  passed. Post-merge Express host-contract
  [48501542418](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48501542418)
  and Windows Trinity/QEMU
  [48501542382](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48501542382)
  also passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility,
  Android runtime behavior, physical GPU rendering or application
  compatibility.

## Historical checkpoint — Chunk 175 (2026-12-10)

- PR [#129](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/129)
  merged at `492515e6eec64df306a88f6d2cb205cfc8aaabe4`.
- It hardened `FUNID_glRotatexOES` (function ID 263), replacing raw
  guest-pointer casts and descriptor-sized fallback allocation for the
  unprefixed 16-byte four-`GLfixed` `angle/x/y/z` payload with the
  bounded fixed-vector materializer.
- Exact-head Express host-contract
  [48496738490](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48496738490),
  MergeGuard
  [48496738773](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48496738773)
  and full Windows Trinity/QEMU
  [48496738431](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48496738431)
  passed. Post-merge Express
  [48498737877](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48498737877)
  passed; post-merge Windows
  [48498738007](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48498738007)
  passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility,
  Android runtime behavior, physical GPU rendering or application
  compatibility.

## Historical checkpoint — Chunk 174 (2026-12-10)

- PR [#128](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/128)
  merged at `d64ed121fd64ab8f098fa83cc3fc27981cfa30a6`.
- It hardened `FUNID_glPolygonOffsetxOES` (function ID 262), replacing
  raw guest-pointer casts and descriptor-sized fallback allocation for
  the unprefixed 8-byte signed `GLfixed factor/units` payload with the
  bounded fixed-vector materializer.
- Exact-head Express host-contract
  [48493802504](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48493802504),
  MergeGuard
  [48493802507](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48493802507)
  and full Windows Trinity/QEMU
  [48493802470](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48493802470)
  passed. Post-merge Express
  [48495690682](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48495690682)
  passed; post-merge Windows
  [48495690635](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48495690635)
  passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility,
  Android runtime behavior, physical GPU rendering or application
  compatibility.

## Historical checkpoint — Chunk 173 (2026-12-10)

- PR [#127](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/127)
  merged at `f2c7c806cd1799576a6e51e07f2a9e15cec4e8cb`.
- It hardened `FUNID_glPointSizexOES` (function ID 261), replacing the
  raw guest-pointer read and descriptor-sized fallback allocation for
  the unprefixed 4-byte signed `GLfixed size` payload with the bounded
  fixed-vector materializer.
- Exact-head Express host-contract
  [48409448969](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48409448969),
  MergeGuard
  [48409448943](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48409448943)
  and full Windows Trinity/QEMU
  [48409449021](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48409449021)
  passed. Post-merge Express
  [48411474887](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48411474887)
  and Windows
  [48411474919](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48411474919)
  also passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility,
  Android runtime behavior, physical GPU rendering or application
  compatibility.

## Historical checkpoint — Chunk 172 (2026-12-10)

- PR [#126](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/126)
  merged at `7d114824055aa305af2c719f525f33735bee08a7`.
- It hardened `FUNID_glOrthoxOES` (function ID 260), replacing raw
  guest-pointer casts and descriptor-sized fallback allocation for the
  unprefixed 24-byte six-`GLfixed` `left/right/bottom/top/near/far`
  payload with the bounded fixed-vector materializer.
- Exact-head Express host-contract
  [48406487034](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48406487034),
  MergeGuard
  [48406487158](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48406487158)
  and full Windows Trinity/QEMU
  [48406487131](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48406487131)
  passed. Post-merge Express
  [48408803005](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48408803005)
  and Windows
  [48408803260](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48408803260)
  also passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility,
  Android runtime behavior, physical GPU rendering or application
  compatibility.

## Historical checkpoint — Chunk 171 (2026-12-10)

- PR [#125](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/125) merged at `08e95270dc1d42c294f553270c968c89e0e4b6af`.
- It hardened `FUNID_glNormal3xOES` (function ID 259), replacing raw unaligned reads and descriptor-sized fallback allocation with the bounded three-element fixed-vector materializer for the unprefixed 12-byte `GLfixed nx/ny/nz` record.
- Exact-head Express contracts [48402936725](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936725), MergeGuard [48402936839](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936839) and Windows Trinity/QEMU [48402936600](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48402936600) passed. Post-merge Express contracts [48405374975](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48405374975) passed; post-merge Windows [48405375220](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48405375220) was still running at the latest check.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or application compatibility.

## Historical checkpoint — Chunk 170 (2026-12-10)

- PR [#124](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/124) merged at `ebf3e9205d6aabd187c3c799022ea39dd1ebe71f`.
- It hardened `FUNID_glMultiTexCoord4xOES` (function ID 258), replacing raw unaligned reads and fallback allocation with an enum-prefixed fixed-vector decoder for one `GLenum texture` plus four signed `GLfixed` values in `s/t/r/q` order.
- Exact-head Express contracts [48399587655](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587655), MergeGuard [48399587951](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587951) and full Windows Trinity/QEMU [48399587638](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48399587638) passed. Post-merge Express contracts [48401591656](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48401591656) and Windows Trinity/QEMU [48401591757](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48401591757) passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or application compatibility.

## Historical checkpoint — Chunk 169 (2026-12-10)

- PR [#123](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/123) merged at `f17bccb3a4e91d55b3cac61c175e608580159b07`.
- It hardened `FUNID_glMaterialxOES` (function ID 257), replacing raw guest-pointer casts and fallback allocation with bounded decoding of the packed 12-byte `GLenum face + GLenum pname + GLfixed param` record. The signed fixed-point word is copied into aligned storage with `memcpy`.
- Branch-push Express host-contract [48394278120](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394278120), exact-head PR Express [48394309398](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394309398), MergeGuard [48394309519](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394309519) and full Windows Trinity/QEMU [48394309384](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48394309384) passed.
- Post-merge Express host-contract [48395984550](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48395984550) passed. Post-merge Windows Trinity/QEMU [48395984530](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48395984530) subsequently passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or target-application compatibility.

## Historical checkpoint — Chunk 167 (2026-12-10)

- PR [#121](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/121) merged at `e5728b44251ae98c90d3683fa8a99707d278bdff`.
- It hardened `FUNID_glLightxOES` (function ID 255), replacing raw guest-pointer casts and fallback allocation with bounded decoding of the packed 12-byte `GLenum light + GLenum pname + GLfixed param` record. The signed fixed-point word is copied into aligned storage with `memcpy`.
- Branch-push Express host-contract [48387783992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387783992), exact-head PR Express [48387813239](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387813239), MergeGuard [48387813303](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387813303) and full Windows Trinity/QEMU [48387813171](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48387813171) passed.
- Post-merge Express host-contract [48390393674](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48390393674) passed. Post-merge Windows Trinity/QEMU [48390393573](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48390393573) subsequently passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or target-application compatibility.

## Historical checkpoint — Chunk 166 (2026-12-09)

- PR [#120](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/120) merged at `f8c50e314fd2bca0e940344cab04709432343d6b`.
- It hardened `FUNID_glLightModelxOES` (function ID 254), replacing raw guest-pointer casts and fallback allocation with bounded decoding of the packed 8-byte `GLenum pname + GLfixed param` record. The signed fixed-point word is copied into aligned storage with `memcpy`.
- Branch-push Express host-contract [48362937119](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48362937119), exact-head PR Express [48363026334](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48363026334), MergeGuard [48363026379](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48363026379) and full Windows Trinity/QEMU [48363026401](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48363026401) passed.
- Post-merge Express host-contract [48365943162](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48365943162) and full Windows Trinity/QEMU [48365942954](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48365942954) passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or target-application compatibility.

## Historical checkpoint — Chunk 165 (2026-12-09)

- PR [#119](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/119) merged at `98428d888a8db8ccaba736ac939b519e512f24d3`.
- It hardened `FUNID_glFrustumxOES` (function ID 253), replacing raw guest-pointer casts and fallback allocation with bounded six-element fixed-vector materialization into aligned stack storage, preserving left/right/bottom/top/near/far order.
- Branch-push Express host-contract [48359671991](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359671991), exact-head PR Express [48359728286](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359728286), MergeGuard [48359728442](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359728442) and full Windows Trinity/QEMU [48359728356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48359728356) passed.
- Post-merge Express host-contract [48361914179](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48361914179) passed; post-merge Windows Trinity/QEMU [48361914292](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48361914292) subsequently passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or target-application compatibility.

## Historical checkpoint — Chunk 164 (2026-12-09)

- PR [#118](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/118) merged at `163ab6fc2dfb5f271f50ceb8fa32e6fae85acc4c`.
- It hardened `FUNID_glFogxOES` (function ID 252), replacing raw guest-pointer casts and fallback allocation with bounded two-word decoding of the 8-byte `GLenum pname + GLfixed param` record and alignment-safe signed-bit preservation.
- Exact-head Express host-contract [48353929684](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48353929684), MergeGuard [48353929352](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48353929352) and full Windows Trinity/QEMU [48353929382](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48353929382) passed.
- Post-merge Express host-contract [48356102077](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48356102077) and full Windows Trinity/QEMU [48356102279](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48356102279) passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or target-application compatibility.

## Historical checkpoint — Chunk 163 (2026-12-09)

- PR [#117](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/117) merged at `2ec5f1f18a7cc4e11caa03dbd7a62e8a00929081`.
- It hardened `FUNID_glDepthRangexOES` (function ID 251) with bounded two-element fixed-vector payload copying into aligned storage.
- Exact-head Express host-contract [48350062549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48350062549), MergeGuard [48350062448](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48350062448) and full Windows Trinity/QEMU [48350062487](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48350062487) passed.
- Post-merge Express host-contract [48352098276](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48352098276) passed. Post-merge Windows Trinity/QEMU [48352098208](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48352098208) remained in progress at this checkpoint.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or target-application compatibility.

## Historical checkpoint — Chunk 160 (2026-12-09)

- PR [#114](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/114) merged at `3204f9388bb812d9987a1fd1d22eb719f3b9f3f9`.
- It generalized the bounded fixed-point vector materializer, kept the 16-element matrix handlers on the shared helper and hardened `FUNID_glClearColorxOES` (function ID 248) for its four unprefixed RGBA values.
- Branch-push Express host-contract runs [48338562856](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338562856), [48338575283](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338575283) and [48338582862](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338582862) passed.
- Exact-head PR Express host-contract [48338714917](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714917), MergeGuard [48338714924](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714924) and full Windows Trinity/QEMU [48338714690](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48338714690) passed.
- Merge-push Express host-contract [48340930345](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48340930345) passed; merge-push Windows Trinity/QEMU [48340930237](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48340930237) was still compiling at this checkpoint.
- Host-side tests validate the imported host decoder only; guest producer ABI, Android runtime, physical GPU rendering and target-application compatibility remain unverified.

## Historical checkpoint — Chunk 159 (2026-12-09)

- PR [#113](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/113) merged at `975d48de4292e947119e7ebaca2122a7d5af975d`.
- It hardened `FUNID_glAlphaFuncxOES` (function ID 247), replacing raw unaligned reads and whole-descriptor fallback allocation with bounded two-value decoding and aligned fixed-point bit preservation.
- Branch-push Express workflows [48332513380](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332513380), [48332522857](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332522857) and [48332530926](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332530926), exact-head PR Express [48332687347](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332687347), MergeGuard [48332687454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332687454), full Windows Trinity/QEMU [48332687836](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48332687836), merge-push Express [48334910430](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48334910430) and Windows Trinity/QEMU [48334910402](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48334910402) all passed.
- Host-side tests validate the imported host decoder only; guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

## Historical checkpoint — Chunk 158 (2026-12-09)

- PR [#112](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/112) merged at `07da029b42342e8aadb46e368c87f4b9a7a1639c`.
- It hardened `FUNID_glLoadMatrixxOES` (330) and `FUNID_glMultMatrixxOES` (332) with exact 64-byte bounded guest payload materialization and aligned stack matrices.
- Branch-push Express host-contract [48325227938](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325227938), exact-head PR Express host-contract [48325244636](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244636), MergeGuard [48325245005](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325245005) and full Windows Trinity/QEMU [48325244697](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48325244697) passed.
- Merge-push Express host-contract [48326988120](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988120) and full Windows Trinity/QEMU [48326988089](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48326988089) passed.
- Host-side tests do not prove proprietary Android guest ABI compatibility, Android runtime behavior, physical GPU rendering or application compatibility.

## Historical checkpoint — Chunk 133 (2026-12-08)

- PR [#87](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/87) merged at `5ad599b0269ae19fa2d34922902be94a9be7a97d`.
- It hardened the fixed 8-byte `FUNID_glBindSampler` record with bounded guest-payload materialization and alignment-safe C99 decoding.
- All four branch-push Express host-contract runs [48073438493], [48073459040], [48073470095] and [48073479781] passed.
- PR-head Express host-contract [48073817567], MergeGuard [48073817522] and full Windows Trinity/QEMU [48073817647] passed. Post-merge Express host-contract [48075736328] and Windows Trinity/QEMU [48075736321] remained in progress at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

## Historical checkpoint — Chunk 132 (2026-12-08)

- PR [#86](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/86) merged at `54a49db2141370ea7d9dd37401915f288f2a8d1e`.
- It hardened the fixed 8-byte `FUNID_glBindRenderbuffer` record with bounded guest-payload materialization and alignment-safe C99 decoding.
- Branch-push Express host-contract runs [48070803101], [48070847201], [48070883040] and [48070908051] passed.
- PR-head Express host-contract [48071094406], MergeGuard [48071094867] and full Windows Trinity/QEMU [48071094555] passed. Post-merge Express host-contract [48073016132] passed; full Windows Trinity/QEMU [48073016181] remained in progress at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

## Historical checkpoint — Chunk 131 (2026-12-08)

- PR [#85](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/85) merged at `57a407f0eb08a5b33de67504af5d7fcc985ae6b5`.
- It hardened the fixed 8-byte `FUNID_glBindTexture` record using bounded guest-payload materialization and alignment-safe C99 decoding.
- PR-head Express host-contract [48068933657], MergeGuard [48068933714] and full Windows Trinity/QEMU [48068933805] passed.
- Post-merge Express host-contract [48070551317] passed; post-merge full Windows Trinity/QEMU [48070551328] was still in progress at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.


## Historical checkpoint — Chunk 130 (2026-12-08)

- PR [#84](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/84) merged at `5e12c074864853843bd750b983f281c73bdb9a33`.
- It hardened the fixed 12-byte `FUNID_glBindBufferBase` record with bounded guest-payload materialization and alignment-safe C99 decoding.
- Post-merge Express host-contract [48064551095] passed. Post-merge full Windows Trinity/QEMU [48064551099] was still in progress at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

## Historical checkpoint — Chunk 129 (2026-12-08)

- PR [#83](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/83) merged at `bb72043e3cd1ea1f533e89f5d539e00b88ba7e3c`.
- It hardened the fixed 28-byte `FUNID_glBindBufferRange` record, including mixed 32-bit/64-bit fields and signed offset/size decoding, while preserving dispatch and diagnostic host-buffer mapping.
- Branch-push Express host-contract [48060501762], PR-head Express host-contract [48060585018], MergeGuard [48060585106], full Windows Trinity/QEMU [48060584998] and post-merge Express host-contract [48062091170] passed. Post-merge full Windows Trinity/QEMU [48062091123] was still in progress at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

## Historical checkpoint — Chunk 128 (2026-12-08)

- PR [#82](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/82) merged at `ca17e82d86bc168e4bc0ff886b412c455c1c153d`.
- It replaced the raw guest-pointer read in `FUNID_glBeginTransformFeedback` with bounded single-`GLuint` decoding and added operation-specific C99 regression coverage.
- Branch-push Express host-contract [48055072746], [48055082129] and [48055087997], PR-head Express host-contract [48055176395], MergeGuard [48055176316], Windows Trinity/QEMU [48055176333], merge-push Express host-contract [48057419119] and Windows Trinity/QEMU [48057419122] all passed.

## Historical checkpoint — Chunk 127 (2026-12-08)

- PR [#81](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/81) merged at `55e38817afb0cf13357f244fbcaf014241ff07d8`.
- It replaced the raw guest-pointer read in `FUNID_glBindBuffer_origin` with bounded decoding of the exact 8-byte `GLenum target + GLuint buffer` header.
- Branch-push Express host-contract [47891858727], [47891869462] and [47891875651], PR-head host-contract [47891991020], MergeGuard [47891991217], Windows Trinity/QEMU [47891991155], merge-push host-contract [47894640493] and Windows Trinity/QEMU [47894640390] all passed.
- Guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

## Historical checkpoint — Chunk 126 (2026-12-07)

- PR [#80](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/80) merged at `eef4a86140f7e0effa4e456c4830a568e0b4bec7`.
- It replaced the unsafe single-`GLuint` `FUNID_glBindVertexArray_special` header read with bounded guest-payload materialization and an alignment-safe C99 decoder.
- PR-head Express host-contract [47857758021], MergeGuard [47857757923] and full Windows Trinity/QEMU [47857758310] passed. Merge-push Express host-contract [47860544643] and full Windows Trinity/QEMU [47860544460] passed.
- Guest producer ABI, Android runtime, physical GPU rendering and application compatibility remain unverified.

## Historical checkpoint — Chunk 125 (2026-12-07)

- PR [#79](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/79) merged at `668c486cc8c8a30c193df691372036c81a0bdba2`.
- It hardened the fixed 8-byte `FUNID_glVertexAttribDivisor_origin` header by reusing the bounded two-`GLuint` guest-payload helper and its C99 decoder tests.
- PR-head Express host-contract [47854140273], MergeGuard [47854140289] and full Windows Trinity/QEMU [47854140205] all passed. Merge-push Express host-contract [47856271039] passed; merge-push full Windows Trinity/QEMU [47856271323] remained in progress at this checkpoint.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

## Historical checkpoint — Chunk 124 (2026-12-07)

- PR [#78](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/78) merged at `b45a469d27d10ac3e2f390f8b2efdc86b3b881d3`.
- It replaced the unsafe 20-byte `glBindVertexBuffer` header read with bounded guest-payload materialization and alignment-safe C99 decoding.
- PR-head Express host-contract [47850462074], MergeGuard [47850462229] and full Windows Trinity/QEMU [47850462264] all passed. Merge-push Express host-contract [47853245030] passed; merge-push full Windows Trinity/QEMU [47853245091] was still running at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

## Historical checkpoint — Chunk 123 (2026-12-07)

- PR [#77](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/77) merged at `8f1486ea200b5bcd78d1532e86fe68fb1aff3190`.
- It hardened the fixed 8-byte `FUNID_glVertexAttribBinding` header with bounded guest-payload materialization, an alignment-safe C99 two-`uint32_t` decoder and portable boundary tests.
- PR-head Express host-contract [47843565793], MergeGuard [47843565787], full Windows Trinity/QEMU [47843565689], merge-push Express host-contract [47846186678] and merge-push full Windows Trinity/QEMU [47846186978] all passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

## Historical checkpoint — Chunk 122 (2026-12-07)

- PR [#76](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/76) merged at `aecc6f8f735576f13ae4ecd626081622f7656fc4`.
- It replaced raw guest-pointer casts and fallback allocation in `FUNID_glVertexAttribFormat` and `FUNID_glVertexAttribIFormat` with bounded guest-payload materialization, preserving the packed 17-byte and 16-byte headers, field types, function IDs 390/391 and GL dispatch.
- PR-head Express host-contract [47840207414], MergeGuard [47840207538] and full Windows Trinity/QEMU [47840207423] passed. Merge-push Express host-contract [47842744067] passed; merge-push Windows Trinity/QEMU [47842743806] remained in progress at this checkpoint.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.


## Historical checkpoint — Chunk 121 (2026-12-07)

- PR [#75](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/75) merged at `f68f4a2afc8356f27f9d74fdd07c1385920b6b12`.
- It hardened the 24-byte `glVertexAttribIPointer_without_bound` header using bounded guest-payload materialization and an alignment-safe C99 decoder, preserving the independent second-parameter vertex-data payload.
- PR-head Express host-contract [47831294213], MergeGuard [47831294270], full Windows Trinity/QEMU [47831294257], merge-push Express host-contract [47833279786] and merge-push Windows Trinity/QEMU [47833279712] passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

## Historical checkpoint — Chunk 119 (2026-12-07)

- PR [#73](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/73) merged at `944489c431f52607b3c0678f913b1d2c60f7ac06`.
- It hardened the 28-byte `glVertexAttribIPointer_offset` header using bounded guest-payload materialization and an alignment-safe C99 decoder, preserving signed size/stride, parent-buffer index and the full 64-bit offset.
- Branch-push Express host-contract [47823013673], PR-head Express host-contract [47823061348], MergeGuard [47823061543], full Windows Trinity/QEMU [47823061413] and merge-push Express host-contract [47824986528] passed. Merge-push Windows Trinity/QEMU [47824986933] was still running at the latest checkpoint.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.


---

## Historical checkpoint — Chunk 118 (2026-12-07)

- PR [#72](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/72) merged at `af1ffbfd7f9292d6a6747e011b130839cd2dcc17`.
- It hardened the 24-byte `glVertexAttribIPointer_with_bound` header using bounded materialization and an alignment-safe C99 decoder, preserving signed size, signed stride and the full 64-bit pointer offset.
- Exact-head Express host-contract [47819956418], MergeGuard [47819956493] and full Windows Trinity/QEMU [47819956451] passed. Merge-push Express host-contract [47822234454] passed; Windows Trinity/QEMU [47822234502] was still running at the latest checkpoint.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 117 (2026-12-07)

- PR [#71](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/71) merged at `91450d24840ae3c9f5fd84ec9afbc50d99be9c19`.
- It hardened the 32-byte `glVertexAttribPointer_offset` header using bounded guest-payload materialization and an alignment-safe C99 decoder, preserving unsigned size, normalized-slot padding, signed stride, parent index and the complete 64-bit offset.
- Exact-head Express host-contract [47816612436], MergeGuard [47816612453] and full Windows Trinity/QEMU [47816612394] passed. Merge-push Express host-contract [47818884957] passed; Windows Trinity/QEMU [47818884899] was still running at the latest checkpoint.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 116 (2026-12-07)

- PR [#70](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/70) merged at `92d154647836787d2042a170310d3de8a58aa5ee`.
- It hardened the 28-byte `glVertexAttribPointer_with_bound` header using bounded materialization and an alignment-safe C99 decoder, preserving signed size and stride, the normalized four-byte slot and the full 64-bit pointer offset.
- Exact-head Express host-contract [47814136847], MergeGuard [47814136776] and full Windows Trinity/QEMU [47814136909] passed. Merge-push Express host-contract [47815561237] passed; Windows Trinity/QEMU [47815561192] was running at the latest checkpoint.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 115 (2026-12-07)

- PR [#69](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/69) merged at `47f0c42fd8db2a9d2ae597aba5fd3d4bd520308a`.
- It hardened the 28-byte `glDrawRangeElements_with_bound` header using bounded guest-payload materialization and an alignment-safe C99 decoder, preserving the signed count and complete 64-bit index offset.
- Branch-push Express host-contract [47810516698], [47810524171], [47810539521] and [47810547407], PR-head Express host-contract [47810700976], MergeGuard [47810701433], full Windows Trinity/QEMU [47810700921], merge-push host-contract [47812091239] and Windows Trinity/QEMU [47812091067] all passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 114 (2026-12-07)

- PR [#68](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/68) merged at `b05ddd5d9897cbf13b0462d1353383a430b9d771`.
- It hardened the 20-byte `glDrawRangeElements_without_bound` header using bounded guest-payload materialization and an alignment-safe C99 decoder, preserving signed count and the separate indices payload in parameter 2.
- PR-head Express host-contract [47808406697], MergeGuard [47808406722] and full Windows Trinity/QEMU [47808406782] passed. Merge-push Express host-contract [47810154164] passed; Windows Trinity/QEMU [47810154370] was still running at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 113 (2026-12-07)

- PR [#67](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/67) merged at `21b1459792ebc14f4a7341dcb7f8d44484a24f93`.
- It hardened the 12-byte `glDrawElements_without_bound` header using bounded guest-payload materialization and an alignment-safe C99 decoder, preserving signed count bits and the separate second-parameter indices payload.
- PR-head Express host-contract [47805667615], MergeGuard [47805667409] and full Windows Trinity/QEMU [47805667428] passed. Merge-push Express host-contract [47807965003] passed; Windows Trinity/QEMU [47807964802] was still running at the latest check.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 112 (2026-12-07)

- PR [#66](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/66) merged at `0587211e3ce72f2ed737b09a9d91791d53aaf6e4`.
- It hardened the 16-byte `glDrawElementsInstanced_without_bound` header with bounded materialization and alignment-safe `memcpy`, preserving signed count and instance count, and the separate index bytes in parameter 2.
- Branch-push Express host-contract, PR-head Express host-contract, MergeGuard and full Windows Trinity/QEMU checks passed. Merge-push Express host-contract [47804669187] and full Windows Trinity/QEMU [47804669200] both passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 103 (2026-12-07)

- PR [#57](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/57) merged at `f1a0fddce08c1c7454949f11bbf0a974e02631fb`.
- It replaced direct guest-pointer/fallback decoding in `glDrawElementsIndirect_with_bound` with bounded `GLenum mode + GLenum type + GLintptr indirect` decoding and corrected the handler's parameter-count guard.
- PR-head Express host-contract [47771301462], MergeGuard [47771301370] and full Windows Trinity/QEMU [47771301342] passed. Merge-push Express host-contract [47772780056] passed; merge-push Windows Trinity/QEMU [47772780198] was still running at the last check.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 102 (2026-12-07)

- PR [#56](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/56) merged at `239d64147ceca091aa793e191f9e9f97e41c19d9`.
- It replaced the raw guest-pointer/fallback decode in `glDrawArraysIndirect_without_bound` with bounded materialization of its inline `GLenum mode` plus four-`GLuint` command payload (20 bytes), preserving command contents and dispatch semantics.
- PR-head Express host-contract [47761725071], MergeGuard [47761724997] and full Windows Trinity/QEMU [47761725054] passed. Branch-push Express host-contract [47761717323], merge-push Express host-contract [47763097131] and merge-push Windows Trinity/QEMU [47763097206] passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 101 (2026-12-07)

- PR [#55](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/55) merged at `4d8b62639811b7808ca251348650e66068640ba5`.
- It replaced the raw guest-pointer/fallback decode in `glDrawArraysIndirect_with_bound` with bounded `GLenum mode + GLintptr indirect` header decoding, preserving the bound-buffer helper and offset semantics.
- PR-head Express host-contract [47759563784], MergeGuard [47759563681] and full Windows Trinity/QEMU [47759563691] passed. Merge-push Express host-contract [47760827370] passed; merge-push full Windows Trinity/QEMU [47760827303] passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 100 (2026-12-07)

- PR [#54](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/54) merged at `7d8c9ff3597c704e3719d44faf276f8d87c91faf`.
- It replaced the direct guest-pointer/fallback read in `glVertexBindingDivisor` with a bounded two-`GLuint` decoder, preserving the existing special dispatch and field order.
- PR-head Express host-contract [47757664119], MergeGuard [47757664057] and full Windows Trinity/QEMU [47757664099] passed. Merge-push Express host-contract [47758943446] passed; merge-push Windows Trinity/QEMU [47758943432] passed.
- The matching guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---


## Historical checkpoint — Chunk 99 (2026-12-07)

- PR [#53](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/53) merged at `6e3ef6dc8453b2b15f34e10cc69099641244f83a`.
- It replaced the legacy direct guest-pointer read in `glValidateProgramPipeline` with the bounded single-`GLuint` decoder while retaining guest-to-host pipeline handle translation and OpenGL dispatch.
- PR-head Express host-contract [47693438527], MergeGuard [47693438413] and full Windows Trinity/QEMU [47693438467] passed. Merge-push Express host-contract [47694723133] and Windows Trinity/QEMU [47694723218] passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 98 (2026-12-07)

- PR [#52](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/52) merged at `fc1ce082c6a6a603c665104a85984d53bfd11974`.
- It bounded `glMapBufferRange_read` fixed-header decoding, used aligned `memcpy` and ownership-aware temporary cleanup, rejected negative offsets and non-positive lengths, and validated read output capacity before host mapping dispatch.
- PR-head Express host-contract [47691589188], MergeGuard [47691589325] and full Windows Trinity/QEMU [47691589268] all passed. Merge-push Express host-contract [47692961173] and Windows Trinity/QEMU [47692961076] also passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 97 (2026-12-07)

- PR [#51](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/51) merged at `3c06ede9f7fef713a0cea6bd4b669c613059b952`.
- It replaced legacy direct guest-pointer reads in `glBeginQuery` and `glEndQuery` with bounded fixed-header decoding, aligned `memcpy` extraction and ownership-aware temporary cleanup. Existing query-ID mapping, GL dispatch and parameter order were preserved.
- PR-head Express host-contract [47689733591], MergeGuard [47689733837] and full Windows Trinity/QEMU [47689733567] all passed.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 96 (2026-12-06)

- PR [#50](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/50) merged at `0e66dce141a2e20c98b2bc47a4eeeacdee81ab98`.
- It replaced the legacy `glWaitSync` direct guest-pointer read with bounded decoding of its existing 20-byte sync-handle/flags/timeout header, aligned `memcpy` extraction and ownership-aware temporary cleanup. It retained the existing guest sync-ID mapping and dispatch.
- PR-head Express host contracts [47681317535], Windows Trinity/QEMU [47681317482] and MergeGuard [47681317547] all passed.
- Guest sync descriptor ABI matching, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 95 (2026-12-06)

- PR [#49](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/49) merged at `6a5b3c71f5fcef9e3991b75620c8f61c7f0920d4`.
- It replaced direct pointer casts in `glClientWaitSync` with bounded 20-byte sync-handle/flags/timeout decoding, ownership-aware temporary cleanup and exact four-byte `GLenum` copy-back.
- PR-head Express host contracts [47679442264] and Windows Trinity/QEMU [47679442267] both passed. MergeGuard first encountered a transient GitHub API 502 and did not pass, but the PR was later merged after both required CI workflows succeeded.
- The matching guest sync descriptor ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 94 (2026-12-06)

- PR [#48](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/48) merged at `1064f6b323466fffee168c81f6e34e5146854d4b`.
- It replaced direct guest-pointer decoding in `glGetShaderPrecisionFormat` with bounded two-enum decoding, fixed the output to exactly three `GLint` values (12 bytes), and copied back only that extent.
- PR-head host contracts [47678299087], MergeGuard [47678299085] and Windows Trinity/QEMU [47678299084] passed. The merge-push host-contract run [47679131569] passed; the merge-push Windows run [47679131558] was still running at the last recorded check.
- Matching guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 93 (2026-12-06)

- PR [#47](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/47) merged at `83df517fe566e4e3953274fd75a9a377f586e97c`.
- It bounded `glGetString_special` and `glGetStringi_special` inputs/results, made host GL strings safely NUL-terminated, bounded `glQueryMatrixxOES` to its exact 132-byte result and hardened `glCheckFramebufferStatus` to exact scalar copy-back.
- PR-head Express host contracts [47676958725], MergeGuard [47676958743] and Windows Trinity/QEMU [47676958819] all passed. The Windows workflow included the full QEMU build, binary smoke tests, runtime preflight and diagnostic artifact upload.
- The merge-push host-contract workflow [47677855748] passed; the merge-push Windows workflow [47677855837] was still running at the last recorded check.
- Guest producer ABI, Android runtime, physical GPU rendering and game compatibility remain unverified.

---

## Historical checkpoint — Chunk 92 (2026-12-06)

- PR [#46](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/46) merged at `9894cedc7bf8c95317431c6502f1748f0f47a606`.
- It bounded eight legacy fixed-function GLES query handlers plus `glGetError`, introduced fail-closed pname sizing for fixed queries, and added the twelfth host-contract target.
- PR-head Express host-contract [47675142544] passed all 12 CTest targets. Windows Trinity/QEMU [47675142537] passed dependency setup, configuration, full build, binary smoke tests and runtime preflight. MergeGuard [47675142621] completed successfully.
- No guest function IDs, parameter ordering, transport layout or asserted guest ABI were changed.

---

## Historical checkpoint — Chunk 90 (2026-12-06)

- PR [#44](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/44) merged at `52f7e81c243057369429e3b2271e636fdba9cdee`.
- It replaced direct-pointer/fallback header reads in `glGetActiveUniformBlockName` with bounded guest-payload decoding and limited the result allocation/copy-back to the fixed length prefix plus requested name capacity.
- PR-head Express host-contract [47670508863], MergeGuard [47670508557] and Windows Trinity/QEMU [47670508576] all passed. Merge-push Express host-contract [47671379711] passed; merge-push Windows Trinity/QEMU [47671379668] was in progress at the last check.

## Historical checkpoint — Chunk 89 (2026-12-06)

- PR [#43](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/43) merged at `a57b454e5bef37b8bf85c6ec46e93528f6e99d38`.
- It bounded `glGetShaderSource` result allocation and guest copy-back to the fixed length prefix plus requested source capacity.
- PR-head Express host-contract [47669199650], MergeGuard [47669199542] and Windows Trinity/QEMU [47669199538] all passed. Merge-push host-contract [47670088337] passed; merge-push Windows Trinity/QEMU [47670088372] was still running at the last check.

## Historical checkpoint — Chunk 88 (2026-12-06)

- PR [#42](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/42) merged at `8ee5c00e72b0be34eb1ac7fce6db62ce8c28a894`.
- It bounded `glGetProgramBinary` output allocation and guest copy-back to the fixed length and binary-format metadata plus the requested binary capacity.
- PR-head host-contract, MergeGuard and full Windows Trinity/QEMU checks passed. Merge-push host-contract passed; merge-push Windows Trinity/QEMU was still running at the last recorded check.

---

## Historical checkpoint — Chunk 87 (2026-12-06)

- PR [#41](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/41) merged at `df543a1ac2af845bc4ebe58f12d9e75e1b91816f`.
- It replaced direct-pointer/fallback header reads in `glGetProgramInfoLog` and `glGetShaderInfoLog` with bounded guest-payload decoding, and limited result allocation/copy-back to the exact length-prefix-plus-log-byte extent.
- PR-head host-contract, MergeGuard, Windows Trinity/QEMU and merge-push host-contract and Windows Trinity/QEMU checks all passed.

---

## Historical checkpoint — Chunk 86 (2026-12-06)

- PR [#40](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/40) merged at `5fd28efdd9e048f278796b02bed9d981d68e32c3`.
- It bounded `glGetProgramPipelineInfoLog` output allocation and copy-back to the length prefix plus requested log-byte capacity.
- PR-head host-contract, MergeGuard and full Windows Trinity/QEMU checks passed. Merge-push host-contract and Windows Trinity/QEMU checks passed.

---

## Historical checkpoint — Chunk 85 (2026-12-06)

- PR [#39](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/39) merged at `d4c999894c2428e390bcb59b058c87594ca2eb20`.
- It limited `glGetAttachedShaders` result allocation and copy-back to the count prefix plus requested shader-ID array, while retaining full descriptor validation.
- PR-head host-contract, MergeGuard and full Windows Trinity/QEMU checks passed. Merge-push host-contract and full Windows Trinity/QEMU checks passed.

---

## Historical checkpoint — Chunk 84 (2026-12-06)

- PR [#38](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/38) merged at `8013683a58c5227011c604c6f4203136d171b2d5`.
- It retained bounded `glGetProgramResourceiv` header/property input validation and limited result allocation/copy-back to the exact length-prefix-plus-`GLint` array extent.
- PR-head host-contract, MergeGuard and full Windows Trinity/QEMU checks passed. Merge-push host-contract passed; merge-push Windows Trinity/QEMU was still running at the last recorded check.

---

## Historical checkpoint — Chunk 83 (2026-12-06)

- PR [#37](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/37) merged at `8165259bb27b520976113465ac334afb5f12dac9`.
- It bounded the `glGetProgramResourceName` input header, checked the fixed length prefix and requested name capacity, and copied back only the exact result extent.
- PR-head host-contract, MergeGuard and full Windows Trinity/QEMU checks passed. Merge-push host-contract passed; merge-push Windows Trinity/QEMU was still running at the last recorded check.
- Guest producer ABI, Android runtime and physical GPU/game validation remain outstanding.

---

## Historical checkpoint — Chunk 82 (2026-12-06)

- PR [#36](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/36) merged at `49355b031ed4671e4f68b51278ba04f5026b28d6`.
- It bounded `glGetActiveAttrib` and `glGetActiveUniform` input headers, validated fixed metadata plus name-buffer output capacity, and copied back only the exact result extent.
- PR-head host-contract and full Windows Trinity/QEMU checks passed. Merge-push host-contract passed; merge-push Windows Trinity/QEMU had reached the compile stage at the last recorded check.

---

## Historical checkpoint — Chunk 70 (2026-12-05)


- Chunk 69 is merged through [PR #22](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/22) at main commit `3f17f819c86a4ed5debba0161b602d39b0a663c3`. The push host-contract run [47502283358](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47502283358) and PR host-contract run [47502341003](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47502341003) passed all 11 CTest targets. The full Windows Trinity/QEMU PR run [47502340995](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47502340995) passed pinned submodule/toolchain checks, configure, full build, binary smoke tests, runtime preflight and artifact upload.
- Chunk 69's merge-triggered host-contract workflow [47503571971](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47503571971) passed. Its merge-triggered full Windows workflow [47503571984](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47503571984) was still installing UCRT64 dependencies at the last check.
- Chunk 69 bounded `glGetTexLevelParameteriv` and `glGetTexLevelParameterfv` using a checked three-field header, typed result sizing, zero-initialized storage and exact-length copy-back while preserving target-based and DSA dispatch.
- Chunk 70 replaces the legacy direct-header/full-descriptor paths in `glGetTexParameteriv` and `glGetTexParameterfv` with a bounded target/pname decoder and typed exact-length results. It retains the external-texture binding/active-texture restore sequence and DSA path.
- No guest function IDs, parameter ordering, transport layout or asserted guest ABI are changed.
- Android boot/ADB, guest producer ABI verification, physical Intel/AMD/NVIDIA rendering, display-route validation and Free Fire MAX behavior remain unverified.
---

## 0. Completed checkpoint — Chunk 48 (2026-12-04)

- Chunk 47 is fully validated at main commit `9b1e16ddb764718a8895e6fb68e3420b42db7dae`. Host-inventory run [47320428220](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47320428220) passed 69 host-inventory tests, 9 matcher tests, 16 readiness tests and 48 Vulkan orchestration tests. Full Windows Trinity/QEMU run [47320428244](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47320428244) passed the complete build, binary smoke tests, host runtime preflight and artifact upload.
- Chunk 48 hardens only the public host-side Direct Express descriptor and scatter/gather path. New QEMU-independent helpers validate header versus parameter descriptor direction, safely sum segment lengths and copy exact ranges across a bounded segment count. The queue packer rejects malformed/short headers, over-limit parameter counts, allocation failures and invalid segments. Buffer uploads pass the actual scatter count, require a complete single segment for the direct fast path, and reject short input ranges before copying.
- New standalone C99 tests cover descriptor direction, zero-length segments, multi-segment reads/writes, range rejection without partial writes, invalid pointers and size overflow. The protocol-contract workflow now triggers on Direct Express source/header changes as well as the tests.
- No guest protocol layout or function ID is changed. These tests validate host behavior only; the proprietary guest producer remains unavailable and end-to-end compatibility is still unverified.
- Chunk 48 was merged through [PR #1](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/1) at `64ef3ebe2a0bfac515d41dda8e62c13d9d7a4e6c`. The host-contract workflow passed all three CTest targets in [47326594218](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47326594218), and the full Windows Trinity/QEMU PR workflow passed in [47326594147](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47326594147).

---

## 0. Completed checkpoint — Chunk 47 (2026-12-04)

- Chunk 46 is fully validated on main commit `c552ba97c9f83f6bc7cda648988047635d968fd2`. Host-inventory run [47317389665](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389665) passed 57 host-inventory tests, 9 matcher tests, 16 readiness tests and 48 Vulkan orchestration tests. Full Windows Trinity/QEMU run [47317389845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389845) passed pinned submodule validation, UCRT64 dependency/toolchain preflight, configure, full build, binary smoke tests, runtime preflight and diagnostic artifact upload.
- Chunk 47 adds `tools/ff-gpu/host-inventory/verify_capture_manifest.py`, an offline verifier for the Chunk 46 sidecar manifest. It validates manifest shape and session token, constrains artifact names to the capture directory (including symlink containment), hashes the stored probe reports and aggregate, checks report schema/session/timestamp fields, and cross-checks aggregate input report filenames/hashes against the corresponding manifest records.
- Optional `--probe-executable LABEL=PATH` entries and `--emulator-log PATH` re-hash external inputs. Omitted external files are listed as not rechecked; their absence does not invalidate verification of files stored in the capture directory. The command prints JSON and returns 0 for verified, 1 for integrity/provenance failures and 2 for malformed/unsafe manifests.
- The verifier never executes a probe or modifies evidence. The manifest is not self-hashed or signed. Hash matches do not authenticate publishers or prove executable safety, machine identity, actual OpenGL render-adapter identity, display routing or physical GPU behavior.
- Chunk 47 host-inventory validation passed in [47320428220](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47320428220): 69 host-inventory, 9 matcher, 16 readiness and 48 Vulkan orchestration tests. Full Windows Trinity/QEMU build, binary smoke, runtime preflight and diagnostic artifact upload passed in [47320428244](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47320428244). No physical laptop or Android guest tests have been run by that change.

---

## 0. Completed checkpoint — Chunk 46 (2026-12-04)

- Starting main head: `fc90b159651676a5fae74bf663ba1275bc606aa8` (Chunk 45, all CI gates green). The host-inventory workflow passed in [47314075559](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47314075559): 57 host-inventory tests, 9 adapter-matcher tests, 16 selection-readiness tests and 48 Vulkan orchestration tests. The full Windows Trinity/QEMU build, binary smoke checks, runtime preflight and diagnostic artifact upload passed in [47314075565](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47314075565).
- Chunk 46 extends `tools/ff-gpu/host-inventory/capture_host_inventory.py` to create a `capture-manifest.json` beside the aggregate report. The manifest records the shared capture session, capture start/end UTC timestamps, monotonic elapsed durations, per-probe timeout, Python/platform context, executable basenames and SHA-256 values, exact probe argument arrays, exit codes, per-probe run timestamps, probe capture timestamps/session IDs, raw report filenames/hashes and the aggregate report hash.
- When a QEMU log is supplied, the manifest also records the log filename/hash and parsed capture timestamp/session ID, including null metadata for legacy logs. Absolute executable paths are intentionally omitted to keep the manifest portable and avoid disclosing local directory structure.
- The manifest is written atomically after all probes and the aggregate report succeed; it is not self-hashed or embedded in the aggregate. On failure, the existing behavior remains: already written probe reports are preserved for diagnosis, but no complete aggregate/manifest pair is produced. SHA-256 fingerprints identify file bytes at capture time; they do not prove publisher identity, binary safety, hardware identity or physical GPU behavior.
- Chunk 46 adds assertions for executable/report/aggregate hashes, timestamps, elapsed durations, optional QEMU provenance and path redaction to the existing mock-driven capture tests. Host-inventory validation passed in [47317389665](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389665): 57 host-inventory, 9 matcher, 16 readiness and 48 Vulkan orchestration tests. The full Windows Trinity/QEMU build, binary smoke, host preflight and diagnostic artifact upload passed in [47317389845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47317389845).
- The capture orchestrator still does not start QEMU, select a GPU or infer the GL execution adapter. Physical tests across Intel/AMD/NVIDIA hybrid systems, external displays, QEMU render-adapter identity and Android guest behavior remain outstanding.

---

## 0. Completed checkpoint — Chunk 45 (2026-12-04)

- Chunk 45 adds `tools/ff-gpu/host-inventory/capture_host_inventory.py`, a one-command capture orchestrator. It invokes required DXGI, Vulkan and WGL executables plus an optional display-topology executable with the same `--capture-session-id`, or generates a fresh `ffgpu-<uuid>` token when none is supplied.
- The runner checks executable paths before starting, runs each probe with a bounded timeout, checks exit status and parses JSON, validates schema version / UTC timestamp / exact returned session ID, then stores per-probe payloads in an exclusive session directory and uses the existing assembler to write the aggregate JSON. An optional QEMU log is passed through to the assembler; a mismatched or missing runtime session remains visible in the aggregate.
- The runner refuses to reuse an existing session directory, which prevents stale aggregate files from appearing alongside a partial retry. It does not launch QEMU, alter probe payloads, select a GPU or infer the GL execution adapter. Manual probe commands and the standalone assembler remain supported.
- Chunk 45 host-inventory validation passed in [47314075559](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47314075559): 57 host-inventory tests (including the 12 capture-runner tests), 9 matcher tests, 16 readiness tests and 48 Vulkan orchestration tests. The Windows Trinity/QEMU build and all binary smoke/runtime-preflight/artifact steps passed in [47314075565](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47314075565).

---

## 0. Completed checkpoint — Chunk 44 (2026-12-04)

- Chunk 44 extends the QEMU startup log with one capture metadata record immediately before the main WGL context identity query. It carries a UTC timestamp at millisecond precision and an optional operator session label from `FF_GPU_CAPTURE_SESSION_ID`.
- The host assembler parses and validates the runtime record, adds it to `probe_capture_consistency.inputs`, includes it in session-ID comparison and expands the earliest/latest timestamp span. A supplied legacy log remains accepted but is represented as a missing provenance input. An absent ID or mismatch is explicit and never changes render-adapter identity.
- Chunk 44 host-inventory validation passed in [47311596741](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47311596741): 45 host-inventory tests, 9 matcher tests, 16 readiness tests and 48 Vulkan orchestration tests. The Express host-contract workflow passed both CTest tests in [47311596762](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47311596762).
- The full Windows Trinity/QEMU workflow passed every step in [47311596932](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47311596932), including pinned submodule verification, UCRT64 dependency/toolchain checks, configure, complete build, Windows QEMU binary smoke checks, runtime preflight and diagnostic artifact upload.
- The runtime capture marker is a collection-provenance aid only. It does not prove machine identity, unchanged hardware state or the GPU executing OpenGL work. Physical GPU/window validation and Android guest behavior remain outstanding.

---

## 0. Completed checkpoint — Chunk 43 (2026-12-04)

- Chunk 43 introduces shared C++ Windows capture metadata in `tools/ff-gpu/common/capture_metadata.h`. The DXGI adapter, Vulkan, WGL capability and display-topology probes emit `capture_metadata.captured_at_utc` (UTC, millisecond precision, sampled at probe start) and optional `capture_metadata.capture_session_id`, supplied through `--capture-session-id ID`.
- The host assembler validates the UTC timestamp and session-ID token, reports `probe_capture_consistency.status` as consistent, mixed, incomplete, missing-ID or legacy, and includes earliest/latest timestamps plus total span in milliseconds. Legacy report payloads remain accepted; malformed metadata, when present, is rejected.
- Capture session IDs are operator-supplied labels. Matching labels improve provenance but do not prove machine identity, unchanged hardware state or a QEMU render route.
- Chunk 43 host-inventory validation passed in [47304064107](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47304064107): 40 host-inventory tests, 9 matcher tests, 16 readiness tests and 48 Vulkan orchestration tests. The Windows QEMU build and all build/smoke/preflight/artifact steps passed in [47304749533](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47304749533). DXGI adapter, display-topology, WGL and Vulkan native probe workflow checks passed in [47304749544](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47304749544), [47304561272](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47304561272), [47304561168](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47304561168) and [47303950900](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47303950900), respectively.
- Physical tests across Intel/AMD/NVIDIA hybrid systems, external displays, QEMU render-adapter identity and Android guest behavior remain outstanding.

---

## 0. Current checkpoint — Chunk 42 (2026-12-04)

- Starting main head: `e10cb4b9ae823119e9500cfd5e26132b2ae912f3` (Chunk 41). Chunk 41 host-inventory CI passed in [47300309427](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47300309427): 32 host-inventory/evidence-pack tests, 9 matcher tests, 16 selection-readiness tests and 48 Vulkan orchestration tests. The full Windows Trinity/QEMU workflow also passed in [47300309486](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47300309486).
- Chunk 42 cross-correlates the HDC-associated active source path with the active QueryDisplayConfig path set selected for the QEMU HWND's monitor. Both sets come from one validated display-topology payload; a shared path, different active source path, missing HDC match, unavailable HDC mapping, and missing window context are distinct statuses.
- The cross-check is limited to display-path consistency. It does not identify the GPU executing OpenGL commands, establish a MUX route, or select a GPU. Render-adapter identity remains unresolved.
- Chunk 42 host-inventory CI passed in [47300801877](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47300801877) with 35 host-inventory/evidence-pack tests, 9 matcher tests, 16 readiness tests and 48 Vulkan orchestration tests. The full Windows Trinity/QEMU build passed in [47300801862](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47300801862).
- Physical testing across Intel/AMD/NVIDIA hybrid configurations and external displays remains outstanding.

---

## 0. Current checkpoint — Chunk 41 (2026-12-04)

- Starting main head: `cd9c98d0a0c5aae2883c97f9318fa8f85564e3a3` (Chunk 40). Chunk 40 is fully green: the Windows Trinity/QEMU build passed in [47292210386](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47292210386), host-inventory validation passed in [47292210228](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47292210228), and Express host contracts passed in [47292210516](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47292210516).
- Chunk 41 addresses the actual startup error branch in `express_gpu_render.c`: if `express_gpu_backend_query_identity()` fails, QEMU emits `[FF-GPU] host GL context identity unavailable; current context/driver query failed` and deliberately does not query the main WGL HDC through D3DKMT. The previous assembler only recognized the HDC line and rejected this valid failure-path log.
- The host-inventory parser now treats the main GL identity result as the primary required record. A successful result must be followed by exactly one HDC association record; a failed result must not contain an HDC association record. It represents the latter with `mapping_attempted=false`, `api_available=null`, and `display_source_correlation.status=context_identity_unavailable`.
- The schema keeps GL identity query availability separate from HDC mapping/API availability. It does not convert a skipped query into a false “D3DKMT API unavailable” claim, and it continues to leave render-adapter identity unresolved.
- Chunk 41 adds parser and aggregate tests for this branch and updates the capture guide and status record. Validation for this commit is pending; record exact workflow results here after CI completes.
- Physical GL identity failure reproduction, D3DKMT mapping across Intel/AMD/NVIDIA laptops, same-session DXGI/display capture and Android guest validation remain hardware/user-side gates.

---

## 0. Current checkpoint — Chunk 40 (2026-12-04)

- Starting main head: `d774186965c734dc5ad0a930c3db70e24c389732` (Chunk 39 documentation checkpoint). Chunk 39's host-contract workflow passed in [47289557717](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47289557717); the implementation and subsequent docs-head full Windows QEMU builds passed in [47289557722](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47289557722) and [47289685067](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47289685067).
- Chunk 40 makes the main-WGL HDC association record usable in normal runtime captures. The main GL identity and HDC association diagnostics now use direct `printf` and `fflush(stdout)`; they no longer depend on `express_printf`, which can be compiled as a no-op when debug logging is disabled.
- The host-inventory assembler accepts optional `--emulator-log`. It requires exactly one recognized `[FF-GPU] main WGL context HDC adapter association` line, parses either a successful D3DKMT mapping or explicit API/open failure, and hashes the raw log input. A missing/malformed/duplicate record is rejected rather than guessed.
- The assembler correlates a successful HDC adapter LUID to DXGI by exact LUID only, then correlates its `VidPnSourceId` against active display paths using both exact normalized source adapter LUID and exact source ID. Multiple active paths sharing that pair are retained, duplicate DXGI LUIDs are ambiguous, and no-match outcomes remain explicit.
- All output fields continue to preserve `render_adapter_luid=null`, `render_adapter_identity=unresolved` and no runtime GPU selection. The HDC-associated adapter/output is not claimed as the OpenGL render GPU, especially on hybrid laptops.
- Eight new host-inventory tests cover exact joins, source-ID mismatch, duplicate DXGI ambiguity, API-unavailable/open-failure cases, close status preservation, malformed/multiple log records and render-LUID overclaim rejection; the CLI test also verifies raw-log hashing. Chunk 40's Windows Python workflow result must be checked before marking the chunk validated.
- Physical D3DKMT mapping on Intel/AMD/NVIDIA hardware and same-session HDC/DXGI/display capture remain outstanding.

---

## 0. Current checkpoint — Chunk 39 (2026-12-04)

- Starting main head: `9c90ee994dfcbee985590f484a6d4ae8db7b6f91` (Chunk 38). The previous WGL hardening contract workflow passed in [47287300547](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47287300547), and the full Windows QEMU build, binary smoke, host runtime preflight and diagnostic artifact upload passed in [47287300667](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47287300667).
- Chunk 39 upgrades the renderer backend identity record to ABI v3 and adds an optional `context_dc_adapter` section containing D3DKMT API availability, open/close NTSTATUS, LUID high/low parts and VidPN source ID.
- During startup identity capture, the actual current HDC of the verified main GLFW/WGL compositor context is passed to `D3DKMTOpenAdapterFromHdc`. The temporary D3DKMT adapter handle is closed through `D3DKMTCloseAdapter`. Function pointers are resolved dynamically from `gdi32.dll`, so absence of either entry point is non-fatal and does not add a hard import dependency.
- The log uses the exact label `main WGL context HDC adapter association` and continues to emit `render_adapter_luid=unresolved`. The API maps an HDC to its associated adapter/output; this is evidence for the native context DC and source path, not proof of the physical GL render engine on hybrid laptops.
- The C99 mock-backend test checks propagation of the optional HDC adapter fields, LUID and source ID and verifies identity-record clearing on failure. Protocol-contract CI and full Windows QEMU CI for this chunk are triggered by the implementation commit and must be checked before marking complete.
- Remaining validation: exercise the D3DKMT lookup on physical Intel/AMD/NVIDIA systems, correlate the HDC LUID and VidPN source with same-session DXGI and QueryDisplayConfig captures, and separately determine actual render-engine use. No runtime adapter selection is added.

---

## 0. Current checkpoint — Chunk 38 (2026-12-04)

- Starting main head: `6da1980739429025a96161d7a7242dacf9574a0c` (Chunk 37 documentation checkpoint). Chunk 37's full Windows QEMU build passed in [47284325212](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325212); the later documentation-head QEMU build passed in [47284806329](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284806329). The host-inventory suite passed in [47284806354](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284806354).
- Chunk 38 hardens the inherited WGL context lifecycle. `egl_makeCurrent` now returns a status instead of only logging errors. For pbuffer contexts it rejects missing context-to-DC mappings, checks `wglMakeCurrent`, and confirms that `wglGetCurrentContext()` and `wglGetCurrentDC()` equal the requested HGLRC/HDC. Explicit unbind succeeds only when WGL reports both current handles as null.
- The generic backend propagates shared-pbuffer bind/unbind failure as `EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION`. Initialization verifies the main GLFW window and its native WGL HGLRC/HDC are actually current. The startup identity query refuses to call `glGetString` unless the current GLFW window and WGL context are exactly the emulator's main compositor context.
- The C99 contract test now also covers failed unbind-result propagation. Both CI workflows passed: the protocol-contract test in [47287300547](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47287300547), and the full Windows UCRT64 QEMU build, binary smoke, host preflight and artifact upload in [47287300667](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47287300667).
- This is context-binding integrity, not GPU adapter selection. GL strings still do not expose a stable DXGI LUID; physical Intel/AMD/NVIDIA pbuffer creation/sharing, per-window routing, actual rendering and guest validation remain outstanding.

---

## 0. Current checkpoint — Chunk 37 (2026-12-04)

- Starting main head: `6ea06a0d2898bdba2055084c6cbe416c28b8f673` (Chunk 36 documentation checkpoint). Chunk 36's native display-topology workflow and host-inventory Python workflow passed; its full Windows QEMU build passed in [47268488563](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268488563).
- Chunk 37 extends tools/ff-gpu/display-topology-probe with optional `--hwnd HWND` and `--pid PID`. Explicit HWND mode targets one exact window. PID mode chooses the largest visible, unowned top-level window belonging to that process.
- The probe uses MonitorFromWindow(MONITOR_DEFAULTTONEAREST) and GetMonitorInfoW to capture the monitor with the largest window-rectangle intersection (nearest fallback), its GDI device name and rectangle. It maps that name case-insensitively to active QueryDisplayConfig source path(s) and emits matching path indices, window/process IDs, title/class, visibility and monitor metadata.
- Host inventory validation joins the selected window's path indices to the topology report, verifies each indexed source GDI name equals the selected monitor name, then includes correlated path records and exact-LUID DXGI identity joins. Invalid indices, wrong monitor names, duplicate indices, or any asserted render-adapter LUID are rejected.
- Explicit limitation: this identifies the Windows monitor/source path for the selected window position. It does not identify the GPU which rendered the HWND's OpenGL context, QEMU's render adapter or a specific Vulkan present queue. A window spanning monitors is represented by the monitor with largest intersection, not a multi-monitor coverage report.
- Host-inventory workflow passed in [47284325254](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325254): 22 host-inventory, 9 matcher, 16 readiness and 48 Vulkan validation tests; compileall passed. Five added tests verify successful window-path join, out-of-range path rejection, monitor-name mismatch rejection, render-identity overclaim rejection and unmatched-monitor preservation.
- The corrected native Windows build/API-JSON self-test and standard topology JSON smoke passed in [47284325208](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325208). The self-test covers decimal/hex/invalid selector parsing, creates a hidden Win32 window, resolves its monitor, maps its GDI name to active path(s), serializes window_context JSON and verifies no render adapter is claimed.
- The full Windows QEMU build for the Chunk 37 implementation head `09d0c9523f729f6d942fff1bf017659f428ea6fd` completed successfully in [47284325212](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284325212). The subsequent docs-head QEMU build [47284806329](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284806329) and host-inventory workflow [47284806354](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47284806354) also passed. Physical laptop/window validation, actual QEMU render-adapter identity, guest boot and game compatibility remain outstanding.

---

## 0. Current checkpoint — Chunk 36 (2026-12-04)

- Starting main head: `50f730dc4c28467291d22b0def485214b95bcfd5` (Chunk 35 documentation checkpoint). Its full Windows QEMU build and host Python workflow both passed in [47265864719](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265864719) and [47265864785](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265864785).
- Chunk 36 adds the Windows-only C++20 tool tools/ff-gpu/display-topology-probe. It calls GetDisplayConfigBufferSizes and QueryDisplayConfig with QDC_ONLY_ACTIVE_PATHS, retries a changing topology buffer, and uses DisplayConfigGetDeviceInfo to obtain source GDI name, target monitor name/device path, and source/target adapter device paths. The JSON reports both source and target adapter LUIDs, IDs, connector technology, rotation/scaling, refresh rate, target availability and API query errors.
- Host inventory assembly gains optional `--display-topology`. It validates the active-path schema and correlates source and target LUIDs to DXGI records only by exact normalized LUID; duplicate LUIDs are ambiguous and unmatched values remain unresolved.
- This is Windows active desktop source-to-target topology, not the render adapter of an arbitrary app or a per-HWND QEMU present trace. It does not prove physical MUX wiring, cross-adapter copies, QEMU renderer selection or visual output. Emulator render/presentation LUIDs remain null.
- Native Windows build/JSON smoke passed in [47268339642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268339642): MSVC configured and compiled the C++20 probe and the JSON smoke captured one active display path on the hosted runner. The expanded host-inventory Python workflow passed in [47268225355](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268225355): 17 host-inventory, 9 matcher, 16 readiness and 48 Vulkan validation tests. The full Trinity/QEMU build on this current implementation head is still running in [47268339646](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47268339646); the preceding full Windows QEMU build on Chunk 35 passed in [47265864719](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265864719).
- Physical laptop validation is needed with internal and external displays connected/disconnected. Windows remote/non-console sessions may not expose the same display topology and the tool reports API errors instead of guessing.

---

## 0. Current checkpoint — Chunk 35 (2026-12-04)

- Starting main head: `120d06bf2135a7b9bf23ad1d882cbabc08e5739f` (Chunk 34 documentation checkpoint).
- Before Chunk 35, both outstanding full Windows UCRT64 QEMU builds completed successfully: implementation commit `c2cf69b5fa428b6a0399d84dd311c968ecdd253c` in [47169091824](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47169091824) and documentation head `120d06bf2135a7b9bf23ad1d882cbabc08e5739f` in [47169336136](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47169336136). Both passed UCRT64 setup, pinned libslirp verification, QEMU configure/build, binary smoke tests, Windows runtime preflight and diagnostic artifact upload.
- Chunk 35 adds tools/ff-gpu/vulkan-validation/assemble_evidence_pack.py and its synthetic unit tests. It joins the exact inventory, readiness, device-creation validation and presentation validation captures; checks cross-report SHA-256 provenance, normalized LUID and PCI vendor/device identity; requires the known runner checks to pass; and verifies result metadata against native probe payload fields.
- The aggregate distinguishes standalone logical-device creation from the Win32 surface/swapchain/submit/present result. It retains runtime_adapter_selection_applied=false, QEMU render/presentation LUIDs null, visual_output_human_verified=false and display_routing_identity=unresolved.
- The device-creation and presentation reports are independent captures. The pack does not claim a shared process, session or workload. A successful API present does not prove human-visible output, physical display routing or QEMU renderer integration.
- The Chunk 35 Windows Python workflow passed in [47265703454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703454): compileall, 10 host-inventory tests, 9 matcher tests, 16 readiness tests and 48 combined Vulkan validation tests, including 16 new evidence-pack tests. The full QEMU workflow for this documentation head, [47265703442](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703442), is still in progress at MSYS2 dependency installation; earlier full Windows builds for Chunk 34 passed in [47169091824](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47169091824) and [47169336136](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47169336136).
- Physical Intel/AMD/NVIDIA laptop evidence, real monitor-visible output, display/MUX routing, Android boot/ADB and Free Fire MAX compatibility remain outstanding.

---

## 0. Current checkpoint — Chunk 34 (2026-12-03)

- Starting main head: `ad08deb2d17282b14b3e8d3a95a36c6eb8ddd0e9` (Chunk 33 documentation checkpoint).
- Chunk 33 was validated by dedicated Windows workflow [47164175894](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47164175894): compileall, 10 host-inventory tests, 9 matcher tests, 16 selection-readiness tests and 14 LUID-bound Vulkan device-creation runner tests passed.
- The full Windows QEMU build and host preflight for Chunk 33 passed in [47164514699](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47164514699); the Python test workflow also passed on the subsequent docs commit in [47164514736](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47164514736).
- Chunk 34 adds tools/ff-gpu/vulkan-validation/run_present_probe.py. It reuses Chunk 33's readiness/inventory hash preflight, then invokes ff-gpu-vulkan-present-probe.exe --json --luid HIGH:LOW using an argument array (no shell).
- The runner checks process exit and JSON schema, exact requested LUID, vendor/device IDs against the readiness candidate, surface/swapchain creation, submitted/presented frame flags, both graphics/present queue-family indices, positive swapchain image count and extent, supported clear method, and VkResult success.
- It records inventory/readiness/probe hashes, process output and timeout status. Result metadata deliberately keeps QEMU runtime selection false, QEMU render/presentation LUIDs null, display routing unresolved and visual output human verification false.
- Mock-driven tests cover transfer-clear and color-attachment paths, stale/non-ready readiness, identity mismatch, required presentation milestones, missing queue/extent/image evidence, invalid JSON, nonzero exit and timeout. CI pending.
- A real pass must be run on physical Windows laptops with installed Intel/AMD/NVIDIA Vulkan drivers. Even a successful probe validates only the standalone diagnostic present path and does not prove human-visible output on the intended monitor, laptop MUX routing or QEMU renderer integration.

---

## 0. Current checkpoint — Chunk 33 (2026-12-03)

- Starting main head: `28b3a18f6eb9b43c482c94d24cd850e64805838c` (Chunk 32 documentation checkpoint).
- Chunk 32 was validated by dedicated Windows workflow [47159308415](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47159308415): compileall, 10 host-inventory tests, 9 matcher regression tests and 16 selection-readiness tests passed.
- The full Trinity/QEMU Windows build for the same implementation passed every step in [47159654482](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47159654482), including configure, full x86_64 build, CLI smoke, host runtime preflight and diagnostic artifact upload.
- Chunk 33 adds tools/ff-gpu/vulkan-validation/run_selected_probe.py. It requires the consolidated inventory, a candidate-ready Vulkan readiness report, the exact inventory hash referenced by that report, and the built ff-gpu-vulkan-probe.exe.
- The runner invokes the probe as an argument array (never through a shell) with --json and the explicit LUID. It records inventory/readiness/probe hashes, command, stdout/stderr, timeout/exit status, and parsed selection result.
- A success requires successful process exit, Vulkan availability, an exact requested LUID, one matching selected-device record and vendor/device IDs, a graphics queue, logical-device creation, and VkResult 0. Failures/timeouts still produce a JSON failure report.
- The runner does not auto-select, alter QEMU or Windows graphics preferences, call WGL affinity APIs, or set a runtime adapter. QEMU render/presentation LUIDs remain null.
- Validation: dedicated Windows workflow [47164175894](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47164175894) passed compileall, 10 host-inventory tests, 9 matcher regression tests, 16 selection-readiness tests and all 14 Vulkan orchestration tests. The full Windows QEMU workflow [47164175719](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47164175719) is still running at MSYS2 dependency installation; its build/smoke/preflight/artifact result is not yet confirmed.
- A real success still requires running the built probe on a physical Windows laptop with a Vulkan driver. This validates minimal logical-device/graphics-queue creation only, not rendering, presentation or QEMU integration.

---

## 0. Current checkpoint — Chunk 32 (2026-12-03)

- Starting main head: `31fd070ee34b2cbd28b6003503be0bb597f7aadb` (Chunk 31).
- Chunk 31 validation is fully green: host inventory assembler and matcher regression workflow [47153884040](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47153884040), plus full Windows Trinity/QEMU build, CLI smoke, host preflight and artifact upload [47153883942](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47153883942).
- Chunk 32 adds the read-only selection-readiness evaluator under tools/ff-gpu/selection-readiness. It accepts an explicit preferred render-adapter LUID and evaluates only a unique exact DXGI/Vulkan correlation with matching vendor/device IDs and a reported Vulkan graphics queue.
- The evaluator refuses implicit default/best-GPU selection, enumeration-order and name-based fallback. Without an explicit LUID it lists candidates and returns explicit_preference_required.
- For Vulkan it can mark a device as a candidate for the existing standalone Vulkan probe; it does not create a Vulkan device. The standalone probe must still perform and report the actual device-creation attempt.
- For WGL it always reports wgl_runtime_selection_not_implemented. It preserves NVIDIA/AMD extension advertisement as a capability signal only; unavailable extension data stays unknown. No Intel selection mechanism is inferred.
- All output reports keep runtime_adapter_selection_applied=false and render/presentation LUIDs null. The inherited QEMU/WGL renderer is not changed.
- Validation: dedicated Windows workflow [47159308415](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47159308415) passed compileall, 10 host-inventory tests, 9 matcher regression tests and all 16 selection-readiness tests. The full Windows QEMU build [47159308359](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47159308359) is a separate run and remains in progress; it is not required to validate this Python-only evaluator.
- Physical Intel/AMD/NVIDIA laptop capture and adapter creation/rendering remain outstanding. This chunk does not claim runtime GPU selection, actual rendering, presentation routing, Android boot or game compatibility.

---

## 0. Current checkpoint — Chunk 31 (2026-12-03)

- Starting main head: 16aa6218b6040e8dbbc60be927c07c5a82c11349 (Chunk 30 documentation checkpoint).
- Chunk 30's WGL probe workflow passed in [run 47150441250](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47150441250): MSVC configure/build, exact-token self-test and JSON tri-state contract succeeded. The hosted runner created a WGL context but exposed no ARB/EXT extension string; affinity capability correctly remains unknown there.
- The complete Windows QEMU build on the Chunk 30 implementation passed in [run 47150884612](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47150884612), including parser/manifest checks, UCRT64 configure/build, CLI smoke, host preflight and diagnostic artifact upload.
- Chunk 31 adds tools/ff-gpu/host-inventory/assemble_host_report.py. It reads caller-captured DXGI, Vulkan and WGL JSON; calls the existing strict exact-LUID DXGI/Vulkan matcher; records each source filename and SHA-256; and assembles the complete input inventories, correlations and warnings.
- The report keeps WGL GL strings separate from DXGI/Vulkan LUIDs. It reports DXGI attached-output counts as output inventory, not an HWND/display route. Emulator render-adapter and presentation-adapter LUIDs deliberately remain null.
- Vulkan-unavailable reports are accepted as partial inventory. WGL affinity flags must be boolean only when the WGL extension string is available and JSON null when unavailable.
- Chunk 31 adds unit tests for identity separation, unmatched/conflicting records, WGL tri-state data, missing Vulkan, malformed contracts and CLI/source hashes, plus a Windows Python CI workflow.
- Validation pending: new host-inventory workflow and matcher regression suite. Physical Intel/AMD/NVIDIA capture remains outstanding; no rendering or renderer-adapter selection is claimed.

---
---
# FF-GPU Runtime — Development Handoff

## 0. Current checkpoint — Chunk 29 (2026-12-03)

- Starting main head: f3fd06c490cd2e4a7a44f8de8e9b1dc139582e32 (Chunk 28).
- Chunk 28 is fully validated by Windows CI run [47142082351](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47142082351): guest smoke harness parser/manifest checks, UCRT64 setup, configure, full QEMU build, CLI smoke tests, Windows host preflight and artifact upload all passed.
- Chunk 29 adds scripts/windows/ff-gpu-accel-probe.ps1. It starts a minimal q35 machine with the explicitly requested WHPX or TCG accelerator, pauses execution, negotiates QMP capabilities over stdio, sends QMP quit, and records process exit status plus QMP/stderr logs.
- The probe requires no disk image, firmware download, Android guest, display window or game. It distinguishes QEMU advertising WHPX from actually initializing a minimal machine using that accelerator.
- A CI parser/contract test validates the PowerShell source and required QMP/exit-code path. CI does not execute WHPX because hosted Windows virtualization availability is not a portable guarantee.
- Validation pending: fresh CI must pass parser checks, full QEMU build, host preflight and artifact upload. Physical WHPX validation requires running the probe on the user's Windows host with WHPX available. TCG can be run as a control comparison.
- A successful WHPX probe does not establish GPU adapter selection, graphics rendering, display presentation, Android guest boot/ADB or Free Fire MAX compatibility.

---

## 0. Current checkpoint — Chunk 28 (2026-12-03)

- Starting main head: 3ff144692acdf97cb270cc0fd0a3bb6cb8294387 (Chunk 27).
- Chunk 27 is fully validated by Windows CI run [47137358393](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47137358393): checkout, pinned libslirp verification, UCRT64 package/toolchain setup, configure, full QEMU build, CLI smoke tests, Windows runtime preflight and diagnostic artifact upload all passed.
- Run artifact [15743435651](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47137358393/artifacts/15743435651) is a seven-day CI diagnostic package (45,336,998 bytes); it is not a self-contained release distribution.
- Chunk 28 adds scripts/windows/ff-gpu-guest-smoke.ps1, an opt-in headless boot and ADB-over-TCP harness for a caller-supplied, already installed Android x86_64 raw/qcow2 disk. It requires a completed manifest with official HTTPS source, version/license information, exact SHA-256, Android release/API, ABI, disk format/interface and ADB TCP port.
- The harness verifies the base image SHA-256 and boots a timestamped qcow2 overlay so the original disk is not modified. It captures QEMU/serial/ADB logs, waits for sys.boot_completed=1, verifies the actual release/API/ABI, and records the build fingerprint. It never downloads an image.
- A deliberately incomplete manifest example and a PowerShell parser/schema test are included. The Windows CI workflow runs the parser/schema test but does not download or boot an Android image because no source/licensed guest image has been selected or pinned.
- Follow-up hardening corrects runtime DLL PATH setup, checks that the chosen host ADB port is free before starting QEMU, and retries adb connect while waiting for device enumeration.
- Chunk 28 CI validation passed in [run 47142082351](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47142082351), including guest-harness parser/schema validation, full QEMU build, CLI smoke, host preflight and artifact upload. A real boot/ADB result still requires a legally sourced disk and completed manifest supplied on a physical Windows laptop; none is claimed here.
- This chunk does not establish WHPX initialization, actual GPU rendering/selection, guest-side Trinity Express ABI compatibility, or Free Fire MAX compatibility.

---

## 0. Current checkpoint — Chunk 27 (2026-12-03)

- Starting main head: d33b6425ce4831b8eb9345ee530ef941e628e120 (Chunk 26).
- Chunk 26 CI run [47126867537](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47126867537) completed the full UCRT64 setup, configure, QEMU build and CLI smoke checks. The preflight did not run: the MSYS2 shell's minimal PATH does not include the PowerShell 7 installation, so the command `pwsh` failed with exit 127 / `pwsh: command not found`.
- Chunk 27 retains the preflight step inside the UCRT64 shell but invokes PowerShell 7 through the known GitHub Windows runner path `/c/Program Files/PowerShell/7/pwsh.exe`. An explicit executable check produces a targeted error if the runner image ever moves that installation.
- This preserves the UCRT64 environment for QEMU child processes while avoiding dependence on the restricted MSYS2 PATH to locate PowerShell itself. The optional `-RuntimeLibraryDirectory` fallback from Chunk 26 remains available.
- Validation pending: fresh Windows CI must complete preflight and artifact upload. Do not mark the preflight fix validated before that run passes.
- Host preflight remains distinct from WHPX initialization, Android guest boot/ADB, actual physical GPU rendering, and Free Fire MAX compatibility. No Android guest image is pinned yet.

---

## 0. Current checkpoint — Chunk 26 (2026-12-03)

- Starting main head: 71f4daba2a8a9d24ae73e3c8a5e8ad7d235b1bf9 (Chunk 25).
- Chunk 25 CI run [47124064670](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47124064670) completed the full Windows QEMU build and all three CLI smoke checks successfully; only the PowerShell preflight failed.
- The diagnostic artifact [15732547057](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47124064670/artifacts/15732547057) contained empty child-process output and exit code -1073741515 (Windows status 0xC0000135, STATUS_DLL_NOT_FOUND) for QEMU and qemu-img. This isolated the problem to the runtime DLL search path in the PowerShell step, not compilation or malformed QEMU command output.
- Chunk 26 changed the preflight step to the MSYS2 UCRT64 shell, but its first CI attempt failed before PowerShell launched because the shell's minimal PATH did not include the PowerShell 7 executable. Chunk 27 invokes PowerShell by absolute runner path.
- The preflight script now accepts optional -RuntimeLibraryDirectory to prepend an explicit dependency directory to PATH, records that directory in summary.json, and emits a specific 0xC0000135 hint when Windows cannot locate a dependent DLL.
- The Windows preflight documentation explains the UCRT64 DLL path requirement. A fresh CI run is the validation gate; do not mark Chunk 26 validated until preflight and artifact upload pass.
- This is still host executable preflight only. It does not prove WHPX initialization, Android boot/ADB, physical laptop GPU selection/rendering, or Free Fire MAX compatibility. No guest image is pinned yet.

---

## 0. Current checkpoint — Chunk 25 (2026-12-03)

- Previous main head: 4c172f1bdfb60236a93ce7fa9d76f6c6cebe23ca (Chunk 24).
- Windows build and CLI smoke checks passed in run [47121290338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47121290338); the newly added host preflight step alone failed. The run successfully completed checkout, pinned libslirp verification, UCRT64 setup, configure, full QEMU build, and version/machine/qemu-img smoke checks.
- Root cause: the preflight used PowerShell native-command redirection (2>&1) while ErrorActionPreference was Stop. QEMU/qemu-img can write normal version/help text to stderr; PowerShell converted that stream to an error record, the catch path assigned synthetic exit code 9009, and the script marked otherwise successful probes as failures.
- Chunk 25 replaces shell redirection with System.Diagnostics.Process, redirects stdout and stderr independently, drains both streams asynchronously, and records the real process ExitCode. It retains combined logs and adds separate stdout/stderr files. Required probes now fail only when their process exit code is non-zero or the executable cannot start.
- The workflow now attempts to upload diagnostics with always() and warns rather than failing when expected artifacts are absent, so a failed preflight can still preserve the QEMU binaries and available reports for diagnosis.
- Validation pending: a new Windows CI run must verify native process capture, report generation, and artifact upload. No Android guest boot, ADB, WHPX initialization, or actual GPU-rendering proof is claimed.
- Continue with guest-image selection only after this preflight passes. No Android x86_64 image is currently pinned; record its source, version, license, API, ABI and boot configuration before guest boot automation.

---

## 0. Current checkpoint — Chunk 24 (2026-12-03)

- Previous confirmed main head: `46275ac8656f99390598e9c6921435449bbd942c` (Chunk 23).
- Chunk 23 is fully validated by Windows build/smoke/artifact run [47118116320](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47118116320). All job steps completed successfully, including full QEMU build, QEMU version, machine-list checks, qemu-img version, and diagnostic artifact upload.
- Artifact: `ff-gpu-qemu-win64-ci-46275ac8656f99390598e9c6921435449bbd942c`, 45,330,609 bytes, retained until 2026-12-10 13:50 UTC. It contains QEMU executables, qemu-img, CLI outputs and build manifest. It is not a self-contained application package.
- Chunk 24 adds `scripts/windows/ff-gpu-preflight.ps1`, a Windows-only host preflight. It verifies QEMU startup and required CLI probes, collects machine/accelerator/display help output, hashes the QEMU executable, and records Windows OS, CPU, and WMI display-adapter inventory in JSON and Markdown reports. It does not launch a guest.
- The Windows workflow runs the preflight after build smoke checks and adds its reports to the diagnostic artifact.
- Chunk 24's Windows run [47121290338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47121290338) built and smoke-tested QEMU successfully but failed in the PowerShell probe wrapper. Native stderr was treated as a terminating PowerShell error, creating a synthetic failure status; Chunk 25 corrects stream capture and process exit-code handling.
- No Android image is pinned in the repository. The next dependency is an explicitly selected/legal Android x86_64 guest image and repeatable boot configuration. Do not add a guessed or silent guest download.
- Remaining gates: actual Windows laptop run, Android boot/ADB, guest-side Express ABI provenance, physical Intel/AMD/NVIDIA GPU and display-path validation, renderer integration, and target-application compatibility.

---

## 0. Current checkpoint — Chunk 23 (2026-12-03)

- Previous confirmed main head: `30b650d5051dd859510374d85a75478dcf966488` (Chunk 22).
- **First complete Windows QEMU build passed:** [run 47115884918](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47115884918) completed all setup, submodule, UCRT64, configure and build steps successfully. Its log confirms `LINK x86_64-softmmu/qemu-system-x86_64w.exe` followed by generation of `x86_64-softmmu/qemu-system-x86_64.exe`.
- Host protocol-contract tests passed in [run 47115884785](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47115884785). These remain host-only tests and do not establish the unavailable proprietary guest Express ABI.
- Chunk 23 extends `.github/workflows/main.yml` with runtime CLI smoke checks for the generated QEMU binary (`--version` and `-machine help`) and `qemu-img --version`. It checks both Windows executable variants and uploads a seven-day CI diagnostic artifact containing the binaries, smoke output and build manifest.
- The uploaded artifact is intentionally **not** an installable or self-contained runtime distribution: this workflow does not bundle and validate all Windows DLL dependencies, firmware/BIOS assets, an Android guest image, or a UI/installer.
- Chunk 23 validation passed in [run 47118116320](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47118116320): QEMU build, version/machine/qemu-img smoke checks, and upload of the 45.3 MB seven-day diagnostic artifact all succeeded. Physical Windows laptop execution, Android guest boot/ADB, and physical Intel/AMD/NVIDIA GPU rendering remain separate gates.
- Non-blocking configure issue still recorded for follow-up: `tests/docker/docker.py` imports the POSIX-only `pwd` module under Windows and emits a traceback; configure continues and the current full build succeeds.
- Next milestone after the smoke run: establish a reproducible local launch/boot test with a selected Android guest image and collect QEMU startup/ADB evidence. Do not claim GPU rendering from build or CLI checks.

---

## 0. Current checkpoint — Chunk 22 (2026-12-03)

- Previous confirmed main head: `7b537e159be81396ea9f54041f5b06649644be41` (Chunk 21).
- Windows QEMU build [47113631014](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47113631014) passed UCRT64 dependency installation, compiler/toolchain verification, binutils aliases and QEMU configure, then compiled beyond `glv1.c` and failed in `hw/express-gpu/egl_window_wgl.c`. Fatal diagnostics: missing `printf` declaration (`<stdio.h>`) and assignment of `GetProcAddress()`'s `FARPROC` result to the custom `WGLproc` type. The log also showed an always-true NULL comparison on the imported `wglGetProcAddress` function, a non-prototype `egl_createContext()` declaration, and pointer-format warnings.
- Chunk 22 adds explicit `<stdio.h>`/`<stdlib.h>` includes, aliases `WGLproc` to Windows' `FARPROC`, calls imported `wglGetProcAddress()` directly and falls back to `GetProcAddress()` only when the module is loaded and the WGL lookup returns NULL. It also uses a strict `(void)` prototype and corrects pointer/last-error format strings. This is a loader compile/type repair; it does not add GPU selection or change renderer behaviour.
- Host-contract workflow [47113631002](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47113631002) passed independently; it does not compile the complete QEMU renderer.
- Configure also logged a non-blocking Python `ModuleNotFoundError: No module named 'pwd'` from optional `tests/docker/docker.py`; configure continued and compilation began. Track this Windows portability issue separately.
- Windows QEMU build [47115884918](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47115884918) completed successfully, including the final link and generated Windows x86_64 executable. Host-contract tests [47115884785](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47115884785) also passed. Chunk 22 is validated; CLI execution/diagnostic artifact retention are being added in Chunk 23.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---

## 0. Current checkpoint — Chunk 21 (2026-12-03)

- Previous confirmed main head: `69c7389f787d3bc67bcca9653f91c29aef6174e0`.
- Windows QEMU build [47111689565](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689565) passed UCRT64 dependency installation, compiler/toolchain checks, binutils aliases and QEMU configure, then compiled beyond `egl_display_wgl.c` and failed in `hw/express-gpu/glv1.c`. The compile errors were: a numeric VBO byte offset passed directly to `glVertexAttribPointer()` instead of a pointer-shaped buffer offset, and two `glShaderSource()` calls passing `char **` where GLAD requires const-qualified GLchar string pointers. The same translation unit also queried GL object names into unsigned `GLuint` outputs despite `glGetIntegerv()` requiring `GLint *`.
- Chunk 21 adds a local pointer-width-safe VBO offset helper that converts the existing byte offset through `uintptr_t`; the corresponding array buffer remains bound at the call site. It changes the queried VAO/VBO locals to `GLint` and casts them back to `GLuint` only for the GL bind calls. Shader-source storage is now `const GLchar *`, matching the GLAD `glShaderSource` API. The `prepare_draw_texi` declaration is also made a proper `void` prototype.
- Host-contract workflow [47111689333](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689333) passed independently; it does not compile the complete QEMU renderer.
- **Chunk 21 source compile was followed by run 47113631014; see the Chunk 22 checkpoint above. Validation pending:** fresh Windows UCRT64 compile/link and host-contract CI for Chunk 21. No full QEMU build success is claimed.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---
## 0. Current checkpoint — Chunk 20 (2026-12-03)

- Previous confirmed main head: `8689789d41a4387033b4310b1eaab5be3608797d`.
- Windows QEMU build [47110503483](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503483) passed UCRT64 dependency installation, toolchain verification, binutils aliases and QEMU configure, then compiled through `egl_surface.c` and failed in `hw/express-gpu/egl_display_wgl.c`. Two compile errors came from assigning the address of the enclosing `Egl_Display_WGL` object to an `Egl_Display *`, and passing an `Egl_Display_WGL *` to `init_wgl_extension(Egl_Display *)`. The type layout embeds `Egl_Display` as the first member of `Egl_Display_WGL`.
- Chunk 20 now obtains the base pointer from `&default_wgl_display.display`, returns that exact pointer through `display_point`, and passes the existing base `display` argument into `init_wgl_extension()`. It also changes `add_window_independent_config()` to accept `const EGLint *`, because the helper only reads the candidate values and WGL's static candidate arrays are const-qualified. This removes the associated discarded-qualifier warnings without changing configuration generation.
- Host-contract workflow [47110503549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503549) passed independently; it does not compile the complete QEMU renderer.
- Windows build [47111689565](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689565) checked Chunk 20, passed UCRT64 setup/configure and advanced beyond `egl_display_wgl.c`; the next compile blocker was in `glv1.c` and is recorded under Chunk 21 above. Host-contract run [47111689333](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47111689333) passed independently. The complete QEMU build remains unverified.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---

## 0. Current checkpoint — Chunk 19 (2026-12-03)

- Previous confirmed main head: `68f8312b51cf8cf52357e214bd460cf1221e15c2`.
- Windows QEMU build [47108729672](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729672) passed UCRT64 dependency setup, compiler/toolchain checks, binutils aliases and QEMU configure (SDL/WHPX enabled), then compiled through `egl_trans.c` and failed in `hw/express-gpu/egl_surface.c`. The compile-stopping error was a bare `return;` inside non-void `d_eglCreateImage()`; the same function already returns `-1` for a null attribute list.
- Chunk 19 returns `-1` for the missing shared-context failure path, matching the existing error sentinel. It also declares all `glGetIntegerv` binding-query outputs as `GLint` (the API's required output type), then converts them to `GLuint` at the `glBind*` restore calls. No guest transport, function IDs, GPU selection policy or renderer semantics are changed.
- Host-contract workflow [47108729340](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729340) passed independently; it does not compile the complete QEMU renderer.
- Windows build [47110503483](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503483) checked Chunk 19, passed UCRT64 setup/configure and advanced beyond `egl_surface.c`; the next compile blocker was in `egl_display_wgl.c` and is recorded under Chunk 20 above. Host-contract run [47110503549](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47110503549) passed independently. The complete QEMU build remains unverified.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---

## 0. Current checkpoint — Chunk 18 (2026-12-03)

- Previous confirmed main head: `858ec878b4c61e058e0f4af3c4254f81206321ba`.
- Windows QEMU build [47106788635](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47106788635) passed UCRT64 dependency setup, toolchain checks, binutils aliases and QEMU configure (SDL/WHPX enabled), then failed in hw/express-gpu/egl_trans.c.
- The five compiler errors exposed API/transport type mismatches: eglGetSyncAttrib writes EGLAttrib rather than EGLint; eglCreateSync attribute lists use pointer-width EGLAttrib entries, not EGLint entries; eglQueueBuffer carries an opaque uint64_t Graphic_Buffer ID rather than an EGLImage pointer; and d_eglSwapBuffers internally treats its two timing outputs as Guest_Mem scatter/gather descriptors even though its public helper signature declared int64_t pointers.
- Chunk 18 changes the sync-attrib result buffer to EGLAttrib width; adds bounded EGLAttrib-list scanning with memcpy for the packed (potentially unaligned) argument buffer and an aligned copy for the callee; passes queue-buffer IDs as uint64_t; changes d_eglSwapBuffers declarations/definition to accept Guest_Mem * and uses those descriptors directly; and validates both output descriptor lengths before dispatch.
- Host contract workflow [47106788746](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47106788746) passed independently; it does not compile the complete QEMU renderer.
- Windows build [47108729672](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729672) checked the Chunk 18 tree, passed UCRT64 setup/configure and advanced beyond `egl_trans.c`; the next compiler blocker was in `egl_surface.c` and is recorded under Chunk 19 above. Host-contract run [47108729340](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47108729340) passed independently. The complete QEMU build remains unverified.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---
## 0. Current checkpoint — Chunk 17 (2026-12-03)

- Previous confirmed main head: `f3679a9ed14b4e52ef75a18d2399cbe1f4509959`.
- Windows QEMU build [47104927226](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47104927226) checked out Chunk 16 and passed pinned libslirp verification, MSYS2 UCRT64 dependency installation, toolchain/package checks, binutils aliases and QEMU configure (SDL/WHPX enabled). The build advanced beyond glv3_vertex.c and failed in glv3_resource.c and glv3_program.c.
- Compiler errors: missing init_program_data declaration in glv3_resource.c; incorrect GHFunc return type and integer-as-pointer user_data in the vao_point_data foreach callback; an unboxed GLuint hash lookup key; integer hash key/value arguments and pointer-to-integer lookup in program_is_external_map; and three assignments from GLchar * packed-data cursor to int *.
- Chunk 17 includes glv3_program.h where init_program_data is called; changes the foreach callback to the GLib GHFunc void signature; boxes/unboxes GLuint values with GUINT_TO_POINTER/GPOINTER_TO_UINT; boxes the external-program hash key and flag with GUINT_TO_POINTER/GINT_TO_POINTER; decodes the flag with GPOINTER_TO_INT; and explicitly casts the packed byte cursor to int * at integer fields.
- Host contract workflow [47104927239](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47104927239) passed. It is independent of the complete QEMU renderer build.
- **Validation pending:** fresh Windows UCRT64 compile/link and host-contract workflow for Chunk 17. No full QEMU build success is claimed.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---
## 0. Current checkpoint — Chunk 16 (2026-12-03)

- Previous confirmed main head: `2d9396c3b2ea6fdc867e44b3501715d30ceba701`.
- Windows QEMU build [47102344094](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47102344094) checked out Chunk 15 and passed submodule verification, UCRT64 dependency installation, compiler/pkg-config preflight, binutils aliases and QEMU configure (SDL/WHPX enabled), then failed compiling hw/express-gpu/glv3_vertex.c.
- The ten compile-stopping errors were pointer/integer mismatches in legacy OpenGL entry points. With an array or element buffer bound, these pointer-shaped OpenGL arguments encode byte offsets, not host-memory pointers. The failing calls passed GLint offsets directly to glVertexAttribPointer, glVertexAttribIPointer, glDrawElements, glDrawElementsInstanced and glDrawRangeElements.
- Chunk 16 adds gl_buffer_offset(GLintptr), converting through uintptr_t to const void *, and routes the affected legacy pointer-shaped offset calls through it. DSA entry points continue to receive GLintptr directly. Existing buffer-binding and offset calculations are preserved. The set_indices_data descriptor parameter is now const-qualified to match its read-only caller contract.
- Host contract workflow [47102344287](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47102344287) passed, but does not compile the complete QEMU renderer.
- Validation pending: fresh full Windows UCRT64 build and host-contract CI for Chunk 16. Do not mark the inherited QEMU build reproducible until the complete compile and link pass.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---
## 0. Current checkpoint — Chunk 15 (2026-12-03)

- Previous confirmed main head: `aba1cccf947f5a2fa3a16ec5df2686549fe7e075`.
- Chunk 14 build run [47100756677](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47100756677) completed with failure after the UCRT64 setup, compiler preflight, binutils aliases and QEMU configure all passed. The build failed compiling `hw/express-gpu/glv3_texture.c`.
- The blocking compiler error was `EXPRESS_GPU_BACKEND_SYNC_CONTEXT_MODE` undeclared at the backend `make_current` call in texture readback. The mode policy had been defined privately in `egl_sync.c` but was also referenced by `glv3_texture.c`.
- Chunk 15 moves the sync-context mode policy into the shared `express_gpu_backend.h` as `express_gpu_sync_context_mode()`; both EGL sync and texture readback use the same helper. The policy remains identical: hidden independent window with `USE_GLFW_AS_WGL`, shared pbuffer otherwise. The GL texture-binding query now uses `GLint`, the type required by `glGetIntegerv`, and casts at the GLuint comparison/bind boundary.
- Host Express protocol-contract workflow [47100756839](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47100756839) passed on the Chunk 14 commit. It does not compile the complete QEMU renderer.
- **Validation pending:** a fresh full Windows UCRT64 build and host-contract workflow will run for Chunk 15. Do not mark the inherited QEMU build reproducible until compile and link both pass.
- Remaining gates: guest-side Express ABI provenance, Android guest boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, runtime renderer integration, and target-application compatibility.

---

## 0. Current checkpoint — Chunk 14 (2026-12-03)

- Previous confirmed main head: `4a9b49dbc081ccac0f286b351c559b211e339f8c`.
- Chunk 13 Windows build run [47098603891](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603891) completed with failure. Checkout, pinned libslirp, MSYS2 UCRT64 dependencies, compiler/pkg-config preflight, binutils aliases and QEMU configure (SDL and WHPX enabled) all passed. Compilation advanced to `hw/express-gpu/glv3_trans.c` before failing.
- The actual compile log reported: incompatible string-array pointer types at `glTestString`, `glGetUniformIndices`, shader-source/program-creation and transform-feedback calls; direct assignment of `Guest_Mem *` to `GLint *` in the `glTestPointer3` test path; and undeclared `d_gl*program/shader helper` functions because `glv3_program.h` was not included.
- Chunk 14 changes: include the existing program helper declarations; use const-qualified GL string pointer arrays for read-only OpenGL string APIs; type the `glTestPointer3` transport arguments as `Guest_Mem *` from the call site through its helper declaration/definition; validate the requested transfer length, bound the diagnostic output, and release the temporary allocation.
- Host Express protocol-contract workflow [47098603965](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603965) passed. It is independent of the full QEMU compile and is not guest ABI evidence.
- **Validation pending:** the Chunk 14 source change needs a fresh full Windows UCRT64 build and compile/link result. Do not describe the inherited Windows QEMU build as reproducible until the complete job succeeds.
- Remaining gates: Android guest boot/ADB, guest-side Express ABI provenance, physical Intel/AMD/NVIDIA GPU and display-path testing, runtime renderer integration, and official target-application compatibility checks.

---

## 0. Current checkpoint — Chunk 13 (2026-12-03)

- Confirmed `main` head at checkpoint: `375e6867918120dc1716d99725a78c19bf63ae31`.
- Chunk 13 fixes the compiler errors proven by Windows build run [47097084861](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47097084861): the missing file-local helper prototype, four incorrect `glGetIntegerv` array arguments, and integer-valued `GHashTable` pointer conversions.
- Validation rerun: [Windows Trinity/QEMU build 47098603891](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603891) is **in progress**. At the latest check, checkout/submodule verification, MSYS2 UCRT64 dependency installation, compiler/pkg-config preflight, binutils aliases and QEMU configure (SDL and WHPX enabled) had passed. The `Build Trinity/QEMU` step had not completed. No complete compile/link result is available yet.
- Independent host protocol-contract workflow [47098603965](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603965) completed successfully. This is not evidence that the full QEMU renderer compiles or that the guest protocol ABI is compatible.
- **Immediate next action:** inspect the completed result and build log for run 47098603891. If it fails, fix only compiler/linker errors demonstrated by that log; if it passes, record the full build evidence and proceed to clean-clone/runtime boot and ADB validation. Do not label the Windows QEMU build reproducible until compile and link both succeed.
- Current blockers remain guest-side Express ABI provenance, Android boot/ADB, physical Intel/AMD/NVIDIA GPU and display-path validation, and application compatibility. No FF-GPU release binary or Free Fire MAX compatibility claim is validated.

---

**Last updated:** 2026-12-03  
**Repository:** https://github.com/armanpreet-singh/FF-GPU-runtime  
**Active branch:** `main`  
**Latest implementation commit before Chunk 16:** `2d9396c3b2ea6fdc867e44b3501715d30ceba701`  
**Project state:** active engineering prototype; no validated FF-GPU Runtime release binary.

This document is the durable continuation record for work on FF-GPU Runtime. Read it at the start of a new chat before proposing or implementing the next chunk. Also read [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md) and [PROTOCOL_CONTRACT.md](PROTOCOL_CONTRACT.md) before changing the inherited renderer or transport. Update the handoff whenever implementation state, commit SHA, CI evidence, blockers or roadmap priorities change.

## 1. Project objective and scope

Build an independent downstream Windows Android runtime based on the imported Trinity Emulator / QEMU source snapshot, with the longer-term target of running Android applications including Garena Free Fire MAX.

GPU support must be vendor-neutral for compatible laptop hardware: NVIDIA, AMD and Intel, including integrated, discrete, hybrid-switchable and (where Windows/driver support permits) external GPUs. An RTX 4050 is one possible test device, not the project boundary.

Long-term goals:

- Explicit and observable selection of the actual render GPU.
- Separate identification of render adapter and presentation/display adapter.
- A robust hybrid-graphics and external-monitor presentation path.
- Reproducible performance instrumentation: FPS, frame-time percentiles/1% lows, CPU/GPU activity, VRAM, temperature and power where available.
- Keyboard, mouse and supported controller input tooling, with a visual mapping editor and versioned JSON profiles, subject to application/publisher rules.
- A maintainable desktop control/editor application.
- Reproducible Windows builds, packaging, updates, rollback and a GPU/OS/driver/guest compatibility matrix.

**Non-goals:** modifying game APKs, bypassing anti-cheat/game-integrity controls, spoofing game signals, evading publisher restrictions, or promising that software can override a laptop's physical MUX, display wiring or firmware limitations.

## 2. Repository and development environment

- GitHub repository: [armanpreet-singh/FF-GPU-runtime](https://github.com/armanpreet-singh/FF-GPU-runtime)
- Main branch: `main`
- Last confirmed main commit before Chunk 16: `2d9396c3b2ea6fdc867e44b3501715d30ceba701`
- User's current Windows clone path: `C:\Users\ARMAN-DEV\Downloads\FF-GPU-runtime`
- Host target: Windows x64. The inherited Trinity build is being migrated to MSYS2 UCRT64 and WHPX; the independent GPU diagnostic probes use Visual Studio 2022/CMake/vcpkg.
- New FF-GPU-specific modules should generally use C++20; original imported Trinity/QEMU code remains in its upstream language/style. Python tools should prefer the standard library unless a dependency is justified.
- The project source is a Trinity Emulator/QEMU snapshot, not a clean-room implementation. Preserve upstream copyright headers, license files, submodule references and third-party notices.

**After any GitHub-side commit:** synchronize the user's local clone with:

```powershell
git pull origin main
```

Work has been committed directly to GitHub through the connected GitHub integration. Do not assume the user's local clone contains the latest remote commits until they pull.

## 3. Current technical baseline

### Upstream/runtime foundation

- Imported source: Trinity Emulator / QEMU.
- Root `VERSION` file: `5.0.50`.
- Relevant inherited source areas: `hw/direct-express` and `hw/express-gpu`.
- Inspected Windows renderer path uses GLFW/OpenGL and WGL-specific EGL support.
- Host-side guest/host graphics path is documented in [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md): custom `direct-express` VirtIO descriptor transport, packed function IDs, EGL/GL decoders, per-thread contexts, host graphic buffers/FBOs/GL sync and a separate GLFW/WGL composer/presenter.
- The imported tree contains the QEMU host-side transport/decoder, but not the matching guest-side Express producer/driver source. Guest ABI/version and matching structure/function-ID definitions must be located and pinned before protocol changes.
- Guest-visible GL vendor/renderer strings are synthesized (`ARM` / `Mali-G77`) and must not be used to identify the physical Windows render adapter.
- No verified general-purpose NVIDIA/AMD/Intel explicit adapter-selection service exists in the inherited QEMU renderer path.
- Windows acceleration target in the inherited build instructions: WHPX.
- Clean/reproducible QEMU build, guest boot and ADB are not yet verified. The Windows CI package manifest is being migrated to MSYS2 UCRT64 after the prior MINGW64 setup step rejected obsolete package IDs.

### Implemented FF-GPU tools

| Component | Implementation | Current proof / limitation |
| --- | --- | --- |
| DXGI adapter probe | `tools/ff-gpu/adapter-probe/` | Enumerates Windows adapters; reports IDs, LUID, memory and attached outputs. Windows CI build/JSON smoke test passed. Physical laptop tests pending. |
| Vulkan probe | `tools/ff-gpu/vulkan-probe/` | Enumerates Vulkan physical devices, capabilities, heaps, UUIDs and optional Windows LUID. Windows CI build/CLI checks passed. |
| DXGI/Vulkan matcher | `tools/ff-gpu/match-adapters/` | Python standard-library matcher; exact normalized LUID plus vendor/device ID consistency; nine synthetic unit tests passed. No name/index fallback. |
| Vulkan logical-device selection probe | `tools/ff-gpu/vulkan-probe/vulkan_probe.cpp` | `--select-luid HIGH:LOW` selects a unique physical device, creates a minimal `VkDevice`, obtains a graphics queue and destroys the device. Windows CI compilation and CLI/invalid-argument checks passed; physical GPU execution is pending. |
| Vulkan surface/presentation probe | `tools/ff-gpu/vulkan-probe/vulkan_present_probe.cpp` | Creates a Win32 surface/swapchain and submits/presents a one-frame clear. Chunk 6 adds capability-driven transfer-clear or color-attachment render-pass paths; Windows CI passed in run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356), while physical display validation is pending. |
| Express graphics protocol map | `docs/ff-gpu-runtime/GRAPHICS_PROTOCOL.md` | Documents the host-side VirtIO call envelope, EGL/GL decode, context/resource/sync lifecycle and GLFW/WGL presentation path. |
| Host Express protocol contract | `include/direct-express/direct_express_protocol.h`, `tools/ff-gpu/protocol-contract/` | Extracts host function-ID macros and Direct_Express_Flag_Buf; C++20 host-layout/bitfield tests added. The tests do not prove the unpublished guest ABI. |
| Renderer context-lifecycle and identity seam | `include/express-gpu/express_gpu_backend.h`, `hw/express-gpu/express_gpu_backend*.c` | Version-2 C99 vtable; logs bounded current-host GL vendor/renderer/version/GLSL strings; only legacy OpenGL/WGL provider is connected. Windows mock-backend tests passed (run 47092704524); no physical adapter selection or resource/surface/presentation abstraction. |

### Explicitly not implemented yet

- Matching guest-side Express producer/driver source and a verified guest transport ABI/version contract.
- A complete host renderer backend boundary for surfaces, GL resources, graphic-buffer sharing, synchronization, composition and presentation.
- A Vulkan/D3D renderer integrated into QEMU/Trinity; standalone Vulkan probes remain independent diagnostics.
- No runtime GPU preference UI or Auto/fallback policy.
- No demonstrated actual render-adapter or presentation-adapter telemetry.
- No multi-vendor physical test matrix.
- No validated Free Fire MAX boot/gameplay compatibility.
- No FF-GPU keymapping editor, profile engine, performance HUD or release package.

Do not describe the current code as a working GPU-accelerated Free Fire emulator. CI build/CLI success for the standalone Win32 presentation probe does not establish visual output or physical adapter/display routing. The protocol map is a host-source inspection, not proof of guest ABI compatibility or renderer integration. QEMU integration remains unimplemented.

## 4. Completed development chunks and evidence

### Repository foundation and project identity

- `deba20f` — imported source snapshot/orphan-branch baseline.
- `eb0a721` — restored original ignore rules.
- `cac74cf` — FF-GPU project identity, architecture/status/roadmap/build/upstream docs, contribution guidance and GitHub templates.
- `79cd1cd` — broadened GPU scope to compatible Intel, AMD and NVIDIA laptop GPUs; added backend design notes.

### GPU discovery, correlation and selection

1. **Chunk 1 — DXGI adapter inventory**
   - `b041097` — first DXGI adapter probe and Windows CI workflow.
   - `d0ea1bf` — portability/include and compile-definition cleanup.
   - `7f74a07` — corrected remaining RTX-only wording and made scope vendor-neutral.
   - `12dd7c8` — documented successful DXGI CI.
   - CI run: [47076341169](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47076341169).

2. **Chunk 2 — Vulkan physical-device inventory**
   - `c340a50` — Vulkan physical-device probe, CMake/vcpkg setup and Windows CI.
   - Reports device identity/properties, API/driver version, type, memory heaps, queues, UUIDs and optional Windows LUID.
   - CI run: [47077979459](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47077979459).

3. **Chunk 3 — DXGI/Vulkan LUID matcher**
   - `d913305` — Python standard-library matcher, nine unit tests and Windows CI.
   - `3fc1788` — documented successful matcher CI and updated status/roadmap/README.
   - CI run: [47078838344](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47078838344).
   - Matching policy: require a valid normalized 64-bit Windows LUID and agreeing vendor/device IDs. Missing/invalid LUIDs, duplicate identities and conflicts are reported. Never infer identity from names or list order.

4. **Chunk 4 — LUID-directed Vulkan logical-device creation**
   - `3fcbb7a` — added `--select-luid HIGH:LOW`, exact unique LUID selection, graphics queue family selection, minimal `vkCreateDevice`, `vkGetDeviceQueue` validation and JSON/text result reporting.
   - `367fe55` — updated project README, status, roadmap and backend notes.
   - `f9fdd8e` — fixed the Windows workflow smoke-test exit handling and guarded Windows macro definitions.
   - Successful CI run: [47080438909](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47080438909).
   - Build, `--help` and invalid-LUID syntax/exit-code smoke tests passed.
   - An earlier attempt failed in the PowerShell smoke-test wrapper after the C++ build succeeded; the wrapper was corrected and the later run passed.

5. **Chunk 5 — Win32 Vulkan surface/swapchain diagnostic present**
   - Added `tools/ff-gpu/vulkan-probe/vulkan_present_probe.cpp` and `ff-gpu-vulkan-present-probe.exe`.
   - `--luid HIGH:LOW` selects exactly one physical device with the requested valid Windows LUID.
   - Creates a Win32 window and `VK_KHR_win32_surface` surface; requires `VK_KHR_surface` and `VK_KHR_swapchain`.
   - Queries graphics and surface-present support independently, prefers one queue family supporting both, and requests two queue families with concurrent swapchain sharing if needed.
   - Creates a FIFO swapchain and acquires one image. Chunk 6 makes the clear path capability-driven: transfer destination is preferred, while a color-attachment render-pass clear is used when the surface and selected format support it.
   - Reports surface/swapchain/submit/present stages, queue-family indices, image count and extent.
   - JSON reports `clear_method` as `transfer_clear` or `color_attachment_render_pass`; neither path has been physically tested here.
   - Initial CI run [47082939737](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47082939737) built both executables and passed CLI help/invalid-LUID checks. The capability-fallback update passed Windows CI run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356), including CMake configure, both executable builds and CLI smoke tests.
   - Physical display and visual confirmation remain pending.

6. **Chunk 6 — Vulkan swapchain usage fallback**
   - `3c7c3c1` — added capability-driven swapchain clear selection to `vulkan_present_probe.cpp`.
   - Prefer `VK_IMAGE_USAGE_TRANSFER_DST_BIT` and the existing transfer clear.
   - If transfer destination is unavailable, require `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` on the surface and `VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT` for the selected format's optimal tiling, then create a render pass, image view and framebuffer and clear through the render-pass load operation.
   - JSON reports `clear_method`: `transfer_clear` or `color_attachment_render_pass`.
   - Cleanup destroys framebuffer, image view and render pass before swapchain/device destruction.
   - Windows CI passed in run [47084440356](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47084440356), including CMake configure, both executable builds and CLI smoke tests. This is build/CLI coverage only, not physical GPU validation.
   - Physical testing must verify the selected clear method and visible output on available hardware.

7. **Chunk 7 — Inspect and map the inherited Express guest/host graphics path**
   - `970a44f` — added [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md) and updated README, architecture, status, roadmap and backend design.
   - Confirmed host flow: `direct-express` VirtIO PCI device with one 1024-entry queue; packed function IDs and scatter/gather parameter elements; distribution/recycle worker; per-`unique_id` graphics workers and process-level resource maps.
   - Confirmed `express-gpu` routes function IDs to GL v3/GL v1, EGL, cluster/batched and test decoders. The EGL/GL decoders issue actual host OpenGL calls.
   - Confirmed host resource/presentation path: guest EGL handles map to host contexts/surfaces; `Graphic_Buffer` textures are attached to FBOs; GL sync objects coordinate producer/composer; a separate GLFW/WGL thread composites the selected buffer and swaps the visible window.
   - Confirmed guest-visible `ARM` / `Mali-G77` GL vendor/renderer strings are synthesized constants, not physical adapter telemetry.
   - Confirmed the imported repository contains host QEMU transport/decoder source but no matching Express guest-side producer/driver source. Guest ABI/version remains unknown and must be located/pinned before transport changes.
   - No renderer implementation changed in this chunk. This was source inspection and architecture documentation; no compile/test run was required for docs-only changes.

### Known inherited CI failure

The separate inherited Trinity/QEMU CI job has failed during MSYS2 environment setup, before QEMU compilation. Previous logs identified legacy package names unavailable in the current MSYS2 repositories (including `mingw-w64-x86_64-tools-git`, `mingw-w64-x86_64-winstorecompat-git`, `mingw-w64-x86_64-libmangle-git` and `mingw-w64-x86_64-glfw`). Do not confuse this old upstream build-system/environment failure with the passing FF-GPU diagnostic tool workflows. The QEMU build must be repaired or migrated as a separate engineering task.

## 5. Current local validation procedure

After syncing `main`, from PowerShell at the repository root:

### Build the DXGI probe

```powershell
cmake -S tools/ff-gpu/adapter-probe -B build/ff-gpu-adapter-probe -A x64
cmake --build build/ff-gpu-adapter-probe --config Release
```

### Build the Vulkan probe

Set `VCPKG_ROOT` to your vcpkg installation if not already set:

```powershell
cmake -S tools/ff-gpu/vulkan-probe -B build/ff-gpu-vulkan-probe -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/ff-gpu-vulkan-probe --config Release
```

### Run the Win32 Vulkan presentation probe

Use the exact LUID from the matched report:

```powershell
.\\build\\ff-gpu-vulkan-probe\\Release\\ff-gpu-vulkan-present-probe.exe --luid 0x12345678:0x9ABCDEF0 --json
```

The command opens a temporary Win32 window and attempts one clear-and-present frame. A zero exit code means Vulkan accepted the submit/present operations; visually confirm the clear frame appeared on the intended screen. Repeat with internal and external displays separately.

### Capture same-session inventories and match adapters

```powershell
.\build\ff-gpu-adapter-probe\Release\ff-gpu-adapter-probe.exe --json > dxgi-report.json
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --json > vulkan-report.json
python tools/ff-gpu/match-adapters/match_adapters.py --dxgi dxgi-report.json --vulkan vulkan-report.json --output gpu-match-report.json
```

Add `--strict` to the matcher to return non-zero if any record is unmatched, ambiguous or identity-conflicting.

### Test logical-device creation on a matched adapter

Copy the exact LUID from a unique matched record in the two JSON reports:

```powershell
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --select-luid 0x12345678:0x9ABCDEF0 --json
```

Replace the sample LUID. A successful output means the selected Vulkan physical device created a minimal logical device and returned a non-null graphics queue; it still does not prove surface/swapchain support or rendering.

### Run matcher unit tests

```powershell
python -m unittest discover -s tools/ff-gpu/match-adapters/tests -v
```

### Physical test data to record

Capture and retain (remove personal paths/account details before sharing):

- DXGI JSON report, Vulkan JSON report and matcher JSON output.
- The result of `--select-luid` for each uniquely matched hardware adapter.
- GPU model/vendor/device IDs, driver version, Windows build and laptop power mode.
- Whether each display is internal or external, which port is used, and whether the observed render/presentation path changes.
- Any Vulkan error/result and the full relevant console output.

Run on available Intel, AMD and NVIDIA hardware before making a multi-vendor support claim. If only one machine is available, record that honestly and do not extrapolate.

## 6. Full project roadmap

The roadmap is split into engineering phases. Completion must be evidence-based; a CI build is not equivalent to physical hardware validation.

### Phase 0 — Establish the inherited baseline

- [x] Import the Trinity/QEMU source snapshot into the FF-GPU Runtime repository.
- [x] Preserve upstream license and source files in the imported tree.
- [ ] Verify submodule checkout from a clean clone.
- [ ] Reproduce the Windows MSYS2 MinGW x64 build.
- [ ] Boot the Android guest and establish ADB access.
- [ ] Record the exact guest image, API level, ABI list and fingerprint.

**Exit criteria:** reproducible Windows build and stable guest boot, with setup steps/logs recorded.

### Phase 1 — Multi-vendor GPU discovery and backend decision

- [x] Add standalone DXGI adapter inventory with text and JSON output.
- [x] Pass Windows DXGI utility build/JSON smoke-test workflow.
- [x] Add standalone Vulkan physical-device inventory with text and JSON output.
- [x] Pass Windows Vulkan configure/build/CLI smoke-test workflow.
- [x] Add LUID-directed Vulkan logical-device creation and graphics-queue retrieval to the diagnostic probe; Windows CI build/CLI checks passed, physical GPU test pending.
- [x] Implement DXGI/Vulkan LUID matcher with nine synthetic tests; Windows CI passed.
- [x] Inspect and document the host-side Express graphics protocol ([GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md)); guest-side producer/driver ABI remains to be located.
- [ ] Locate/pin the matching guest-side Express producer/driver and verify host/guest structure and function-ID compatibility.
- [ ] Define a C-compatible host renderer interface that preserves the current guest protocol.
- [ ] Validate matcher against physical NVIDIA, AMD and Intel laptop reports.
- [ ] Record device IDs, stable LUID/UUID values, drivers, memory and supported features.
- [ ] Validate logical-device creation on physical Intel, AMD and NVIDIA GPUs.
- [x] Add a standalone Win32 Vulkan surface/swapchain clear-and-present diagnostic to the probe project (CI build/CLI validation pending; physical display test pending).
- [ ] Evaluate full rendering-device integration with Vulkan and/or Direct3D.
- [ ] Document inherited OpenGL/WGL constraints and determine fallback support.
- [ ] Define Auto and user-preferred adapter policies with clear fallback/error reporting.
- [ ] Separate render-device identity from presentation/display-device identity.

**Exit criteria:** enumerate adapters, correlate DXGI/Vulkan records where valid, create a renderer on a selected supported device, and log proof of the actual device. Do not claim broad vendor support until Intel, AMD and NVIDIA validation is complete.

### Phase 2 — Hybrid-graphics and display-path diagnosis

- [ ] Identify internal-panel and external-display routing on each test laptop.
- [ ] Measure render adapter versus presentation adapter.
- [ ] Test cross-adapter copy/presentation behaviour.
- [ ] Compare internal-panel and external-monitor runs under controlled conditions.
- [ ] Document physical MUX limitations and OS/vendor-driver dependencies.

**Exit criteria:** repeatable report showing which adapter renders, which adapter presents and how the display path affects performance.

### Phase 3 — Performance instrumentation

- [ ] Define timestamp and frame-sampling strategy.
- [ ] Report average FPS and frame-time percentiles, including 1% low methodology.
- [ ] Capture CPU per-core load, GPU engine activity and VRAM.
- [ ] Capture temperature and power where supported by hardware/driver.
- [ ] Export machine-readable benchmark results with environment metadata.

**Exit criteria:** comparable benchmark runs with documented settings; do not infer health/performance from one utilization number.

### Phase 4 — Android and target-application compatibility

- [ ] Pin a supported guest image and its version/API/ABI.
- [ ] Validate guest boot, graphics, networking and ADB.
- [ ] Test official application installation, launch, login and gameplay as separate checks.
- [ ] Record failures and compatibility limits without modifying application packages or game-integrity mechanisms.

**Exit criteria:** documented compatibility matrix. Android boot alone does not prove target application compatibility.

### Phase 5 — Input engine and mapping profiles

- [ ] Define host-to-guest input event contract.
- [ ] Implement keyboard, mouse and supported controller bindings.
- [ ] Define normalized coordinate and window-scaling behaviour.
- [ ] Specify versioned JSON profile schema and validation.
- [ ] Add profile backup, import/export and schema migration tests.

**Exit criteria:** repeatable input across supported window sizes and profiles, subject to applicable game rules.

### Phase 6 — Editor and runtime controls

- [ ] Choose desktop UI technology after input/configuration interfaces stabilise.
- [ ] Add visual mapping editor with drag/drop placement.
- [ ] Add rebind, tap/hold, sensitivity and profile controls.
- [ ] Display runtime and performance diagnostics.
- [ ] Test persistence and recovery from invalid profile files.

**Exit criteria:** users can edit, validate, save and restore profiles without manually editing JSON.

### Phase 7 — Packaging and maintenance

- [ ] Complete file-level and submodule license inventory.
- [ ] Define independent runtime and guest-application update policies.
- [ ] Add reproducible packaging and release checks.
- [ ] Establish compatibility matrix across GPU vendors, host OS, drivers and guest images.
- [ ] Evaluate newer QEMU base in a separate branch after inherited baseline is reproducible.

**Exit criteria:** documented installation, update, rollback and support procedures.

## 7. Immediate priorities and recommended next chunk

Keep these two tracks distinct:

**First: hardware evidence.** Run the DXGI and Vulkan inventories on the user's laptop, match them by LUID, and test `--select-luid` on each compatible adapter. This is the next highest-value validation because GitHub-hosted CI cannot prove the local GPU driver will create a device. Test on more than one vendor when hardware is available.

**Parallel validation track: physical GPU/display evidence.** Generate DXGI/Vulkan inventories and a LUID match report, then run logical-device selection and the presentation probe with each unique LUID on the user's Windows laptop. Record JSON output including `clear_method`, visual confirmation, display connection, driver and Windows build. GitHub CI is not physical Vulkan WSI evidence. Where hardware exposes both clear paths, test both; otherwise record the capabilities returned by the driver.

**Next coding chunk: locate and pin the guest-side Express producer/driver ABI.** The current repository contains the host-side decoder only. Find the matching guest-side source/release/commit, compare function IDs, structure layouts, descriptor direction and synchronization expectations, and record the exact compatible revisions. Do not edit the transport or guest function IDs before that comparison.

Once the ABI is pinned, add protocol fixtures/unit tests for the packed call header, function-ID extraction, descriptor direction and scatter/gather parameter assembly. Then define a C-compatible host renderer interface that can coexist with the legacy OpenGL/WGL backend. Evaluate translation-layer versus native Vulkan/D3D implementation only against the required EGL/GLES operations, graphic-buffer sharing, readback and sync semantics. Keep render-adapter identity separate from display/presentation routing.

## 8. Design constraints and implementation guardrails

- Match Windows adapters to Vulkan devices by exact valid LUID. Verify vendor/device IDs as an additional consistency check.
- No fallback to names or enumeration indices for cross-API identity.
- Treat absent/invalid LUID, duplicate identity or ID disagreement as an explicit diagnostic, not a guessed match.
- Keep render adapter and presentation adapter as separate identities.
- Device creation is not the same as surface/swapchain creation, rendering, presentation or QEMU integration; state exactly which gate has passed.
- Do not claim Intel/AMD/NVIDIA compatibility without tests on those devices.
- Keep the project vendor-neutral; avoid RTX 4050-only code paths or assumptions.
- Respect physical MUX/display routing and driver limitations; no software promise can rewire laptop display outputs.
- Keep official app distribution and game integrity intact. Input tools must be reviewed against publisher policy.
- Preserve Trinity/QEMU and third-party licensing notices.

## 9. Chat continuation instructions

When continuing this project in a new chat:

1. Open this handoff file first: [DEVELOPMENT_HANDOFF.md](DEVELOPMENT_HANDOFF.md).
2. Check the current GitHub `main` branch head; do not assume the SHA in this document is still the latest after future work.
3. Read the current README, STATUS, ROADMAP, GPU_BACKENDS, [GRAPHICS_PROTOCOL.md](GRAPHICS_PROTOCOL.md) and [PROTOCOL_CONTRACT.md](PROTOCOL_CONTRACT.md) docs, plus the README for the component being modified.
4. Inspect existing code before editing. Preserve upstream changes and avoid rewriting files wholesale without need.
5. Continue chunk by chunk. Make real repository commits and update CI/docs/handoff together. Do not merely provide hypothetical code when direct repository tools are available.
6. After each commit, report the commit SHA, files changed, test outcome, CI run and any unverified hardware behaviour.
7. Ask the user to run `git pull origin main` after remote commits.
8. Never say local hardware tests passed unless the user has supplied evidence. Keep incomplete work clearly marked.
9. Update this handoff after every meaningful milestone, including the new main SHA, commit history, CI results, completed checklist items, blockers and next step.

### Chunk 5 follow-up and acceptance

- [x] Confirm the Windows CI build and CLI smoke tests for the presentation executable pass (run 47082939737).
- [ ] Run the presentation probe with a matched LUID on a physical Windows laptop.
- [ ] Visually verify that the diagnostic clear frame is displayed.
- [ ] Repeat on internal and external displays and record routing differences.
- [x] Implement capability-driven color-attachment render-pass fallback (Windows CI passed in run 47084440356).
- [ ] Exercise transfer-clear and color-attachment paths on physical hardware where each is supported.
- [ ] Validate at least one Intel, one AMD and one NVIDIA system before making a vendor-neutral support claim.

### Chunk 6 follow-up and acceptance

- [x] Select transfer clear when surface advertises `VK_IMAGE_USAGE_TRANSFER_DST_BIT`.
- [x] Fall back to a render-pass clear only when surface advertises `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT` and the format supports optimal-tiling color attachment.
- [x] Report the selected `clear_method` in JSON.
- [x] Add destruction of render-pass fallback objects in dependency-safe order.
- [x] Pass updated Windows CI build/CLI workflow (run 47084440356).
- [ ] Physically validate swapchain creation, clear submission, presentation and visible output.
- [ ] Confirm no Vulkan validation-layer errors for both clear paths on representative GPUs.

### Chunk 7 follow-up and acceptance

- [x] Map the host-side direct-express VirtIO queue, packed call metadata, scatter/gather parameter path and descriptor recycling.
- [x] Map express-gpu function-ID dispatch, EGL/GL command decoders and per-thread/process context model.
- [x] Map host GL context/surface, Graphic_Buffer/FBO, sync and GLFW/WGL composer/presenter lifecycle.
- [x] Record that guest-visible ARM/Mali strings are synthesized and not physical GPU identity.
- [x] Record that guest-side Express producer/driver source is not present in this repository tree.
- [ ] Locate and pin the matching guest-side producer/driver source and ABI version.
- [ ] Add protocol fixture/unit tests for packed headers, IDs, descriptor direction and scatter/gather payloads.
- [ ] Define a C-compatible host renderer backend boundary before implementing Vulkan/D3D translation.

### Chunk 8 — Guest-source availability and host-side contract tests

- Official Trinity documentation identifies the guest-side implementation as proprietary and not included in the public host source release. The project Codebase page is the source for this limitation: https://github.com/TrinityEmulator/TrinityEmulator.github.io/blob/main/index.md. No public guest-side producer/driver revision or versioned ABI could be pinned.
- Checked the current public upstream host branch at commit a570269885e296d22e58b14a4a8b100775679b9b (GitHub commit date 2025-03-02). The imported direct_express_distribute.h and direct_express_distribute.c are exact blob matches. express_device_common.h, egl_trans.h and glv3_trans.h are text-identical after normalizing CRLF/LF.
- Added include/direct-express/direct_express_protocol.h to isolate the existing host ID macros and Direct_Express_Flag_Buf declaration without intentional semantic changes. The existing include files now import this QEMU-independent definition.
- Added tools/ff-gpu/protocol-contract with CMake/C++20 tests asserting the host header layout (56 bytes, 8-byte alignment, offsets 0/8/16/24/32/40/48) and function-ID decoding (high 32-bit device, low 24-bit operation, bit 24 sync flag and bit 25 host-sync flag).
- A local GCC C++20 compile/run of equivalent header/layout/bitfield checks passed. The Windows workflow configured, built and ran CTest successfully in [run 47087563234](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47087563234).
- Added PROTOCOL_CONTRACT.md to document the provenance comparison and the strict host-only scope of these tests.
- No guest protocol, descriptor convention, function ID or renderer implementation was changed. No guest ABI compatibility, QEMU build, Android boot, physical GPU, or end-to-end graphics test is claimed.

### Chunk 8 follow-up and acceptance

- [x] Confirm official public-source limitation: guest implementation is proprietary/unpublished.
- [x] Pin the current public host reference commit and compare key transport/function-ID files with the imported source.
- [x] Extract and test the host call-ID macros and host-declared metadata layout in a QEMU-independent C++20 target; Windows CMake/build/CTest passed (run 47087563234).
- [ ] Obtain an author-provided guest source revision or versioned protocol specification.
- [ ] Verify guest structure layout, descriptor direction, function IDs, parameter representation and synchronization semantics against the host.
- [ ] Add an end-to-end guest/host protocol fixture only after a trusted guest ABI source/specification is available.


### Chunk 9 — Initial versioned host renderer context-lifecycle boundary

- Added the C99-compatible vtable in `include/express-gpu/express_gpu_backend.h`, with opaque handles, ABI version/size, explicit shared-pbuffer and independent-window context modes, initialization, make-current/unbind and destruction.
- Added the QEMU-independent dispatcher in `hw/express-gpu/express_gpu_backend.c` and the only connected implementation in `hw/express-gpu/express_gpu_backend_gl.c`.
- Routed the Express renderer's native context creation, context switching/unbind and destruction call sites through this interface. The main window event loop, independent-window visibility/resize, GL resources, FBO/Graphic_Buffer management, GL synchronization, composition and final presentation remain legacy code.
- No direct-express VirtIO transport, guest function IDs, guest ABI assumptions or guest driver code were changed.
- The expanded Windows Actions workflow passed in [run 47091289912](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47091289912): both the existing C++20 protocol contract and new C99 renderer backend contract built, and CTest reported 2/2 tests passed. This validates the standalone contracts only.
- The separate Trinity workflow failed in MSYS2 setup run [47091289917](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47091289917), before QEMU compilation: package targets `mingw-w64-x86_64-tools-git`, `mingw-w64-x86_64-winstorecompat-git`, `mingw-w64-x86_64-libmangle-git` and `mingw-w64-x86_64-glfw` were not found.
- No full QEMU renderer build, WGL hardware test, physical GPU/display test, Android boot or Free Fire MAX compatibility is claimed.

**Remaining work:** this is only a context-lifecycle seam. Surfaces/configs, GL resources, guest/host resource-ID mapping, graphic-buffer import/export, FBO ownership, readback, fence/wait, cross-thread sharing, composition and presentation are not abstracted. Only the OpenGL/WGL provider is connected; DXGI LUID selection and standalone Vulkan probes remain disconnected.

### Chunk 10 — Host GL context identity diagnostic

- Bumped the backend interface ABI to version 2 and added a bounded
  `Express_GPU_Renderer_Identity` record for host GL vendor, renderer, GL
  version and GLSL version.
- Added `query_identity` to the generic backend vtable and dispatcher. The
  OpenGL/WGL provider fills the fields from `glGetString` only while a real
  host context is current; null strings return an explicit identity error.
- The main renderer thread emits a labelled
  `[FF-GPU] host GL context identity` log immediately after backend
  initialization. This is distinct from the inherited synthesized guest
  `ARM` / `Mali-G77` strings.
- Extended the C99 mock-backend test for identity dispatch, result fields,
  cleared output on failure, NULL argument rejection and error propagation.
- Windows host-contract workflow passed in
  [run 47092704524](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092704524):
  CMake configure, both target builds and both CTest tests passed.
- The separate full Trinity build failed during legacy MSYS2 setup in
  [run 47092705144](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092705144),
  before QEMU compilation. No full renderer build is claimed.
- Host GL strings are diagnostic labels only: they do not provide a DXGI LUID,
  select a physical adapter or identify the presentation GPU. No physical
  laptop, display-routing, WGL runtime, Android boot or Free Fire MAX test is
  claimed.

**Next engineering work:** repair the MSYS2 dependency setup and reproduce the
full Windows baseline. In parallel, inspect and document surface/config,
Graphic_Buffer/FBO ownership, readback and GL-sync lifecycle at source level.
Correlate host GL strings with DXGI inventories and Windows GPU-engine reports
on physical systems, keeping render and presentation adapter identity
separate. Do not expand the backend vtable until a concrete lifecycle
consumer and tests justify each new operation.

### Chunk 11 — Repair inherited Windows/MSYS2 dependency setup

- Inspected the complete failed CI job log for run
  [47092705144](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47092705144).
  The failure was in `msys2/setup-msys2@v2` package installation, before
  configure or compilation. Pacman rejected:
  `mingw-w64-x86_64-tools-git`,
  `mingw-w64-x86_64-winstorecompat-git`,
  `mingw-w64-x86_64-libmangle-git` and
  `mingw-w64-x86_64-glfw`.
- Migrated `.github/workflows/main.yml` from deprecated MINGW64
  to UCRT64. The package manifest now uses the UCRT64 toolchain,
  current `tools`, `winstorecompat`, `libmangle`, SDL2/GLib/Pixman/Capstone
  and GLFW package IDs.
- Added preflight checks for the UCRT64 system, concrete installed GCC/binutils/runtime packages (rather than querying the pacman toolchain group as if it were a package), compiler target, package names and pkg-config modules before configure.
- Aligned the workflow configure command with the documented Windows target:
  SDL enabled, WHPX enabled and `x86_64-softmmu`. Build parallelism is capped
  at two jobs on the hosted Windows runner.
- Updated `BUILDING_WINDOWS.md`, README, STATUS, ROADMAP and this handoff to
  use UCRT64 and explain the package-name change.
- **Validation pending:** the replacement workflow must demonstrate package
  installation, compiler preflight, configure, and full make. No build success
  is claimed until the CI run completes.

### Chunk 11 follow-up — Restore pinned libslirp submodule

- The corrected UCRT64 run [47094329255](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47094329255) passed checkout, package installation, compiler/pkg-config preflight, binutils aliases and configure. Configure reported `SDL support yes` and `WHPX support yes`.
- The build then failed at `make -C slirp`: `slirp/` had no Makefile. Inspection found that downstream `.gitmodules` declared the `slirp` submodule, but the root Git tree contained no `slirp` gitlink, so checkout did not materialize the dependency.
- The official Trinity upstream tree at commit `a570269885e296d22e58b14a4a8b100775679b9b` pins `slirp` to `2faae0f778f818fadc873308f983289df697eb93`. That exact SHA is present in the QEMU-maintained GitHub mirror `qemu/libslirp`.
- Restored the missing mode-160000 gitlink at the original upstream SHA, changed only the submodule URL to `https://github.com/qemu/libslirp.git`, and added a CI step verifying both `slirp/Makefile` and the exact checked-out SHA.
- The configure log also shows a non-fatal legacy helper diagnostic: `tests/docker/docker.py` imports Python's `pwd` module, which is unavailable in the Windows MSYS2 Python runtime. Configure nevertheless exited successfully. Keep this separate from the fatal missing-slirp Makefile failure; determine whether any later build step relies on the Docker helper before changing upstream Python code.
- The next run [47095099205](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47095099205) confirmed that checkout fetched the libslirp submodule from the GitHub mirror at the exact pinned SHA and that `slirp/Makefile` exists. Its verification step then failed because the job-wide `msys2 {0}` shell was applied before the MSYS2 setup action had run (`msys2: command not found`). The check is now explicitly assigned the runner's PowerShell shell so it can safely run immediately after checkout and before MSYS2 setup.
- **Validation still pending:** the restored submodule must pass the explicit preflight, then the next build must advance past `slirp/all`; this is not yet a successful QEMU build.

### Ready-to-paste prompt for a new chat

```text
Continue my FF-GPU Runtime project from the GitHub repository
armanpreet-singh/FF-GPU-runtime.

First read docs/ff-gpu-runtime/DEVELOPMENT_HANDOFF.md and
GRAPHICS_PROTOCOL.md, then inspect the current main branch head and the
linked README, STATUS, ROADMAP and GPU_BACKENDS documents. Treat the handoff as the continuity record, but
verify current repository state before making changes.

Continue chunk by chunk and commit implementation directly to my connected
GitHub repository. Keep support vendor-neutral for compatible NVIDIA, AMD
and Intel laptop GPUs (integrated/discrete/hybrid), do not assume RTX 4050
only. Preserve Trinity/QEMU attribution/licensing. Do not claim features or
hardware tests that are not proven.

Current finding: official Trinity project docs say the guest-side implementation is proprietary and is not published in the host source repository. The host-side protocol expectations are extracted into include/direct-express/direct_express_protocol.h and tested in tools/ff-gpu/protocol-contract. These C++20 tests cover host layout and ID bits only; they are not guest compatibility evidence. Do not change transport structures or claim guest ABI compatibility without author-provided guest source, a versioned specification or controlled end-to-end evidence.

Current recorded state: DXGI inventory, Vulkan inventory, LUID matcher
(9 passing tests), LUID-directed Vulkan logical-device/graphics-queue probe,
and standalone Win32 Vulkan presentation probe are implemented in source.
The presentation probe supports a transfer-destination clear and a guarded
color-attachment render-pass fallback, with `clear_method` in JSON. Device-
selection CI passed in run 47080438909 and the initial presentation-probe CI
passed in run 47082939737. The fallback update passed Windows CI run 47084440356.
No physical GPU/display test, QEMU renderer integration, Android guest boot or
Free Fire MAX compatibility has been proven.

The host-side Express graphics protocol is documented in
`docs/ff-gpu-runtime/GRAPHICS_PROTOCOL.md`. The current repository contains
host VirtIO/decoder sources but no matching guest-side Express producer/driver
source, so its ABI/version remains to be located and pinned. The protocol map
shows that the inherited renderer is a guest EGL/GL command translation path
to host OpenGL/WGL with a separate Graphic_Buffer/FBO/sync and GLFW/WGL
composer; standalone Vulkan probes are not wired into it.

Recommended next work: inspect the fresh Windows UCRT64 run triggered by Chunk 18. Build run [47106788635](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47106788635) advanced beyond resource/program files and failed in egl_trans.c on EGLAttrib width/signatures, the queue-buffer ID type, and Guest_Mem timing-output descriptors. Chunk 18 corrects those interfaces and parses EGLAttrib lists safely at pointer width. Fix only errors shown by the next log; do not claim a full Windows QEMU build until compile and link both pass.
```


## Windows renderer compile unblock (Chunk 12)

The corrected Windows workflow in run [47095298731](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47095298731) passed checkout, the pinned libslirp submodule assertion, MSYS2 UCRT64 dependency installation, package/compiler/pkg-config preflight, binutils aliases and configure. Configure reported SDL support and WHPX support enabled. The build reached compilation and then failed in `hw/express-gpu/express_gpu_backend_gl.c` because the translation unit includes `GLFW/glfw3native.h` without defining the API exposure macros for the native calls it uses:

- `glfwGetWin32Window` was undeclared.
- `glfwGetWGLContext` was undeclared.
- The resulting implicit-int conversions also caused errors when passing the HWND to `GetDC` and assigning the WGL context handle.

The GLFW native header intentionally gates these declarations on `GLFW_EXPOSE_NATIVE_WIN32` and `GLFW_EXPOSE_NATIVE_WGL`; see the [GLFW native access documentation](https://www.glfw.org/docs/latest/group__native.html). The source now defines both macros (guarded by `#ifndef`) before including `glfw3native.h`. This exposes the existing Win32/WGL declarations; it does not change context selection, renderer behaviour, guest transport, or guest-visible identity.

The configure log also emitted `ModuleNotFoundError: No module named 'pwd'` from the legacy `tests/docker/docker.py` helper. Configure continued successfully, so this is recorded as a non-fatal Windows helper diagnostic, separate from the compile-stopping GLFW declarations.

**Validation still pending:** the source fix must pass a fresh Windows CI compile/link run. The project does not yet have a verified complete Windows QEMU build, Android guest boot, ADB session, physical GPU validation or Free Fire MAX compatibility evidence.


## Express renderer compile fixes (Chunk 13)

Windows build run [47097084861](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47097084861) passed checkout, the exact libslirp pin check, UCRT64 dependency installation/preflight, binutils aliases, configure (SDL and WHPX enabled), and compiled past the Chunk 12 GLFW native-header errors. It failed later in `hw/express-gpu/express_gpu_render.c` with the following compiler errors:

1. `remove_gbuffer_from_global_map` was called before any declaration. Its only call and definition are in this translation unit, so Chunk 13 adds a static forward declaration and makes the definition static rather than exporting an unnecessary symbol.
2. Four `glGetIntegerv` calls passed the address of an array object (pointer-to-array) where GLAD expects `GLint *`: `compressed_texture_formats`, `program_binary_formats`, `shader_binary_formats` and `max_viewport_dims`. The calls now pass the array expressions, which decay to pointers to their first `GLint` elements and preserve the intended multi-value query buffers.
3. The global graphic-buffer type table converted a `GHashTable` lookup pointer directly to `int`, and inserted the integer using an object-pointer cast. It now uses GLib's `GPOINTER_TO_INT` and `GINT_TO_POINTER` pair for this integer-valued map.

The same failed run emitted other legacy warnings (including redefinitions in the imported EGL headers, a packed-structure warning and format/prototype warnings), but these were not the reported compile-stopping errors. They are not bundled into this change without evidence that they prevent the build.

The run also logged the previously noted non-fatal `ModuleNotFoundError: No module named 'pwd'` in the configure-time Docker helper. Configure completed successfully.

**Validation pending:** Chunk 13's fixes require a fresh Windows UCRT64 compile/link run. The host Express protocol-contract workflow passed in [run 47097084881](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47097084881), but that independent host-only test does not compile the full QEMU renderer. The project still has no verified full Windows QEMU build, Android boot/ADB evidence, physical GPU/display validation or Free Fire MAX compatibility evidence.


## Express translator compile fixes (Chunk 14)

The build for Chunk 13, run [47098603891](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603891), advanced past the previous `express_gpu_render.c` blockers and failed in `hw/express-gpu/glv3_trans.c`. The compiler reported incorrect pointer qualification for string arrays passed to `glTestString`, `glGetUniformIndices`, `d_glCreateShaderProgramv_special`, `d_glShaderSource_special` and `glTransformFeedbackVaryings`; a `Guest_Mem *` assigned to a `GLint *` local in the diagnostic `glTestPointer3` bridge; and implicit declarations for program/shader helpers declared in `glv3_program.h`.

Chunk 14 includes `glv3_program.h`, changes the string pointer arrays to const-qualified element pointers compatible with the existing read-only APIs, and changes the diagnostic bridge contract to accept `Guest_Mem *` descriptors explicitly. The bridge checks positive element count and descriptor lengths, copies through `guest_write` / `guest_read`, bounds its diagnostic output and frees its temporary buffer. No guest transport structures, function IDs or wire format were changed.

**Validation pending:** fresh Windows UCRT64 compile/link CI after Chunk 14. The previous host-only contract workflow passed in [47098603965](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47098603965); it does not compile the entire inherited renderer. Android boot/ADB, physical GPU validation and guest ABI compatibility remain unverified.


## Shared sync-context policy and texture-query type fix (Chunk 15)

The Chunk 14 Windows build [47100756677](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47100756677) passed setup and QEMU configure, then failed during compilation in `hw/express-gpu/glv3_texture.c`. The missing symbol was `EXPRESS_GPU_BACKEND_SYNC_CONTEXT_MODE`: it was defined locally in `egl_sync.c` but used from a second translation unit.

Chunk 15 moves this compile-time policy into the shared host backend header as `express_gpu_sync_context_mode()`. Both `egl_sync.c` and `glv3_texture.c` now call the helper. It preserves the existing policy: `USE_GLFW_AS_WGL` selects the independent-window context; otherwise the shared-pbuffer context is selected. The texture-binding query in `glv3_texture.c` now supplies a `GLint *` to `glGetIntegerv`, and explicitly converts the retrieved name at the GLuint compare/bind sites.

**Validation pending:** fresh full Windows UCRT64 build and host-contract CI for Chunk 15. Warnings in the previous log were not treated as build-stopping errors; only the undeclared mode macro was fatal. No full-build success is claimed.


## Bounded GL uniform-query payloads (Chunk 57)

- [x] Validate glGetUniformIndices uniformCount before calculating per-call descriptor indices or allocating host arrays.
- [x] Require the complete set of name descriptors plus the output descriptor; bound each uniform name to its own descriptor terminator.
- [x] Validate the output index array capacity before calling glGetUniformIndices.
- [x] Validate glGetActiveUniformsiv input index and output parameter arrays against overflow-safe count-derived byte requirements.
- [x] Gather multi-segment guest input with the checked Direct Express scatter helper and align GLuint indices in host storage before dispatch.
- [x] Add a portable C99 counted-array byte-size helper and a tenth host-contract executable.
- [ ] Pass the ten-target host-contract workflow and full Windows Trinity/QEMU build after Chunk 57.
- [ ] Validate malformed uniform-query requests with a real Android guest; no guest-side producer ABI is available.

This is host-side descriptor and buffer-boundary hardening only. It does
not alter function IDs, parameter order, transport layout or guest ABI.


## Bounded GL query result buffers (Chunk 58)

- [x] Add a QEMU-independent C99 helper for fixed result metadata plus a guest-requested variable output region.
- [x] Reject negative bufSize, fixed-header addition overflow and output descriptors shorter than the complete result.
- [x] Apply validation to glGetActiveAttrib, glGetActiveUniform and glGetTransformFeedbackVarying.
- [x] Apply validation to glGetActiveUniformBlockName and glGetProgramResourceName.
- [x] Apply validation to glGetProgramInfoLog and glGetShaderInfoLog.
- [x] Allocate large return storage with a checked allocator and zero-initialize the complete host result buffer before guest_read.
- [x] Add an eleventh portable C99 host-contract executable and include the helper in the QEMU object list and CI path filters.
- [ ] Pass the eleven-target host-contract workflow and full Windows Trinity/QEMU build after Chunk 58.
- [ ] Exercise valid and malformed query requests on an Android guest after its producer ABI is independently established.

This change bounds host-side output capacity and prevents uninitialized result-buffer
tail bytes from being returned. It does not establish the guest-side transport ABI
or physical GPU/game compatibility.


## Compressed-texture format query bounds (Chunk 62)

- [x] Treat `GL_COMPRESSED_TEXTURE_FORMATS` as a driver-sized array rather than the scalar fallback in `gl_pname_size()`.
- [x] Query `GL_NUM_COMPRESSED_TEXTURE_FORMATS` before requesting the format list.
- [x] Reject negative counts and validate overflow-safe output bytes plus full guest scatter capacity before the result call.
- [x] Use checked zero-initialized storage and copy back only the exact result byte count.
- [x] Extend the portable C99 counted-array test with exact, truncated, zero-count and negative-count cases.
- [ ] Pass PR host-contract and full Windows Trinity/QEMU CI.
- [ ] Verify the guest output descriptor convention against the matching versioned guest producer ABI.

This is host-side GL query marshalling only; it does not establish Android guest ABI compatibility or physical GPU/game validation.


## GL compressed-format typed getter bounds (Chunk 63)

The host decoder now shares one result-size helper across `glGetBooleanv`,
`glGetFloatv` and `glGetIntegerv`. For
`GL_COMPRESSED_TEXTURE_FORMATS`, the helper queries
`GL_NUM_COMPRESSED_TEXTURE_FORMATS`, validates the count and overflow-safe
byte length using the getter's actual element type, and checks the complete
guest scatter descriptor before the list query. The boolean and float handlers
also replace their legacy direct-pointer parsing and descriptor-length
copy-back with checked header extraction, zero-initialized result storage and
an exact-length copy. The C99 contract covers one-byte, four-byte and integer
element widths. This remains host-side marshalling only; guest ABI and physical
GPU/game behavior are not established.


## 64-bit GL state-query output bounds (Chunk 64)

The `glGetInteger64v` decoder used the older pname direct-pointer read and
copied the entire guest output descriptor after the host query. It now uses
the shared checked pname extraction and output-sizing path, validates the
result capacity against `gl_pname_size(pname) * sizeof(GLint64)` through the
overflow-safe counted-array helper, allocates checked zero-initialized
storage, and copies back only the required result bytes. The portable C99
contract adds exact, truncated, zero-count and negative-count cases for
64-bit elements. This changes only host result marshalling; guest descriptor
ABI compatibility and physical GPU/game behavior remain unverified.


## Indexed GL state-query output bounds (Chunk 65)

The indexed getters `glGetBooleani_v`, `glGetIntegeri_v` and
`glGetInteger64i_v` previously decoded the combined target/index header
through direct pointer casts and reserved only one output element. They now
share a bounded header decoder and the typed query-output sizing helper. The
number of result elements is derived from `gl_pname_size(target)`, with bytes
calculated using `GLboolean`, `GLint` or `GLint64` width; full scatter
capacity is checked before calling GL. Temporary results are zero-initialized
and only the exact required byte count is copied back. C99 tests cover one-
and four-element outputs with all three element widths. This is host-side
query marshalling only; guest descriptor ABI and physical GPU behaviour
remain unverified.



## Bounded glGetInternalformativ result output (Chunk 66)

The next remaining count-sized output path was `glGetInternalformativ`. Its
legacy handler decoded target, internalformat, pname and count with direct
casts from the guest pointer, computed the output extent using signed
`int` arithmetic, and copied the entire output descriptor back regardless
of the requested element count.

Chunk 66 replaces that path with the existing checked guest-payload decoder
and `memcpy` field extraction. The signed `GLsizei` count is validated by
`express_gpu_gl_counted_array_bytes` using the `GLint` element width, and
the complete output scatter capacity is verified before dispatch. The handler
uses checked zero-initialized storage and copies back only the exact
count-derived byte length. The QEMU-independent C99 contract adds explicit
exact-capacity, truncated, zero-count and negative-count cases.

No guest function IDs, parameter ordering, transport layout or asserted
guest ABI changed. Android guest producer compatibility and physical GPU/game
validation remain outstanding. PR/CI status is recorded in the latest
checkpoint below.



## Bounded glGetMultisamplefv query output (Chunk 67)

The `glGetMultisamplefv` path was another remaining getter that directly
cast a guest `GLenum pname + GLuint index` header, calculated a local
output extent using `gl_pname_size`, and copied the full output descriptor.
Chunk 67 generalizes the bounded two-field header decoder already used by
indexed queries, then uses the shared typed output-size helper with
`sizeof(GLfloat)`. The known `GL_SAMPLE_POSITION` pname maps to two
floats. The handler validates the complete scatter capacity before host GL,
uses checked zero-initialized storage and copies back exactly those bytes.

The C99 contract adds exact two-float sizing, short-descriptor rejection and
a larger descriptor case proving that the required copy-back size excludes
unused tail capacity. The indexed GL getter call sites continue using the
renamed generic header helper without changing their payload layout.

No command IDs, parameter ordering, transport layout or asserted guest ABI
changed. Guest ABI and physical GPU/game validation remain outstanding.



## Bounded glGetSynciv query output (Chunk 68)

The legacy `glGetSynciv` handler decoded its fixed sync-handle/pname/bufSize
header through direct pointer casts, calculated `bufSize * sizeof(GLint)`
in signed `int` arithmetic, and copied back the complete output descriptor.
Chunk 68 replaces the header read with the bounded guest-payload helper and
`memcpy`. It uses
`express_gpu_gl_counted_array_bytes_with_prefix` to reject a negative
`bufSize`, validate overflow-safe array sizing, include the fixed
`GLsizei length` prefix, and verify complete output descriptor capacity
before host GL dispatch. Checked zero-initialized storage is copied back for
only the exact required prefix-plus-array extent.

The C99 counted-array contract now covers exact capacity, truncation,
zero-count prefix reservation, negative count and excess descriptor tail
capacity. No guest function IDs, parameter ordering or transport layout
changed. The guest sync-handle/output descriptor convention remains
unverified pending matching producer source.


## Bounded texture-level parameter query output (Chunk 69)

The paired `glGetTexLevelParameteriv` and `glGetTexLevelParameterfv`
handlers previously used direct target/level/pname pointer casts, local
`gl_pname_size(pname) * sizeof(element)` arithmetic and full-descriptor
copy-back. Chunk 69 replaces the input path with a bounded three-field
header decoder that copies the fields using `memcpy`. It reuses
`glv3_get_query_output_bytes` with the precise `GLint`/`GLfloat` width,
checks the full guest scatter capacity before the host GL call, allocates
zero-initialized result storage and copies back only the required bytes.
Both the legacy target-based calls and the DSA texture-name calls retain
their existing dispatch semantics.

The C99 counted-array contract includes scalar/four-element integer and float
result sizing, truncated descriptor rejection and exclusion of unused
descriptor tail capacity. No command ID, argument order, guest transport or
asserted ABI was changed. PR/CI validation is pending; the guest-side
producer descriptor convention remains unverified.


## Bounded texture parameter query output (Chunk 70)

The `glGetTexParameteriv` and `glGetTexParameterfv` handlers previously
decoded the fixed target/pname input with direct casts, sized the typed result
using local arithmetic, and copied back the entire output descriptor. Chunk
70 uses a new bounded two-`GLenum` header decoder and the shared typed query
output-size helper. It verifies complete guest scatter capacity before
dispatch, allocates zero-initialized `GLint`/`GLfloat` storage and copies
back only the exact required result bytes.

The existing `GL_TEXTURE_EXTERNAL_OES` path is retained, including its
active-texture selection, temporary `GL_TEXTURE_2D` binding and restoration
of the prior 2D binding/active texture. The DSA branch continues to resolve
the guest texture name and use the texture-object query API. The portable
C99 contract adds scalar/four-element integer and float sizing, truncation
and extra-descriptor-capacity cases. No command IDs, parameter order,
transport layout or asserted ABI changed; matching guest producer
compatibility remains unverified.


## Bounded sampler parameter query output (Chunk 71)

The `glGetSamplerParameteriv` and `glGetSamplerParameterfv` handlers
previously decoded the fixed sampler-name/pname input through direct
guest-pointer casts, calculated typed output length locally and copied the
entire output descriptor. Chunk 71 replaces this with a bounded
`GLuint + GLenum` header decoder using the checked guest-payload helper
and aligned `memcpy`. It uses the shared pname-derived byte sizing helper
with the exact `GLint`/`GLfloat` element width, validates complete output
scatter capacity before GL dispatch, allocates zero-initialized result
storage and copies back only the exact required bytes.

The portable C99 counted-array contract adds eight scalar/vector integer
and float cases covering exact capacity, truncation and exclusion of
unused descriptor tail capacity. No guest function IDs, parameter order,
transport layout or asserted ABI changed. The matching guest sampler-handle
and output descriptor convention, Android runtime and physical GPU/game
validation remain outstanding.


### Sampler border-color component sizing

The bounded sampler query path also exposed a missing entry in the shared
`gl_pname_size()` table: `GL_TEXTURE_BORDER_COLOR` fell through to the
one-element default even though it returns four components. Chunk 71 adds
it to the four-component case. The scalar/vector C99 sizing labels now make
the four-element border-color result explicit for both integer and float
queries.


## Bounded query-object getter output (Chunk 72)

The paired `glGetQueryiv` and `glGetQueryObjectuiv` handlers previously
read their fixed target/query-name plus pname headers using direct guest
pointer casts, sized result storage locally and copied back the complete
output descriptor. Chunk 72 now uses the bounded `GLenum + GLenum` and
`GLuint + GLenum` decoders, then the shared pname-derived result sizing
helper with the precise `GLint` and `GLuint` element widths. The handlers
validate full scatter capacity before the host GL query, use checked
zero-initialized buffers and copy back only exact result bytes.

Six portable C99 contract checks cover scalar integer and unsigned-integer
output, truncated descriptors and excess descriptor capacity. No guest
function IDs, parameter order, transport layout or asserted ABI changed.
The matching guest query-object handle/output descriptor convention, Android
runtime and physical GPU/game validation remain outstanding.


## Bounded framebuffer query getter output (Chunk 73)

The legacy `glGetFramebufferAttachmentParameteriv` and
`glGetRenderbufferParameteriv` handlers previously used direct guest
pointer casts for fixed input headers, constructed output lengths locally
and copied the full output descriptor. Chunk 73 introduces a bounded
three-`GLenum` decoder for the framebuffer target/attachment/pname header
and reuses the existing two-`GLenum` decoder for the renderbuffer
target/pname header. Both handlers use the shared pname-derived result
sizing helper with `sizeof(GLint)`, validate complete guest scatter
capacity before dispatch, allocate zero-initialized result storage and
copy back only exact required bytes.

Six portable C99 checks cover exact scalar capacity, truncated output and
excess descriptor tail capacity for each getter. Push and PR host-contract
checks passed (11/11 CTest targets), as did the full Windows Trinity/QEMU
PR build, binary smoke tests and runtime preflight. Merged through [PR #26](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/26) at
`589175649fd00bf6a12c8813cf96cd4dda5ed9b8`. The separate
merge-triggered Windows workflow was still running at the latest check.
Guest output descriptor compatibility, Android runtime and physical
GPU/game validation remain outstanding.



## Bounded program and shader query output (Chunk 74)

The legacy `glGetProgramiv` and `glGetShaderiv` handlers directly cast
their `GLuint object + GLenum pname` input headers, calculated output
lengths locally and copied the complete output descriptors. Chunk 74
reuses the typed bounded decoder and shared pname-derived output-size
helper with `sizeof(GLint)`. Both handlers validate complete guest
scatter capacity before host dispatch, allocate checked zero-initialized
result storage and copy back only exact result bytes.

The program query retains its three-`GLint` result for
`GL_COMPUTE_WORK_GROUP_SIZE`; it is not treated as a scalar. Nine portable
C99 checks cover scalar program/shader results and three-component
program output, including truncated and oversized descriptors. Final
PR host-contract and full Windows Trinity/QEMU PR checks passed, including
binary smoke tests and runtime preflight. Merged through
[PR #27](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/27) at
`2622fa28da591c60beed78680bc1517096317a4c`. Merge-push checks also
passed. Guest object-handle/output descriptor compatibility, Android
runtime and physical GPU/game validation remain outstanding.

## Bounded framebuffer and program-pipeline parameter getters (Chunk 75)

The paired `glGetFramebufferParameteriv` and
`glGetProgramPipelineiv` handlers previously used direct guest-pointer
casts for fixed input headers, computed output capacity locally and copied
the entire guest output descriptor. Chunk 75 reuses the bounded
`GLenum + GLenum` and `GLuint + GLenum` header decoders and the shared
pname-derived byte-sizing helper with `sizeof(GLint)`. Both handlers
validate complete output scatter capacity before host GL dispatch, allocate
zero-initialized result buffers and copy back only the exact required bytes.

Six portable C99 checks cover exact scalar capacity, truncated descriptors
and excess descriptor tail capacity for both getters. Final PR-head
host-contract and full Windows Trinity/QEMU PR checks passed, including
binary smoke tests and runtime preflight. Merged through
[PR #28](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/28) at
`f976a6a32dd93a033ba4be990a3774c26ffd362f`. The merge-push host-contract
and Windows workflows were still running at the last check. Matching guest
output descriptor compatibility, Android runtime and physical GPU/game
validation remain outstanding.


## Bounded program-interface query output (Chunk 76)

The legacy `glGetProgramInterfaceiv` handler used direct casts to read its
fixed `GLuint program + GLenum programInterface + GLenum pname` header,
calculated output length locally and copied back the complete output
descriptor. Chunk 76 introduces a typed bounded three-field decoder using
the checked guest-payload helper and aligned `memcpy`. The handler now uses
the shared pname-derived output-size helper with the exact `GLint` width,
checks complete guest scatter capacity before host dispatch, allocates
zero-initialized result storage and copies back only the required scalar
bytes.

The C99 counted-array contract adds exact scalar capacity, truncated
descriptor rejection and excess-descriptor-capacity cases. No command IDs,
argument ordering, transport layout or asserted guest ABI changed.
PR/CI validation is pending. Matching guest producer descriptor convention,
Android runtime and physical GPU/game validation remain outstanding.


## Bounded uniform value getters (Chunk 77)

The paired host decoder paths `glGetUniformfv`, `glGetUniformiv` and
`glGetUniformuiv` previously read their fixed program/location header
through direct pointer casts and copied the complete output descriptor
without deriving its extent from the linked uniform type. Chunk 77 now
uses a typed bounded input decoder, resolves the host program ID and scans
the live linked program's active uniforms to match the requested nonnegative
location. Array elements are identified using their exact generated names,
so arrays of structures do not depend on a false assumption that every
element location is contiguous.

A fail-closed type mapper supplies exact component counts for supported
scalar, vector, matrix, sampler, image and atomic-counter types. The common
typed output helper checks the required component bytes and full guest
scatter capacity before the GL getter is called. Results are zero-initialized
and only exact required bytes are copied back. The C99 contract tests cover
the type/component mapping, including unknown-type rejection.

No guest IDs, argument ordering or transport layout changed. The matching
guest producer descriptor convention, Android runtime and physical GPU/game
validation remain outstanding.


## Bounded buffer parameter query outputs (Chunk 78)

The legacy `glGetBufferParameteriv` and
`glGetBufferParameteri64v` handlers decoded the fixed target/pname header
through direct guest-pointer casts and copied the complete output
descriptor. The 32-bit handler allocated a fixed `GLint` result, while
the 64-bit handler sized output using the general pname table without a
strict buffer-query allowlist. Chunk 78 replaces these paths with the
bounded two-`GLenum` decoder and a shared scalar-output contract.

The contract accepts supported buffer parameter pnames and requires an
exact `GLint` or `GLint64` width. The 64-bit getter is limited to buffer
size, map offset and map length. Both handlers validate full guest scatter
capacity before host GL dispatch, allocate zero-initialized result storage
and copy back only exact scalar bytes. Existing DSA named-buffer and
target-bound dispatch branches are preserved.

Portable C99 checks cover both element widths, exact and truncated
capacities, excess descriptor tails, invalid pnames and width mismatch.
PR-head host contracts [47635999883](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635999883),
PR-head Windows Trinity/QEMU
[47635999884](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635999884),
branch-push host contracts
[47635995853](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47635995853)
and merge-push host contracts
[47637139401](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47637139401)
passed. PR #32 merged at `1f9def54ece57dfe2309a1b67943f4f0a1e749cc`.
The merge-push Windows build
[47637139422](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47637139422)
was still compiling at the latest check. No guest IDs, parameter order
or transport layout changed. Matching guest producer descriptor
convention, Android runtime and physical GPU/game validation remain
outstanding.


## Bounded vertex attribute value getters (Chunk 79)

The four legacy `glGetVertexAttribfv`, `glGetVertexAttribiv`,
`glGetVertexAttribIiv` and `glGetVertexAttribIuiv` handlers decoded
their fixed index/pname header using direct guest-pointer casts and sized
their output with the generic `gl_pname_size()` fallback. Chunk 79
replaces the header access with the bounded `GLuint + GLenum` decoder
and uses a dedicated fail-closed pname/element-count contract.

The supported value-query pnames are the vertex-attrib array buffer
binding, enabled, size, stride, type, normalized, integer, long, divisor,
binding and relative-offset state values, plus `GL_CURRENT_VERTEX_ATTRIB`.
The current attribute value is a four-component vector for all four
getter types; the remaining accepted pnames are scalar. The pointer pname
is excluded because that belongs to the separate pointer getter. The
helper checks supported `GLfloat`, `GLint` or `GLuint` widths and
overflow-safe component sizing before dispatch. Each handler also
validates complete guest scatter capacity, uses checked zero-initialized
storage and copies back only exact result bytes.

Portable C99 tests cover the full scalar pname allowlist and scalar/vec4
outputs for float, signed and unsigned element widths. Truncation, excess
capacity, unsupported width, unknown pname, pointer pname and missing
size-output pointer are rejected or handled explicitly. No guest IDs,
argument order or transport layout changed. Matching guest producer
descriptor ABI, Android runtime and physical GPU/game validation remain
outstanding.


## Bounded program-name lookup getters (Chunk 80)

The `glGetAttribLocation`, `glGetUniformLocation` and
`glGetFragDataLocation` handlers previously cast the fixed program ID
directly from guest memory, acquired the name pointer with an unchecked
direct-pointer/fallback path and copied the full result descriptor after
writing one `GLint`. Chunk 80 introduces a typed bounded `GLuint`
decoder and a single-string materializer using the existing C-string
payload validator.

The string path validates one NUL terminator within the exact guest
descriptor bounds and works with both contiguous guest memory and
scatter-backed descriptors. The materializer reports whether it owns a
temporary host allocation, frees only that allocation and rejects
unterminated inputs before host GL is called. All three handlers validate
a complete scalar `GLint` output descriptor before lookup and copy back
only the exact result bytes.

Portable C99 tests cover exact single-name payloads, a valid empty name,
missing NUL, and pointer-array capacity rejection. No guest function IDs,
parameter ordering or transport layout changed. The producer's versioned
input/output descriptor ABI, Android runtime and physical GPU/game
validation remain outstanding.


## Bounded program resource scalar lookups (Chunk 81)

The legacy `glGetUniformBlockIndex`,
`glGetProgramResourceIndex` and `glGetProgramResourceLocation`
handlers used direct pointer casts for their program and optional
program-interface headers, unchecked name-pointer fallback paths and
full-descriptor output copies after writing one scalar value.

Chunk 81 reuses the bounded single-`GLuint` decoder for uniform-block
indexes and the bounded `GLuint + GLenum` decoder for program-resource
queries. All three reuse the Chunk 80 single-C-string materializer, which
validates one terminator inside the descriptor bounds and explicitly
tracks temporary storage ownership. The two index queries validate one
`GLuint` result; the resource location query validates one `GLint`
result. Complete scatter capacity is required before host GL dispatch,
and only the exact scalar result is copied back.

Portable C99 tests cover exact, truncated and oversized 32-bit scalar
outputs. No guest IDs, argument order or transport layout changed. The
versioned producer ABI, Android runtime and physical GPU/game validation
remain outstanding.

## Development continuation checkpoint — 7 December 2026

The authoritative implementation roadmap is [ROADMAP.md](ROADMAP.md).

Chunk 106 (`glShaderBinary`) merged through [PR #60](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/60) at `427629fe3cdc5c172cec2079d05243545fb9a008`; branch, PR-head and merge-push Express host-contract plus full Windows Trinity/QEMU checks passed.

Chunk 107 (`glProgramBinary_special`) merged through [PR #61](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/61) at `d587a25ed0e27452d74666415da39beba40738db`; branch, PR-head and merge-push Express host-contract plus full Windows Trinity/QEMU checks passed.

Chunk 108 (`glDrawBuffers`) merged through [PR #62](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/62) at `b557919969c635ae00f8e273f8c67f560d52f69a`. Branch-push host-contract [47791879411], PR-head host-contract [47791905552], MergeGuard [47791905585], Windows Trinity/QEMU [47791905424], merge-push host-contract [47794164860] and merge-push Windows Trinity/QEMU [47794164839] passed.

Chunk 109 (`glDrawArrays_origin` and `glDrawArraysInstanced_origin`) merged through [PR #63](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/63) at `e387d6eaab9e3bb582a6239380d49fa02b321beb`. Exact-head host-contract [47795110276], MergeGuard [47795110473] and full Windows Trinity/QEMU [47795110331] passed. Merge-push host-contract [47796455063] passed; merge-push Windows [47796455289] was in progress at the latest checkpoint.

Chunk 110 is active on `chunk-110-bounded-draw-elements-instanced-header`. It bounds the fixed 24-byte input to `FUNID_glDrawElementsInstanced_with_bound`, preserving the mode/count/type/index-offset/instance-count layout and existing dispatch while decoding with `memcpy`.

Continue from the current roadmap and source state. Do not restart completed payload-hardening work or claim guest ABI compatibility from host-only tests.

## Development continuation checkpoint — 8 December 2026

The authoritative implementation roadmap is [ROADMAP.md](ROADMAP.md).

Chunk 134 (`glBindFramebuffer`) merged through [PR #88](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/88) at `a9d134cd570b36467912e9a4a97a4ef612399cfc`. Exact-head Express host-contract [48076632271](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076632271), full Windows Trinity/QEMU [48076630845](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48076630845), merge-push Express host-contract [48079184756](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079184756) and merge-push Windows Trinity/QEMU [48079184740](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48079184740) passed.

Chunk 135 (`glBindProgramPipeline`) merged through [PR #89](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/89) at `91e1d0f109b32c23610ae18fd3583d4d76fadfe6`. Exact-head host-contract [48080521338](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521338), MergeGuard [48080521419](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521419) and full Windows Trinity/QEMU [48080521305](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48080521305) passed. Merge-push host-contract [48082611411](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48082611411) passed; merge-push Windows Trinity/QEMU [48082611451](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48082611451) was in progress at the latest check.

Chunk 136 is active on `chunk-136-bounded-bind-transform-feedback`. `FUNID_glBindTransformFeedback` (function ID 178) carries an 8-byte `GLenum target + GLuint feedback_id` header in the host handler. The change removes the legacy raw-pointer/fallback path, reuses `glv3_get_enum_index_params` and the alignment-safe C99 `express_gpu_gl_two_uint_header_decode`, adds a 32-bit type-width guard to the shared helper, and preserves guest-to-host feedback-ID translation plus `glBindTransformFeedback` dispatch. C99 tests identify the exact unaligned header, field order, descriptor tail and truncated-input cases. Branch and PR CI remain pending.

Continue from the current roadmap and source state. Do not change guest function IDs, parameter order or transport layout, and do not claim guest ABI compatibility from host-only tests.
## Development continuation checkpoint: 8 December 2026 (Chunk 137)

Chunk 136 (glBindTransformFeedback) exact-head Express host-contract,
MergeGuard and full Windows Trinity/QEMU runs passed on exact head
ae83c1efa18bd6752e3d7846516fc368eecb6348.

Chunk 137 is active on chunk-137-bounded-bind-attrib-location.
The selected operation is FUNID_glBindAttribLocation: it still reads the
program and index via unaligned raw casts and scans the trailing guest name
using strlen before verifying that the string fits the payload. The current
change decodes the fixed 8-byte prefix with the existing C99 two-uint32_t
decoder, validates a NUL terminator within the remaining payload, and
retains host-program translation and GL dispatch. Contract tests cover
unaligned input, field order, truncated prefix and bounded names.

Do not alter guest IDs, argument order or transport layout. Do not claim
proprietary guest ABI compatibility from host-only tests. Continue the
single-operation bounded-decoder sequence only after checking live branch,
PR and CI state.
## Development continuation checkpoint: 8 December 2026 (Chunk 143)

Chunk 142 (glTexStorage2DMultisample) merged through PR #96 at
e1353b0fa1fa910ef5f461f7fbc93adfd324b9be. Branch-push Express
host-contract 48126129299, exact-head Express host-contract 48126190885,
MergeGuard 48126190545, full Windows Trinity/QEMU 48126190864 and
post-merge Express host-contract 48128247369 passed. Post-merge full
Windows Trinity/QEMU 48128246986 remained in progress at the latest check.

Chunk 143 is active on chunk-143-bounded-discard-framebuffer.
The selected operation is FUNID_glDiscardFramebufferEXT (function ID 406).
Its input has a fixed GLenum target + signed GLsizei count prefix followed
by a variable-length GLenum attachment list. The old handler used unaligned
raw reads, unsafe count-based byte arithmetic and a legacy fallback
allocation. The current change introduces a C99 decoder backed by checked
prefix-plus-array sizing, validates the complete positive-count payload,
and copies attachments into aligned host storage before existing enum
remapping. Negative counts are preserved so OpenGL can report its normal
error; zero count requires no array. The function ID, parameter guard and
glInvalidateFramebuffer dispatch remain unchanged.

The immediate architecture priority remains obtaining authoritative
guest-side Express producer ABI evidence. PROTOCOL_CONTRACT.md records that
the public host source does not include the proprietary guest producer and
that no versioned guest ABI specification has been identified. Do not infer
guest compatibility or alter wire layout from host-only tests.

Do not alter guest IDs, argument order or transport layout. Continue only
after checking the live branch, PR and CI state.


## Development continuation checkpoint: 9 December 2026 (Chunk 155)

Chunk 154 (`FUNID_glLightxvOES`, function ID 329) merged through
[PR #108](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/108)
at `cda350fdd713166d9fdbb8e07a590f2259af2d4c`. Exact-head Express
host-contract [48272923789](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48272923789),
MergeGuard [48272923650](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48272923650),
full Windows Trinity/QEMU [48272923822](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48272923822),
merge-push Express host-contract [48274726935](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48274726935)
and merge-push Windows Trinity/QEMU [48274726843](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48274726843)
all passed.

Chunk 155 is active on `chunk-155-bounded-materialxv-payload`.
It hardens `FUNID_glMaterialxvOES` (function ID 331), replacing direct
guest-pointer casts and full-descriptor fallback allocation with the
generic bounded two-enum vector materializer already introduced for
Chunk 154. The handler will preserve `face + pname + GLfixed[]`
ordering and the existing dispatch, while copying the complete pname-sized
vector into aligned host storage. C99 tests cover unaligned four-value
`GL_AMBIENT_AND_DIFFUSE`, scalar `GL_SHININESS`, the shared three-value
`GL_SPOT_DIRECTION` sizing entry (generic extent check only), signed fixed-point bits, descriptor tails, truncation,
null input, overflow and missing output pointers.

The proprietary guest producer ABI, Android runtime, physical GPU rendering,
display-route validation and target-application compatibility remain
unverified. Do not infer Android guest compatibility from host-side contract
tests or alter function IDs, argument order or transport layout.


## Development continuation checkpoint: 9 December 2026 (Chunk 156)

Chunk 155 (`FUNID_glMaterialxvOES`, function ID 331) merged through
[PR #109](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/109)
at `ddf4585ade7356d84e008adc7eaab053aebd315c`. Exact-head Express
host-contract [48312726287](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312726287),
MergeGuard [48312726828](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312726828)
and full Windows Trinity/QEMU [48312726293](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48312726293)
passed. Merge-push Express host-contract [48314370678](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48314370678)
passed; merge-push Windows Trinity/QEMU
[48314370561](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48314370561)
passed after the merge.

Chunk 156 is active on `chunk-156-bounded-point-parameterxv-payload`.
It hardens `FUNID_glPointParameterxvOES` (function ID 333), replacing
direct guest-pointer casts and whole-descriptor fallback allocation with
the existing bounded single-enum vector materializer. The handler preserves
`GLenum pname + GLfixed[]` ordering and the existing dispatch, while copying
the complete pname-sized vector into aligned host storage. C99 tests cover
an unaligned three-value `GL_POINT_DISTANCE_ATTENUATION` vector,
scalar `GL_POINT_SIZE_MIN`, signed fixed-point bits, descriptor tails,
truncation, null input, overflow and missing output pointers.

The proprietary guest producer ABI, Android runtime, physical GPU rendering,
display-route validation and target-application compatibility remain
unverified. Do not infer Android guest compatibility from host-side contract
tests or alter function IDs, argument order or transport layout.


## Development continuation checkpoint: 9 December 2026 (Chunk 157)

Chunk 156 (`FUNID_glPointParameterxvOES`, function ID 333) merged through
[PR #110](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/110)
at `d14d6d83d1c55a6445663e2bda1dbed02894554c`. Exact-head Express
host-contract [48315842862](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315842862),
MergeGuard [48315842992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315842992)
and full Windows Trinity/QEMU [48315842851](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48315842851)
passed. Merge-push Express host-contract
[48318372268](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48318372268)
passed; merge-push Windows Trinity/QEMU
[48318372267](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48318372267)
remains in progress at this checkpoint.

Chunk 157 is active on `chunk-157-bounded-clipplanex-payload`.
It hardens `FUNID_glClipPlanexOES` (function ID 326), replacing direct
guest-pointer casts and whole-descriptor fallback allocation with a fixed
20-byte bounded payload read. The existing alignment-safe enum-vector
layout validator decodes the plane enum and validates exactly four
`GLfixed` values. The equation is copied into aligned host storage before
the unchanged `glClipPlanexOES` dispatch. C99 coverage checks an unaligned
plane/equation record, signed fixed-point preservation, descriptor tails,
truncation, null input, overflow and missing output pointers.

The proprietary guest producer ABI, Android runtime, physical GPU rendering,
display-route validation and target-application compatibility remain
unverified. Do not infer Android guest compatibility from host-side contract
tests or alter function IDs, argument order or transport layout.


## Development continuation checkpoint: 11 December 2026 (Chunk 209)

Chunk 208 (`FUNID_glProgramUniformMatrix3x2fv`, function ID 353) merged
through [PR #162](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/162)
at `3cd635b5c25a68d2e6f4ff9ff29c6bb601bb060a`. Exact-head Express
host-contract [48801942642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48801942642),
MergeGuard [48801942814](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48801942814)
and full Windows Trinity/QEMU [48801942979](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48801942979)
passed. Post-merge Express host-contract [48804352253](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48804352253)
and Windows Trinity/QEMU [48804352284](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48804352284)
were still in progress at the latest check.

Chunk 209 is active on `chunk-209-bounded-program-uniform-matrix2x4fv`.
It hardens `FUNID_glProgramUniformMatrix2x4fv` (function ID 354), whose
host-observed input is a 16-byte header followed by eight 32-bit
`GLfloat` values per matrix. It reuses
`glv3_get_program_uniform_matrix_fv_params` with component width eight,
copying values into aligned storage before the unchanged OpenGL dispatch.
C99 tests cover unaligned input, exact sizing, signed location, transpose,
raw float bits, descriptor tails, truncation, negative/zero counts and
output clearing.

Do not alter guest IDs, argument order or transport layout. Do not infer
proprietary guest ABI compatibility from host-side tests.


## Development continuation checkpoint: 11 December 2026 (Chunk 210)

Chunk 209 (`FUNID_glProgramUniformMatrix2x4fv`, function ID 354) merged
through [PR #163](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/163)
at `74dc18cede63aa5e606072b695cff80548892d7d`. Exact-head Express
host-contract [48805264883](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48805264883),
MergeGuard [48805264801](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48805264801)
and full Windows Trinity/QEMU [48805264830](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48805264830)
passed. Post-merge Express host-contract [48807959318](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48807959318)
passed; post-merge Windows Trinity/QEMU
[48807959346](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48807959346)
was still running when Chunk 210 started.

Chunk 210 is active on `chunk-210-bounded-program-uniform-matrix4x2fv`.
It hardens `FUNID_glProgramUniformMatrix4x2fv` (function ID 355). The
host-observed record has a 16-byte header followed by eight 32-bit
`GLfloat` values per matrix. The handler reuses
`glv3_get_program_uniform_matrix_fv_params` with component width eight,
copying values into aligned storage before the unchanged OpenGL dispatch.
C99 tests cover unaligned input, exact sizing, signed location, transpose,
raw float bits, descriptor tails, truncation, negative/zero counts and
output clearing.

Do not alter guest IDs, argument order or transport layout. Do not infer
proprietary guest ABI compatibility from host-side tests.


## Development continuation checkpoint: 11 December 2026 (Chunk 211)

Chunk 210 (`FUNID_glProgramUniformMatrix4x2fv`, function ID 355) merged
through [PR #164](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/164)
at `9ee8f5888e916e3b8dbd1babd841e3c58a29bb79`. Exact-head Express
host-contract [48809176719](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48809176719),
MergeGuard [48809176512](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48809176512)
and full Windows Trinity/QEMU [48809176531](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48809176531)
passed. Post-merge Express host-contract
[48810759959](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48810759959)
and Windows Trinity/QEMU
[48810759840](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48810759840)
passed as well.

Chunk 211 is active on `chunk-211-bounded-program-uniform-matrix3x4fv`.
It hardens `FUNID_glProgramUniformMatrix3x4fv` (function ID 356), whose
inspected legacy record has a 16-byte header and twelve 32-bit
`GLfloat` values per matrix. It reuses
`glv3_get_program_uniform_matrix_fv_params` with component width twelve,
copying values into aligned storage before the unchanged OpenGL dispatch.
C99 tests cover unaligned input, exact sizing, signed location, transpose,
raw float bits, descriptor tails, truncation, negative/zero counts and
output clearing.

Do not alter guest IDs, argument order or transport layout. Do not infer
proprietary guest ABI compatibility from host-side tests.


## Development continuation checkpoint: 11 December 2026 (Chunk 212)

Chunk 211 (`FUNID_glProgramUniformMatrix3x4fv`, function ID 356) merged
through [PR #165](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/165)
at `59e5bf290ed57d38b626526f285c5c7f65478cc1`. Exact-head Express
host-contract [48816085048](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085048),
MergeGuard [48816085047](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085047)
and full Windows Trinity/QEMU [48816085124](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085124)
passed. Post-merge Express host-contract
[48818720018](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818720018)
passed; Windows Trinity/QEMU
[48818719992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818719992)
was compiling Trinity/QEMU at this checkpoint.

Chunk 212 is active on
`chunk-212-bounded-program-uniform-matrix4x3fv`. It hardens
`FUNID_glProgramUniformMatrix4x3fv` (function ID 357), whose inspected
legacy record has a 16-byte header and twelve 32-bit `GLfloat` values per
matrix. It reuses `glv3_get_program_uniform_matrix_fv_params` with
component width twelve, copying values into aligned storage before the
unchanged OpenGL dispatch. C99 tests cover unaligned input, exact sizing,
signed location, transpose, raw float bits, descriptor tails, truncation,
negative/zero counts and output clearing.

Do not alter guest IDs, argument order or transport layout. Do not infer
proprietary guest ABI compatibility from host-side tests.


## Development continuation checkpoint: 11 December 2026 (Chunk 213)

Chunk 211 (`FUNID_glProgramUniformMatrix3x4fv`, function ID 356) merged
through [PR #165](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/165)
at `59e5bf290ed57d38b626526f285c5c7f65478cc1`. Exact-head Express
host-contract [48816085048](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085048),
MergeGuard [48816085047](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085047)
and full Windows Trinity/QEMU [48816085124](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48816085124)
passed. Post-merge Express host-contract
[48818720018](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818720018)
and Windows Trinity/QEMU
[48818719992](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48818719992)
passed.

Chunk 212 (`FUNID_glProgramUniformMatrix4x3fv`, function ID 357) merged
through [PR #166](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/166)
at `379cfe571dbebf2c763e54963a27f7be289197c9`. Exact-head Express
host-contract [48819456725](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456725),
MergeGuard [48819456916](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456916)
and full Windows Trinity/QEMU [48819456758](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48819456758)
passed. Post-merge Express host-contract
[48821966522](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48821966522)
passed. Windows Trinity/QEMU
[48821966291](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48821966291)
passed after this checkpoint.

Chunk 213 (`FUNID_glDrawTexiOES`, function ID 364) merged through
[PR #167](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/167) at
`0ecb2f1a687da1385ee5280fd91c03e2d5e510fc`. Post-fix branch-push
Express host-contract [48826108081](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826108081),
exact-head Express host-contract
[48826210871](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210871),
MergeGuard [48826210644](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210644)
and full Windows Trinity/QEMU
[48826210642](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48826210642)
passed. Post-merge Express host-contract
[48828711014](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711014)
passed; post-merge Windows Trinity/QEMU
[48828711068](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48828711068)
was still running at the latest check.

Chunk 214 is active on `chunk-214-bounded-flush-mapped-range-payload`.
It hardens `FUNID_glFlushMappedBufferRange_special` (function ID 370).
The host-observed fixed header is 20 bytes: a 32-bit target followed by
signed 64-bit offset and length values. The C99 layout helper uses
`memcpy`, rejects null or truncated input, clears outputs on failure and
ignores trailing descriptor capacity. The runtime uses bounded guest
payload materialization and requires 64-bit host `GLintptr` and
`GLsizeiptr`. The original second data parameter and special GL dispatch
are unchanged. Contract-test and production object registrations are
included in the active branch.

Do not alter guest IDs, argument order or transport layout. Do not infer
the proprietary guest producer ABI, Android runtime compatibility or
physical GPU/display behavior from host-side contract and build tests.

## Development continuation checkpoint: 11 December 2026 (Chunk 215)

Chunk 214 (`FUNID_glFlushMappedBufferRange_special`, function ID 370)
is merged through [PR #168](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/168)
at `ae592673d2708879625397ed547f5d9943a046ae`. The default branch has no
open PRs or issues at this checkpoint.

Chunk 215 is active on `chunk-215-bounded-unmap-buffer-input`. It hardens
`FUNID_glUnmapBuffer_special` (function ID 117), whose inspected legacy
handler consumes a fixed four-byte host header containing one 32-bit
`GLenum target`. The new C99 decoder uses `memcpy`, rejects null or
truncated input and missing output storage, clears the output on failure,
and ignores descriptor tail capacity. The runtime wrapper uses bounded
guest-payload materialization for exactly four bytes and verifies the host
`GLenum` width before preserving the existing dispatch.

The function ID, parameter-count guard and `d_glUnmapBuffer_special`
dispatch are unchanged. The branch includes a dedicated C99 contract
executable, CTest registration, production object registration, a Chunk
215 plan and updates to the status, roadmap and protocol map.

Do not infer the proprietary Android guest producer ABI from these
host-side expectations. Android runtime behavior, physical GPU rendering,
display routing and target-application compatibility remain unverified.
Branch-push, exact-head Express host-contract, MergeGuard and full Windows
Trinity/QEMU validation are required before merge, followed by post-merge
validation.

## Development continuation checkpoint: 11 December 2026 (Chunk 216)

Chunk 215 (`FUNID_glUnmapBuffer_special`, function ID 117) merged through
[PR #169](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/169)
as `1b60346943a774f1ff713794171d160d12ce11c4`. Its final PR-head
Express host-contract [48833125755](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48833125755),
MergeGuard [48833125879](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48833125879)
and Windows Trinity/QEMU [48833125931](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48833125931)
workflows passed. Post-merge Express host-contract
[48835651242](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48835651242)
passed. Post-merge Windows Trinity/QEMU
[48835651519](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48835651519)
was still running at the start of Chunk 216.

Chunk 216 is active on `chunk-216-bounded-map-buffer-range-write`.
It hardens `FUNID_glMapBufferRange_write` (function ID 116), whose
inspected legacy handler consumes a 24-byte host header: 32-bit target,
signed 64-bit offset, signed 64-bit length and 32-bit access bitfield.
The dedicated C99 decoder uses `memcpy` for every field, preserves the
signed 64-bit values and full access bitfield, rejects null/truncated input
and missing outputs, clears supplied outputs on failure, and ignores
descriptor tail capacity. The runtime wrapper materializes exactly 24 bytes
through `glv3_get_guest_payload` and checks host GL field widths.

The function ID, parameter-count guard and `d_glMapBufferRange_write`
dispatch are unchanged. The branch includes a standalone C99 contract
executable, CTest and production object registration, Chunk 216 plan and
updates to the status, roadmap and graphics protocol map.

Do not infer the proprietary Android guest producer ABI from these
host-side expectations. Android runtime behavior, physical GPU rendering,
display routing and target-application compatibility remain unverified.
Exact-head Express host-contract, MergeGuard and full Windows Trinity/QEMU
validation are required before merge, followed by post-merge validation.

## Development continuation checkpoint: 11 December 2026 (Chunk 217)

Chunk 216 (`FUNID_glMapBufferRange_write`, function ID 116) merged
through [PR #170](https://github.com/armanpreet-singh/FF-GPU-runtime/pull/170)
into main at `0f6f5ade31738be5901152ddd7f45f779a35925e`. Exact-head Express
host-contract [48836608938](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48836608938),
MergeGuard [48836609119](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48836609119)
and Windows Trinity/QEMU
[48836609024](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48836609024)
all passed. Post-merge Express host-contract
[48839241073](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48839241073)
and full Windows Trinity/QEMU
[48839241326](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/48839241326)
passed.

Chunk 217 is active on `chunk-217-bounded-buffer-data-input`. It hardens
`FUNID_glBufferData_custom` (function ID 371), whose inspected host
handler consumes a fixed 16-byte header: 32-bit target, signed 64-bit size
and 32-bit usage. The separate data parameter remains
`all_para[1].data`. The new C99 decoder uses `memcpy`, preserves the
signed size, rejects null/truncated input and missing outputs, clears
supplied outputs on failure, and ignores descriptor-tail capacity. The
runtime wrapper materializes exactly 16 bytes through
`glv3_get_guest_payload` and validates host GL field widths.

The function ID, parameter-count guard, data parameter and
`d_glBufferData_custom` dispatch are unchanged. The branch includes a
standalone C99 contract executable, CTest and production object
registration, Chunk 217 plan and updates to the status, roadmap and
graphics protocol map.

Do not infer the proprietary Android guest producer ABI from these
host-side expectations. Android runtime behavior, physical GPU rendering,
display routing and target-application compatibility remain unverified.
Exact-head Express host-contract, MergeGuard and full Windows Trinity/QEMU
validation are required before merge, followed by post-merge validation.


## Development continuation checkpoint: 17 December 2026 — Android renderer V2

The local `main` branch is synchronized with `origin/main` at `2bfb5fe1`.
The remote-only commits brought in PR #205's physical Android test report and
PR #206's upstream Trinity guest/launch-contract findings. They did not modify
the local EGL/WGL renderer work.

The developer applied the local V2 EGL resource-lifetime/sync patch on top of
the existing uncommitted threading patch. The Windows MSYS2 UCRT64 build
completed with `BUILD_EXIT=0`. The runtime launch used `-L ./pc-bios`, WHPX,
4 GiB RAM, four vCPUs, SDL, `direct-express-pci`, the local Trinity Android
x86_64 `hda.img` and `android_x86_64.iso`; QEMU exited normally with code 0.

V2 log summary:

- `error! glBindEGLImage: missing gbuffer`: 0.
- `SYNC_MISSING`: 0.
- `SYNC_CREATE` and `EGL_CREATE_SYNC_DISPATCH`: observed for handles 1–12 in
  their respective process scopes.
- `IMAGE_BIND_RECOVER`: 0, so this run did not exercise the cache-recovery path.
- `waiting gbuffer(release writing) out of time 12`: 7 occurrences.

Visual status remains failed/partial. The guest showed some icons and controls,
but text was absent and multiple areas remained white or grey blank rectangles.
Do not interpret zero missing-resource counters as a successful render.

Next code investigation: trace the complete producer/consumer protocol for
`Graphic_Buffer.is_writing` and `writing_ok_event`. Inspect the write-start path
in `glv3_trans.c`, release paths in `egl_draw.c`/`egl_surface.c`, and the timed
wait in `d_glBindEGLImage()` in `glv3_status.c`. Confirm event reset and signal
coverage, state visibility, cancellation paths and lock ordering. Determine
whether the consumer waits while holding `gbuffer->is_lock` that the producer
needs to complete. Preserve resource lifetime protection; do not hide the issue
by increasing the wait interval or switching to an unbounded wait without
proving shutdown/cancellation safety.

The full test record is
[RENDERER_RUNTIME_TEST_2026-12-17.md](RENDERER_RUNTIME_TEST_2026-12-17.md).
The scripted manifest/ADB smoke test was not run. Android fingerprint/API/ABI,
font/text rendering, texture correctness, physical GPU selection, display routing
and target-application compatibility remain unverified. All local renderer
changes are uncommitted and must not be pushed until the writer protocol and
visual output are validated.


## Development continuation checkpoint: 17 December 2026 — GBuffer writer protocol V3

The V2 runtime test had seven writer-release timeouts of about 12 ms, zero
`SYNC_MISSING`, and zero `glBindEGLImage: missing gbuffer` messages. Text was
still absent and white/grey blank surfaces remained visible.

Source inspection confirmed that `gl3_decode_invoke()` begins a write interval;
`d_eglQueueBuffer()` and the old-surface path in `d_eglMakeCurrent()` release
it. The critical lock-order issue was that `d_glBindEGLImage()` waited while
holding `gbuffer->is_lock`, but QueueBuffer needed that lock to look up the
GBuffer before it could complete the handoff. The old reader then continued
binding even after a 12 ms wait timed out.

The latest V3 candidate replaces the auto-reset Win32 event with GLib
`GMutex`/`GCond` state. It releases `is_lock` during waits, protects the
GBuffer lifetime with `active_bind_refs` across the wait/QueueBuffer handoff,
and serializes writer starts across render-context owners. A second writer waits
up to one second for the first writer to finish; if the wait expires,
`gl3_decode_invoke()` does not dispatch that GL call. The writer's lifetime
reference is released only when the write interval ends. The image bind also
refuses to sample a buffer if its writer does not finish within the wait bound.

The V3 patch passes `git apply --check` against the V2 source snapshot, but it
has not been compiled or run in QEMU/Android. After applying, run `make -j4` in
MSYS2 UCRT64, then repeat the Trinity guest test. Inspect
`GBUFFER_WRITE_BEGIN`, `GBUFFER_WRITE_END`,
`GBUFFER_WRITE_BEGIN_WAIT_FAILED`, and `GBUFFER_WRITE_WAIT_FAILED`. Confirm
matching begin/end pairs by GBuffer ID/owner and investigate any timeout. Then
verify text, icons and all previously blank surfaces in a fresh screenshot.
Keep source changes and documentation uncommitted until both runtime behavior
and visual output are validated.

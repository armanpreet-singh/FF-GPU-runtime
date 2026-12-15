# FF-GPU Express host contract checks

This standalone test target validates selected host-side contracts from the
imported Trinity/QEMU Express implementation without depending on the QEMU
runtime, GLib, OpenGL or Vulkan build dependencies.

It contains forty-eight test executables:

- **Protocol contract (C++20):** packed function-ID extraction (device ID,
  operation ID and flag bits), plus the host declaration of
  `Direct_Express_Flag_Buf` (size, alignment and field offsets).
- **Renderer backend contract (C99):** version-1 C vtable ABI/version and
  size checks, dispatch for both context modes, explicit unbind, destruction,
  invalid-mode rejection and error propagation through a mock backend.
- **GL BufferData payload contract (C99):** validates the fixed 16-byte target/size/usage header, unaligned decoding, signed 64-bit size boundaries, ignored descriptor tails, null/truncated input and output clearing.
- **GL BufferSubData payload contract (C99):** validates the fixed 20-byte target/offset/size header, unaligned decoding, signed 64-bit offset/size boundaries, ignored descriptor tails, null/truncated input and output clearing.
- **GL TexSubImage2D payload contract (C99):** validates the fixed 36-byte nine-field header, unaligned decoding, signed 32-bit field boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL TexSubImage3D payload contract (C99):** validates the fixed 44-byte eleven-field header, unaligned decoding, signed 32-bit offset/dimension boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL glPrintf payload contract (C99):** validates the fixed four-byte signed length header, unaligned decoding, signed 32-bit boundaries, descriptor-tail ignoring, null/truncated input, output clearing and positive output-length bounds against the separate guest allocation.
- **GL BindEGLImage payload contract (C99):** validates the fixed 28-byte five-field record, unaligned decoding, 32-bit and 64-bit handle boundaries, descriptor-tail ignoring, null/truncated input and output clearing.
- **GL GraphicBufferData payload contract (C99):** validates the fixed 36-byte seven-field header, unaligned decoding, handle and signed-field preservation, padded and unpadded row extents, arithmetic-overflow rejection, descriptor-tail ignoring, null/truncated input and output clearing.
- **GL ReadGraphicBuffer payload contract (C99):** validates the shared 36-byte header and bounded host-to-guest readback extent, including padded rows, short output allocations, invalid dimensions/stride and overflow.
- **GL static-values payload contract (C99):** validates overflow-safe snapshot sizing, bounded guest copy lengths, short/exact/oversized output descriptors and invalid arguments; the dispatcher separately checks total scatter capacity before copying.
- **GL program-data payload contract (C99):** validates the fixed eight-byte program/length header, unaligned decoding, zero program, zero/negative lengths, truncated records, ignored descriptor tails and output clearing.
- **GL program-data snapshot sizing contract (C99):** validates nonnegative GL-reported counts and name capacities, checked aggregate allocation sizing, legacy signed-int bounds, short/exact/oversized saved-snapshot readback lengths and failure-output clearing.
- **GL BindImageTexture payload contract (C99):** validates the packed 25-byte unit/texture/level/layered/layer/access/format record, unaligned decoding, signed and unsigned field preservation, ignored descriptor tails, truncation, null input and output clearing.
- **GL DispatchCompute payload contract (C99):** validates the fixed 12-byte three-GLuint workgroup-count header, unaligned decoding, unsigned boundary bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL DispatchComputeIndirect payload contract (C99):** validates the fixed eight-byte signed `GLintptr` offset, unaligned decoding, negative and 64-bit boundary values, ignored descriptor tails, null/truncated input and output clearing.
- **GL TexBuffer payload contract (C99):** validates the fixed 12-byte target/internalformat/buffer record, unaligned decoding, unsigned field boundaries, ignored descriptor tails, null/truncated input and output clearing.
- **GL TexBufferRange payload contract (C99):** validates the packed 28-byte target/internalformat/buffer/offset/size record, unaligned decoding, signed 64-bit range boundaries, unsigned field patterns, ignored descriptor tails, null/truncated input and output clearing.
- **EGL QueueBuffer payload contract (C99):** validates the fixed 12-byte graphic-buffer ID/composer record, unaligned decoding, 64-bit ID and signed 32-bit flag patterns, ignored descriptor tails, null/truncated input and output clearing.
- **EGL DestroyImage payload contract (C99):** validates the fixed 16-byte display/image handle record, unaligned decoding, full-width handle patterns, ignored descriptor tails, null/truncated input and output clearing.
- **EGL DestroySync payload contract (C99):** validates the fixed 16-byte display/sync handle record, unaligned decoding, full-width handle patterns, ignored descriptor tails, null/truncated input and output clearing.
- **EGL DestroyContext payload contract (C99):** validates the fixed 16-byte display/context handle record, unaligned decoding, full-width handle patterns, ignored descriptor tails, null/truncated input and output clearing.
- **EGL DestroySurface payload contract (C99):** validates the fixed 16-byte display/surface handle record, unaligned decoding, full-width handle patterns, ignored descriptor tails, null/truncated input and output clearing.
- **EGL Terminate payload contract (C99):** validates the fixed eight-byte display handle record, unaligned decoding, full-width bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **EGL IamComposer payload contract (C99):** validates the fixed eight-byte surface handle record, unaligned decoding, full-width bit patterns, ignored descriptor tails, null/truncated input and output clearing. The process ID is sourced from call metadata and is not part of the payload.
- **EGL WaitSync payload contract (C99):** validates the fixed 20-byte display/sync/flags record, unaligned decoding, full-width handles, signed flag boundaries, ignored descriptor tails, null/truncated input and output clearing.
- **EGL ClientWaitSync payload contract (C99):** validates the fixed 28-byte display/sync/flags/timeout record, unaligned decoding, full-width handles and timeout values, signed flag boundaries, ignored descriptor tails, null/truncated input and output clearing.
- **EGL GetSyncAttrib payload contract (C99):** validates the fixed 20-byte display/sync/attribute input, packed value/boolean output, unaligned decoding and encoding, signed attribute boundaries, exact result capacity, null/truncated input and output clearing.
- **GL TexImage3D payload contract (C99):** validates the fixed 40-byte ten-field header, unaligned decoding, signed 32-bit field boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL TexImage2D payload contract (C99):** validates the fixed 36-byte nine-field header, unaligned decoding, signed 32-bit field boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL CompressedTexImage2D payload contract (C99):** validates the fixed 28-byte seven-field header, unaligned decoding, signed 32-bit field boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL CompressedTexSubImage2D payload contract (C99):** validates the fixed 32-byte eight-field header, unaligned decoding, signed 32-bit field boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL CompressedTexImage3D payload contract (C99):** validates the fixed 32-byte eight-field header, unaligned decoding, signed 32-bit field boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL CompressedTexSubImage3D payload contract (C99):** validates the fixed 40-byte ten-field header, unaligned decoding, signed 32-bit field boundaries, enum bit patterns, ignored descriptor tails, null/truncated input and output clearing.
- **GL MapBufferRange write payload contract (C99):** validates the fixed 24-byte target/offset/length/access header, unaligned decoding, signed 64-bit values, access-bit preservation, ignored descriptor tails, null/truncated input and output clearing.
- **GL UnmapBuffer payload contract (C99):** validates the fixed 32-bit target header, unaligned decoding, exact sizing, ignored descriptor tails, null/truncated input and output clearing.
- **Direct Express scatter contract (C99):** header/parameter descriptor
  direction, overflow-checked scatter lengths, exact bounded reads/writes
  across multiple segments, empty segments, invalid pointers and
  out-of-range requests.
- **OpenGL capability contract (C99):** desktop/ES version parsing, exact
  ARB-versus-EXT DSA extension matching, independent core/EXT path decisions,
  and fail-closed validation of every EXT DSA entry point used by the renderer.
- **WGL bootstrap capability contract (C99):** rejection of unsupported
  `wglGetProcAddress` sentinel results, exact whitespace-delimited WGL
  extension-token matching, and a table-driven startup policy matrix covering
  unknown/missing required capabilities plus optional context-attrib and
  swap-control fallback decisions.
- **Renderer startup contract (C99):** verifies legal transitions between
  stopped, starting, ready and failed states, including terminal failure,
  rejected late-ready transitions and normal shutdown behavior.
- **Config-payload ownership contract (C99):** verifies independent allocation,
  exact byte copying, source immutability and rejection of invalid inputs.
- **EGL attribute-list contract (C99):** validates bounded EGLint key/value
  lists, terminator placement, truncated or missing terminators, and unaligned
  packed input without reading beyond the supplied byte range.


- **GL string-payload contract (C99):** validates bounded counted C-string
  arrays and length-prefixed shader-source arrays, truncation, output capacities,
  safe shader-translator copies and fixed-capacity NUL-terminated GL strings.
- **GL uniform-payload contract (C99):** validates overflow-safe count-to-byte
  calculations, optional fixed metadata prefixes, negative counts, short buffers,
  multiplication/addition overflow and invalid sizes.
- **GL query/output payload contract (C99):** validates fixed metadata plus variable
  string/log/program-binary output sizing, fixed-size input headers, positive
  signed output lengths, exact and truncated guest capacities, negative and
  zero lengths, and overflow. Coverage includes `glBeginQuery`, `glBeginTransformFeedback`, `glEndQuery`,
  `glMapBufferRange_read`, `glBindVertexArray_special`, `glBindBuffer_origin`, `glBindBufferRange`, `glBindBufferBase`, `glBindTexture`, `glBindRenderbuffer`, `glBindSampler`, `glBindFramebuffer`, `glBindProgramPipeline`, `glBindTransformFeedback`, `glBindAttribLocation`, `glMemoryBarrier`, `glMemoryBarrierByRegion`, `glFramebufferParameteri`, `glSampleMaski`, `glTexStorage2DMultisample`, `glRenderbufferStorageMultisampleEXT`, `glUseProgramStages`, `glActiveShaderProgram`, `glProgramUniform1f`, `glProgramUniform2f`, `glProgramUniform3f`, `glProgramUniform4f`, `glProgramUniform1i`, `glProgramUniform2i`, `glProgramUniform3i`, `glProgramUniform4i`, `glProgramUniform1ui`, `glProgramUniform2ui`, `glProgramUniform3ui`, `glProgramUniform4ui`, `glDiscardFramebufferEXT`, `glTexParameterf`, `glTexParameteri`, `glTexParameterfv`, `glTexParameteriv`, `glTexParameterx`, `glTexEnvf`, `glTexEnvi`, `glTexEnvx`, `glTexEnvxOES`, `glTexEnvxvOES`, `glFogxvOES`, `glLightModelxvOES`, `glLightxvOES`, `glMaterialxvOES`, `glPointParameterxvOES`, `glPointParameterxOES`, `glSampleCoveragexOES`, `glClearDepthfOES`, `glDepthRangefOES`, `glFrustumfOES`, `glOrthofOES`, `glClipPlanexOES`, `glLoadMatrixxOES` and `glMultMatrixxOES`, `glAlphaFuncxOES`, `glClearColorxOES`, `glClearDepthxOES`, `glColor4xOES`, `glDepthRangexOES`, `glFogxOES`, `glFrustumxOES`, `glLightModelxOES`, `glLightxOES`, `glLineWidthxOES`, `glMaterialxOES`, `glMultiTexCoord4xOES`, `glNormal3xOES`, `glOrthoxOES`, `glPointSizexOES`, `glPolygonOffsetxOES`, `glRotatexOES`, `glScalexOES`, `glTranslatexOES`, `glTexGenxOES`, `glTexGenxvOES`, `glShadeModel`, `glValidateProgramPipeline`, `glVertexAttribDivisor_origin`, `glVertexBindingDivisor`, `glDrawArraysIndirect_with_bound`, `glDrawArraysIndirect_without_bound`, `glDrawElementsIndirect_with_bound`, `glDrawElementsIndirect_without_bound`, `glQueryMatrixxOES`, `glGetShaderPrecisionFormat`,
  `glClientWaitSync`, `glWaitSync`, `glShaderBinary`, `glProgramBinary_special`, `glDrawBuffers`, `glDrawArrays_origin`, `glDrawArraysInstanced_origin` and `glDrawElementsInstanced_with_bound`, `glDrawElements_with_bound`, `glDrawElementsInstanced_without_bound`, `glDrawElements_without_bound`, `glDrawRangeElements_without_bound`, `glDrawRangeElements_with_bound` and `glVertexAttribPointer_with_bound`, `glVertexAttribPointer_offset` and `glVertexAttribIPointer_with_bound`, `glVertexAttribIPointer_offset`, `glVertexAttribPointer_without_bound`, `glVertexAttribIPointer_without_bound`, `glVertexAttribFormat`, `glVertexAttribIFormat`, `glVertexAttribBinding` and `glBindVertexBuffer`.

## Build and run on Windows

From the repository root in a Visual Studio developer PowerShell:

```powershell
cmake -S tools/ff-gpu/protocol-contract -B build/ff-gpu-protocol-contract -A x64
cmake --build build/ff-gpu-protocol-contract --config Release
ctest --test-dir build/ff-gpu-protocol-contract -C Release --output-on-failure
```

## Important compatibility limits

The Trinity project documentation says the guest-side implementation is
proprietary and is not part of the public host source release. Consequently,
the protocol tests validate only the imported host's declared expectations.
They do not prove that an Android guest producer writes this exact structure,
uses the same descriptor conventions, or implements the same operation IDs.

The renderer test validates only host-side interface dispatch with a mock
backend. The scatter test exercises the extracted host helper used directly by
the queue packer and GL buffer upload path. The OpenGL capability test covers
version/token interpretation and fallback selection only; it does not query a
physical driver's entry points or prove rendering on a particular GPU. Both CTest targets passed in Windows CI run [47091289912](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47091289912). It does not build the full QEMU renderer, prove physical WGL context creation on a laptop GPU, or implement Vulkan/Direct3D. No guest ABI
compatibility or end-to-end rendering claim follows from these tests.

See [the protocol investigation](../../../docs/ff-gpu-runtime/PROTOCOL_CONTRACT.md)
and [the renderer backend boundary](../../../docs/ff-gpu-runtime/RENDERER_BACKEND.md).

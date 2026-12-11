#ifndef EXPRESS_GPU_GL_QUERY_OUTPUT_H
#define EXPRESS_GPU_GL_QUERY_OUTPUT_H
#include <stddef.h>
#include <stdint.h>
/* Decode the fixed 8-byte glSampleCoveragexOES input record:
 * signed GLclampx value at byte 0, then the GLboolean byte at byte 4.
 * The remaining three bytes in the second 32-bit slot are ignored.
 * Extra descriptor tail bytes are ignored.
 */
int express_gpu_gl_fixed_boolean_header_decode(const void *payload,
    size_t payload_bytes, int32_t *fixed_value, uint8_t *boolean_value);
/* Decode a fixed two-GLuint header used by GL binding and program calls.
 * glActiveShaderProgram uses pipeline then program; descriptor tail bytes
 * are ignored.
 */
int express_gpu_gl_two_uint_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *first, uint32_t *second);
/* Decode the packed 12-byte glProgramUniform1f header: GLuint program,
 * signed GLint location and the raw 32-bit GLfloat value representation.
 * Descriptor tail bytes are ignored.
 */
int express_gpu_gl_program_uniform_1f_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value_bits);
/* Decode the packed 16-byte glProgramUniform2f header: GLuint program,
 * signed GLint location and two raw 32-bit GLfloat value representations.
 * Descriptor tail bytes are ignored.
 */
int express_gpu_gl_program_uniform_2f_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value0_bits, uint32_t *value1_bits);
/* Decode the packed 20-byte glProgramUniform3f header: GLuint program,
 * signed GLint location and three raw 32-bit GLfloat value representations.
 * Descriptor tail bytes are ignored.
 */
int express_gpu_gl_program_uniform_3f_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value0_bits, uint32_t *value1_bits, uint32_t *value2_bits);
/* Decode the packed 24-byte glProgramUniform4f header: GLuint program,
 * signed GLint location and four raw 32-bit GLfloat value representations.
 * Descriptor tail bytes are ignored.
 */
int express_gpu_gl_program_uniform_4f_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value0_bits, uint32_t *value1_bits, uint32_t *value2_bits,
    uint32_t *value3_bits);

/* Decode the packed 24-byte glProgramUniform4ui header: GLuint program,
 * signed GLint location and four unsigned GLuint values. Descriptor tail ignored.
 */
int express_gpu_gl_program_uniform_4ui_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value0, uint32_t *value1, uint32_t *value2, uint32_t *value3);
/* Decode the packed 20-byte glProgramUniform3ui header: GLuint program,
 * signed GLint location and three unsigned GLuint values. Descriptor tail ignored.
 */
int express_gpu_gl_program_uniform_3ui_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value0, uint32_t *value1, uint32_t *value2);
/* Decode the packed 16-byte glProgramUniform2ui header: GLuint program,
 * signed GLint location and two unsigned GLuint values. Descriptor tail ignored.
 */
int express_gpu_gl_program_uniform_2ui_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value0, uint32_t *value1);
/* Decode the packed 12-byte glProgramUniform1ui header: GLuint program,
 * signed GLint location and unsigned GLuint value. Descriptor tail ignored.
 */
int express_gpu_gl_program_uniform_1ui_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    uint32_t *value);
/* Decode the packed 12-byte glProgramUniform1i header: GLuint program,
 * signed GLint location and signed GLint value. Descriptor tail bytes ignored.
 */
int express_gpu_gl_program_uniform_1i_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    int32_t *value);
/* Decode the packed 16-byte glProgramUniform2i header: GLuint program,
 * signed GLint location and two signed GLint values. Descriptor tail ignored.
 */
int express_gpu_gl_program_uniform_2i_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    int32_t *value0, int32_t *value1);
/* Decode the packed 20-byte glProgramUniform3i header: GLuint program,
 * signed GLint location and three signed GLint values. Descriptor tail ignored.
 */
int express_gpu_gl_program_uniform_3i_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    int32_t *value0, int32_t *value1, int32_t *value2);
/* Decode the packed 24-byte glProgramUniform4i header: GLuint program,
 * signed GLint location and four signed GLint values. Descriptor tail ignored.
 */
int express_gpu_gl_program_uniform_4i_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *location,
    int32_t *value0, int32_t *value1, int32_t *value2, int32_t *value3);
/* Decode the fixed 8-byte glBindFramebuffer header:
 * GLenum target followed by GLuint guest framebuffer name. Descriptor tail
 * bytes are ignored.
 */
int express_gpu_gl_bind_framebuffer_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *target, uint32_t *framebuffer);
/* Decode the fixed 8-byte glBindSampler header:
 * GLuint texture unit followed by GLuint guest sampler name. Descriptor tail
 * bytes are ignored.
 */
int express_gpu_gl_bind_sampler_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *unit, uint32_t *sampler);
/* Decode the fixed 8-byte glBindRenderbuffer header:
 * GLenum target followed by GLuint guest renderbuffer name. Descriptor tail
 * bytes are ignored.
 */
int express_gpu_gl_bind_renderbuffer_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *target, uint32_t *renderbuffer);
/* Decode the fixed 8-byte glBindTexture header:
 * GLenum target followed by GLuint guest texture name. Descriptor tail bytes
 * are ignored.
 */
int express_gpu_gl_bind_texture_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *target, uint32_t *texture);
/* Decode the fixed three-uint32 header used by glUseProgramStages:
 * GLuint pipeline, GLbitfield stages and GLuint program. Also shared by
 * other fixed three-word GL records. Descriptor tail bytes are ignored.
 */
int express_gpu_gl_three_uint_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *first, uint32_t *second, uint32_t *third);
/* Decode the packed 20-byte glRenderbufferStorageMultisampleEXT header:
 * GLenum target, signed GLsizei samples, GLenum internalformat,
 * signed GLsizei width and height. Descriptor tail bytes are ignored.
 */
int express_gpu_gl_renderbuffer_storage_multisample_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *samples, uint32_t *internalformat, int32_t *width,
    int32_t *height);
/* Decode the packed 21-byte glTexStorage2DMultisample header:
 * GLenum target, signed GLsizei samples, GLenum internalformat,
 * signed GLsizei width, signed GLsizei height and one GLboolean byte.
 * Fields are tightly packed with no padding; descriptor tail bytes are ignored.
 */
int express_gpu_gl_tex_storage_2d_multisample_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *samples, uint32_t *internalformat, int32_t *width,
    int32_t *height, uint8_t *fixedsamplelocations);
/* Decode the glDiscardFramebufferEXT prefix and counted GLenum array.
 * Positive counts require a complete bounded array and sufficient output
 * capacity. Negative GLsizei values are preserved without reading an array,
 * allowing the caller to pass them to GL for normal error handling.
 */
int express_gpu_gl_discard_framebuffer_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *num_attachments, uint32_t *attachments,
    size_t attachment_capacity);
/* Decode a fixed single-GLuint input header; descriptor tail is ignored. */
int express_gpu_gl_uint_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *value);
/* Decode the packed 20-byte glBindVertexBuffer record:
 * GLuint binding index, GLuint guest buffer ID, signed 64-bit GLintptr offset,
 * and signed 32-bit GLsizei stride. Descriptor tail bytes are ignored.
 */
/* Decode the packed 28-byte glBindBufferRange record:
 * GLenum target, GLuint index, GLuint guest buffer ID, signed 64-bit
 * GLintptr offset and signed 64-bit GLsizeiptr size. Descriptor tail bytes
 * are ignored.
 */
int express_gpu_gl_bind_buffer_range_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *target, uint32_t *index, uint32_t *buffer,
    int64_t *offset, int64_t *size);
int express_gpu_gl_bind_vertex_buffer_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *bindingindex, uint32_t *buffer,
    int64_t *offset, int32_t *stride);
/* Validate a fixed result header plus a guest-requested variable output area.
 * Reject negative capacities, addition overflow, and buffers too short for the
 * complete result. required_bytes is cleared on failure when provided.
 */
int express_gpu_gl_query_output_bytes(int32_t variable_bytes, size_t fixed_bytes,
    size_t available_bytes, size_t *required_bytes);
/* Validate a positive signed GL byte length against a guest destination. */
int express_gpu_gl_signed_output_bytes(int64_t requested_bytes,
    size_t available_bytes, size_t *required_bytes);

/* Decode the fixed glDrawArrays input header: GLenum mode, GLint first,
 * and GLsizei count. Signed first/count values are preserved for GL validation.
 */
int express_gpu_gl_draw_arrays_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *mode, int32_t *first, int32_t *count);

/* Decode the fixed glDrawArraysInstanced header with an additional GLsizei
 * instance count. Signed values are preserved without host-side policy changes.
 */
int express_gpu_gl_draw_arrays_instanced_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *mode, int32_t *first, int32_t *count,
    int32_t *instance_count);

/* Decode the existing bound glDrawElementsInstanced header:
 * GLenum mode, GLsizei count, GLenum type, 64-bit GLsizeiptr indices,
 * then GLsizei instance count. Signed values and the 64-bit index offset are
 * preserved; descriptor tail bytes are ignored.
 */
int express_gpu_gl_draw_elements_instanced_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type, int64_t *indices,
    int32_t *instance_count);

/* Validate glDrawBuffers' counted input layout: signed GLsizei count
 * followed by exactly count 32-bit GLenum values. Trailing descriptor bytes
 * are ignored; offsets are relative to payload.
 */
int express_gpu_gl_draw_buffers_payload_layout(const void *payload,
    size_t payload_bytes, int32_t *buffer_count, size_t *buffers_offset,
    size_t *required_bytes);

/* Validate the glProgramBinary_special input layout:
 * GLuint program, GLenum binaryFormat, GLsizei length, then exactly length
 * binary bytes. Output offsets are relative to payload; descriptor tail bytes
 * are not included in required_bytes.
 */
int express_gpu_gl_program_binary_payload_layout(const void *payload,
    size_t payload_bytes, uint32_t *program, uint32_t *binary_format,
    int32_t *binary_length, size_t *binary_offset, size_t *required_bytes);

/* Validate and decode the existing glShaderBinary input layout:
 * GLsizei count, GLenum binaryFormat, GLsizei length, count GLuint shader
 * handles, then exactly length binary bytes. Output offsets are relative to
 * payload; unused trailing descriptor capacity is ignored.
 */
int express_gpu_gl_shader_binary_payload_layout(const void *payload,
    size_t payload_bytes, int32_t *shader_count, uint32_t *binary_format,
    int32_t *binary_length, size_t *shader_ids_offset, size_t *binary_offset,
    size_t *required_bytes);

/* Decode the fixed host-side Express sync wait header: uint64 handle,
 * uint32 flags, uint64 timeout. Extra descriptor tail bytes are ignored.
 */
int express_gpu_gl_sync_wait_header_decode(const void *payload,
    size_t payload_bytes, uint64_t *sync_handle, uint32_t *flags,
    uint64_t *timeout);

/* Exact glQueryMatrixxOES output: 16 GLfixed mantissas, 16 GLint exponents,
 * followed by one GLbitfield result. These are 33 32-bit values.
 */
int express_gpu_gl_query_matrix_output_bytes(size_t element_size,
    size_t available_bytes, size_t *required_bytes);

/* Exact glGetShaderPrecisionFormat output: two GLint range values followed
 * by one GLint precision value.
 */
int express_gpu_gl_shader_precision_output_bytes(size_t element_size,
    size_t available_bytes, size_t *required_bytes);




/* Decode the existing bound glDrawElements header:
 * GLenum mode, GLsizei count, GLenum type, then 64-bit GLsizeiptr indices.
 * The signed count and complete index offset are preserved.
 */
int express_gpu_gl_draw_elements_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type, int64_t *indices);


/* Decode the fixed header for glDrawElementsInstanced without a bound element
 * buffer: GLenum mode, GLsizei count, GLenum type, GLsizei instance count.
 * The separate index payload remains in its original second parameter.
 */
int express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type, int32_t *instance_count);

/* Decode the fixed glDrawElements header without a bound element buffer:
 * GLenum mode, GLsizei count, GLenum type. The separate index payload remains
 * in its original second parameter; signed count is preserved.
 */
int express_gpu_gl_draw_elements_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type);

/* Decode the fixed glDrawRangeElements header without a bound element buffer:
 * GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type.
 * The separate index payload remains in the second parameter; signed count is
 * preserved and unused descriptor tail bytes are ignored.
 */
int express_gpu_gl_draw_range_elements_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    uint32_t *start, uint32_t *end, int32_t *count, uint32_t *type);

/* Decode the fixed bound glDrawRangeElements header:
 * GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, then the
 * complete 64-bit GLsizeiptr indices offset. Signed count and offset bits are
 * preserved; unused descriptor tail bytes are ignored.
 */
int express_gpu_gl_draw_range_elements_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    uint32_t *start, uint32_t *end, int32_t *count, uint32_t *type,
    int64_t *indices);

/* Decode the 28-byte glVertexAttribPointer-with-bound header:
 * GLuint index, GLint size, GLenum type, GLboolean normalized in a four-byte
 * slot, GLsizei stride and 64-bit GLintptr pointer offset. The three padding
 * bytes after normalized are ignored; signed fields and offset are preserved.
 */
int express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, uint8_t *normalized, int32_t *stride,
    int64_t *pointer);


/* Decode the 32-byte glVertexAttribPointer offset header:
 * GLuint index, GLuint size, GLenum type, GLboolean normalized in a four-byte
 * slot, GLsizei stride, parent-buffer index and 64-bit GLintptr offset.
 * The three padding bytes after normalized are ignored.
 */
int express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    uint32_t *size, uint32_t *type, uint8_t *normalized, int32_t *stride,
    uint32_t *index_father, int64_t *offset);



/* Decode the 24-byte glVertexAttribIPointer-with-bound header:
 * GLuint index, signed GLint size, GLenum type, signed GLsizei stride and
 * the complete 64-bit GLintptr pointer offset. Unused descriptor tail bytes
 * are ignored.
 */
int express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, int32_t *stride, int64_t *pointer);


/* Decode the 28-byte glVertexAttribIPointer offset header:
 * GLuint index, signed GLint size, GLenum type, signed GLsizei stride,
 * parent-buffer index and the full 64-bit GLintptr offset. Unused descriptor
 * tail bytes are ignored.
 */
int express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, int32_t *stride,
    uint32_t *index_father, int64_t *offset);


/* Decode the 28-byte glVertexAttribPointer-without-bound header:
 * GLuint index, signed GLint size, GLenum type, GLboolean normalized in a
 * four-byte slot, signed GLsizei stride, GLuint data offset and data length.
 * The separate vertex-data payload stays in the original second parameter.
 */
int express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, uint8_t *normalized, int32_t *stride,
    uint32_t *data_offset, uint32_t *data_length);


/* Decode the 24-byte glVertexAttribIPointer-without-bound header:
 * GLuint index, signed GLint size, GLenum type, signed GLsizei stride,
 * GLuint data offset and unsigned GLuint data length. The separate vertex
 * data payload remains in the original second parameter.
 */
int express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, int32_t *stride,
    uint32_t *data_offset, uint32_t *data_length);


/* Decode the packed 17-byte glVertexAttribFormat header:
 * GLuint attribindex, signed GLint size, GLenum type, one GLboolean
 * normalized byte, then GLuint relativeoffset with no padding.
 */
int express_gpu_gl_vertex_attrib_format_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *attribindex,
    int32_t *size, uint32_t *type, uint8_t *normalized,
    uint32_t *relativeoffset);

/* Decode the 16-byte glVertexAttribIFormat header:
 * GLuint attribindex, signed GLint size, GLenum type and GLuint relativeoffset.
 */
int express_gpu_gl_vertex_attrib_iformat_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *attribindex,
    int32_t *size, uint32_t *type, uint32_t *relativeoffset);

/* Validate two packed GLenum fields and a typed pname-sized value array.
 * The first enum is operation-specific (target, coord, light, face, etc.).
 */
int express_gpu_gl_enum_enum_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    uint32_t *first_enum, uint32_t *pname, size_t *values_offset,
    size_t *required_bytes);

/* Backward-compatible texture-parameter decoder name. */
int express_gpu_gl_texture_parameter_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    uint32_t *target, uint32_t *pname, size_t *values_offset,
    size_t *required_bytes);

/* Resolve glTexGenxvOES value count: mode is one fixed value, object/eye
 * planes are four; unknown pnames retain the one-value GL-error fallback.
 */
int express_gpu_gl_tex_gen_value_count(uint32_t pname, size_t *value_count);

/* Validate a packed GLenum prefix followed by a fixed-width GLfixed vector.
 * The payload may be unaligned; descriptor tail bytes are ignored. The
 * returned values_offset points to the first fixed-point element.
 */
int express_gpu_gl_enum_fixed_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t value_count, uint32_t *enum_value,
    size_t *values_offset, size_t *required_bytes);

/* Validate a packed GLenum pname followed by a fixed-size value array.
 * The payload may be unaligned; pname is copied with memcpy and the checked
 * value extent excludes any unused descriptor tail.
 */
int express_gpu_gl_enum_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    uint32_t *pname, size_t *values_offset, size_t *required_bytes);

/* Validate an unprefixed fixed-width vector. The payload may be unaligned;
 * only the required bytes are included, and unused descriptor tail bytes
 * are ignored. Current callers use this for sixteen-element GLfixed matrices.
 */
int express_gpu_gl_fixed_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    size_t *required_bytes);

#endif /* EXPRESS_GPU_GL_QUERY_OUTPUT_H */

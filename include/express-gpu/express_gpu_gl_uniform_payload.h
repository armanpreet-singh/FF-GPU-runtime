#ifndef EXPRESS_GPU_GL_UNIFORM_PAYLOAD_H
#define EXPRESS_GPU_GL_UNIFORM_PAYLOAD_H
#include <stddef.h>
#include <stdint.h>
int express_gpu_gl_counted_array_bytes(int32_t count, size_t element_size,
    size_t available_bytes, size_t *required_bytes);
/* First-stage sizing reads only the fixed 12-byte header, validates
 * components in the range 1 through 4, rejects negative counts and computes
 * the exact required payload length with checked size arithmetic.
 */
int express_gpu_gl_program_uniform_fv_payload_required_bytes(
    const void *header, size_t header_bytes, size_t components,
    size_t *required_bytes);
/* Validate the complete available record, ignoring descriptor tail bytes. */
int express_gpu_gl_program_uniform_fv_payload_layout(const void *payload,
    size_t payload_bytes, size_t components, uint32_t *program,
    int32_t *location, int32_t *count, size_t *required_bytes);
/* Matrix records use a 16-byte header. The transpose flag occupies the
 * first byte of its four-byte protocol slot, followed by count * components
 * tightly packed 32-bit GLfloat values.
 */
int express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
    const void *header, size_t header_bytes, size_t components,
    size_t *required_bytes);
int express_gpu_gl_program_uniform_matrix_fv_payload_layout(
    const void *payload, size_t payload_bytes, size_t components,
    uint32_t *program, int32_t *location, int32_t *count,
    uint8_t *transpose, size_t *required_bytes);
int express_gpu_gl_counted_array_bytes_with_prefix(int32_t count,
    size_t element_size, size_t prefix_bytes, size_t available_bytes,
    size_t *required_bytes);
int express_gpu_gl_uniform_component_count(uint32_t uniform_type,
    size_t *component_count);
int express_gpu_gl_buffer_parameter_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes);
int express_gpu_gl_vertex_attrib_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes);
#endif /* EXPRESS_GPU_GL_UNIFORM_PAYLOAD_H */

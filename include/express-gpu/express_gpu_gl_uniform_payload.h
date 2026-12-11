#ifndef EXPRESS_GPU_GL_UNIFORM_PAYLOAD_H
#define EXPRESS_GPU_GL_UNIFORM_PAYLOAD_H
#include <stddef.h>
#include <stdint.h>
int express_gpu_gl_counted_array_bytes(int32_t count, size_t element_size,
    size_t available_bytes, size_t *required_bytes);
/* Validate an unprefixed program-uniform float-vector record:
 * GLuint program, GLint location, GLsizei count, then count * components
 * raw 32-bit GLfloat values. Only the fixed 12-byte header is read here.
 * Descriptor tail capacity is ignored; required_bytes reports the exact
 * meaningful payload length. Components must be in the range 1 through 4.
 */
/* Decode the fixed header and compute its required size without reading
 * beyond the 12-byte header. Full payload availability is checked separately.
 */
int express_gpu_gl_program_uniform_fv_payload_required_bytes(
    const void *header, size_t header_bytes, size_t components,
    size_t *required_bytes);
int express_gpu_gl_program_uniform_fv_payload_layout(const void *payload,
    size_t payload_bytes, size_t components, uint32_t *program,
    int32_t *location, int32_t *count, size_t *required_bytes);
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

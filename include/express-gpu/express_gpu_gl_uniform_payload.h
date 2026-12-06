#ifndef EXPRESS_GPU_GL_UNIFORM_PAYLOAD_H
#define EXPRESS_GPU_GL_UNIFORM_PAYLOAD_H
#include <stddef.h>
#include <stdint.h>
int express_gpu_gl_counted_array_bytes(int32_t count, size_t element_size,
    size_t available_bytes, size_t *required_bytes);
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

#ifndef EXPRESS_GPU_GL_FIXED_QUERY_H
#define EXPRESS_GPU_GL_FIXED_QUERY_H
#include <stddef.h>
#include <stdint.h>
int express_gpu_gl_fixed_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes);
int express_gpu_gl_fixed_light_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes);
int express_gpu_gl_fixed_material_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes);
int express_gpu_gl_fixed_texgen_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes);
#endif /* EXPRESS_GPU_GL_FIXED_QUERY_H */

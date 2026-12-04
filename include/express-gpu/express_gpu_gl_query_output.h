#ifndef EXPRESS_GPU_GL_QUERY_OUTPUT_H
#define EXPRESS_GPU_GL_QUERY_OUTPUT_H
#include <stddef.h>
#include <stdint.h>
/* Validate a fixed result header plus a guest-requested variable output area.
 * Reject negative capacities, addition overflow, and buffers too short for the
 * complete result. required_bytes is cleared on failure when provided.
 */
int express_gpu_gl_query_output_bytes(int32_t variable_bytes, size_t fixed_bytes,
    size_t available_bytes, size_t *required_bytes);
#endif /* EXPRESS_GPU_GL_QUERY_OUTPUT_H */

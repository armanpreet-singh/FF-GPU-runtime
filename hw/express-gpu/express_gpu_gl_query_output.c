#include "express-gpu/express_gpu_gl_query_output.h"
#include <stdint.h>
int express_gpu_gl_query_output_bytes(int32_t variable_bytes, size_t fixed_bytes,
    size_t available_bytes, size_t *required_bytes)
{
    size_t variable_size;
    size_t total;
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (variable_bytes < 0) return 0;
    variable_size = (size_t)variable_bytes;
    if (variable_size > SIZE_MAX - fixed_bytes) return 0;
    total = fixed_bytes + variable_size;
    if (total > available_bytes) return 0;
    *required_bytes = total;
    return 1;
}

#include "express-gpu/express_gpu_gl_uniform_payload.h"

int express_gpu_gl_counted_array_bytes(
    int32_t count, size_t element_size, size_t available_bytes,
    size_t *required_bytes)
{
    size_t bytes;
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (count < 0 || element_size == 0 ||
        (size_t)count > (size_t)-1 / element_size) return 0;
    bytes = (size_t)count * element_size;
    if (bytes > available_bytes) return 0;
    *required_bytes = bytes;
    return 1;
}

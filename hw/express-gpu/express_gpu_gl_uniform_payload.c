#include "express-gpu/express_gpu_gl_uniform_payload.h"

int express_gpu_gl_counted_array_bytes_with_prefix(
    int32_t count, size_t element_size, size_t prefix_bytes,
    size_t available_bytes, size_t *required_bytes)
{
    size_t max_size = (size_t)-1;
    size_t array_bytes;
    size_t total_bytes;

    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (count < 0 || element_size == 0 ||
        (size_t)count > (max_size - prefix_bytes) / element_size) return 0;

    array_bytes = (size_t)count * element_size;
    total_bytes = prefix_bytes + array_bytes;
    if (total_bytes > available_bytes) return 0;

    *required_bytes = total_bytes;
    return 1;
}

int express_gpu_gl_counted_array_bytes(
    int32_t count, size_t element_size, size_t available_bytes,
    size_t *required_bytes)
{
    return express_gpu_gl_counted_array_bytes_with_prefix(count, element_size,
        0, available_bytes, required_bytes);
}

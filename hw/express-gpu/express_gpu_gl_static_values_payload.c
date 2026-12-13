#include "express-gpu/express_gpu_gl_static_values_payload.h"

#include <stdint.h>

#define EXPRESS_GPU_GL_STATIC_VALUES_EXTRA_BYTES ((size_t)512u * 100u + 400u)

int express_gpu_gl_static_values_payload_size(size_t static_values_size,
    size_t *payload_bytes)
{
    if (payload_bytes == NULL) return 0;
    *payload_bytes = 0;
    if (static_values_size == 0 ||
        static_values_size > SIZE_MAX - EXPRESS_GPU_GL_STATIC_VALUES_EXTRA_BYTES) {
        return 0;
    }
    *payload_bytes = static_values_size +
        EXPRESS_GPU_GL_STATIC_VALUES_EXTRA_BYTES;
    return 1;
}

int express_gpu_gl_static_values_copy_size(size_t guest_data_len,
    size_t payload_bytes, size_t *copy_bytes)
{
    if (copy_bytes == NULL) return 0;
    *copy_bytes = 0;
    if (guest_data_len == 0 || payload_bytes == 0) return 0;
    *copy_bytes = guest_data_len < payload_bytes ? guest_data_len : payload_bytes;
    return *copy_bytes != 0;
}

#include "express-gpu/express_gpu_gl_printf_payload.h"

#include <string.h>

int express_gpu_gl_printf_payload_layout(
    const void *payload,
    size_t payload_bytes,
    int32_t *buf_len)
{
    int32_t decoded_buf_len = 0;

    if (buf_len != NULL) *buf_len = 0;

    if (payload == NULL || buf_len == NULL ||
        payload_bytes < EXPRESS_GPU_GL_PRINTF_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_buf_len, payload, sizeof(decoded_buf_len));
    *buf_len = decoded_buf_len;
    return 1;
}

int express_gpu_gl_printf_output_length_valid(
    int32_t buf_len,
    size_t output_capacity)
{
    return buf_len > 0 && (size_t)buf_len <= output_capacity;
}

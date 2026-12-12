#ifndef EXPRESS_GPU_GL_PRINTF_PAYLOAD_H
#define EXPRESS_GPU_GL_PRINTF_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_PRINTF_PAYLOAD_BYTES (sizeof(int32_t))

/* Decode the host-observed glPrintf header containing one signed GLint. */
int express_gpu_gl_printf_payload_layout(
    const void *payload,
    size_t payload_bytes,
    int32_t *buf_len);

/*
 * glPrintf copies buf_len bytes from the independent guest string parameter.
 * Reject empty/negative lengths and reads larger than the guest allocation.
 */
int express_gpu_gl_printf_output_length_valid(
    int32_t buf_len,
    size_t output_capacity);

#endif /* EXPRESS_GPU_GL_PRINTF_PAYLOAD_H */

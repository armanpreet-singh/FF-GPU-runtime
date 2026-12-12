#ifndef EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_H
#define EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_BYTES \
    (2u * sizeof(uint64_t) + 5u * sizeof(int32_t))

/*
 * Decode the host-observed glGraphicBufferData header:
 * 64-bit EGLContext token, 64-bit graphic-buffer ID, then five signed
 * 32-bit values: width, height, buf_len, row_byte_len and stride.
 */
int express_gpu_gl_graphic_buffer_data_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint64_t *context_token,
    uint64_t *graphic_buffer_id,
    int32_t *width,
    int32_t *height,
    int32_t *buffer_length,
    int32_t *row_byte_length,
    int32_t *stride);

/*
 * Validate the legacy helper's row-pitch arithmetic without signed overflow.
 * mapped_bytes is the host GL buffer size; source_bytes is the final byte
 * offset read from guest memory, including padded source-row gaps.
 */
int express_gpu_gl_graphic_buffer_data_sizes(
    int32_t width,
    int32_t height,
    int32_t buffer_length,
    int32_t row_byte_length,
    int32_t stride,
    size_t guest_capacity,
    size_t *mapped_bytes,
    size_t *source_bytes);

#endif /* EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_H */

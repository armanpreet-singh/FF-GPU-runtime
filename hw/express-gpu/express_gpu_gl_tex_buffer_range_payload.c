#include "express-gpu/express_gpu_gl_tex_buffer_range_payload.h"

#include <string.h>

int express_gpu_gl_tex_buffer_range_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    uint32_t *internalformat,
    uint32_t *buffer,
    int64_t *offset,
    int64_t *size)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    uint32_t decoded_internalformat = 0;
    uint32_t decoded_buffer = 0;
    int64_t decoded_offset = 0;
    int64_t decoded_size = 0;

    if (target != NULL) *target = 0;
    if (internalformat != NULL) *internalformat = 0;
    if (buffer != NULL) *buffer = 0;
    if (offset != NULL) *offset = 0;
    if (size != NULL) *size = 0;

    if (payload == NULL || target == NULL || internalformat == NULL ||
        buffer == NULL || offset == NULL || size == NULL ||
        payload_bytes < EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes, sizeof(decoded_target));
    memcpy(&decoded_internalformat, bytes + 4u,
        sizeof(decoded_internalformat));
    memcpy(&decoded_buffer, bytes + 8u, sizeof(decoded_buffer));
    memcpy(&decoded_offset, bytes + 12u, sizeof(decoded_offset));
    memcpy(&decoded_size, bytes + 20u, sizeof(decoded_size));

    *target = decoded_target;
    *internalformat = decoded_internalformat;
    *buffer = decoded_buffer;
    *offset = decoded_offset;
    *size = decoded_size;
    return 1;
}

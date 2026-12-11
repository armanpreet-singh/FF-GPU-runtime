#include "express-gpu/express_gpu_gl_flush_mapped_range_payload.h"

#include <string.h>

int express_gpu_gl_flush_mapped_range_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *offset,
    int64_t *length)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int64_t decoded_offset = 0;
    int64_t decoded_length = 0;

    if (target != NULL) *target = 0;
    if (offset != NULL) *offset = 0;
    if (length != NULL) *length = 0;

    if (payload == NULL || target == NULL || offset == NULL ||
        length == NULL ||
        payload_bytes < EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes, sizeof(decoded_target));
    memcpy(&decoded_offset, bytes + sizeof(decoded_target),
        sizeof(decoded_offset));
    memcpy(&decoded_length, bytes + sizeof(decoded_target) +
        sizeof(decoded_offset), sizeof(decoded_length));

    *target = decoded_target;
    *offset = decoded_offset;
    *length = decoded_length;
    return 1;
}

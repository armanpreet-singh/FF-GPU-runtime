#include "express-gpu/express_gpu_gl_map_buffer_range_payload.h"

#include <string.h>

int express_gpu_gl_map_buffer_range_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *offset,
    int64_t *length,
    uint32_t *access)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int64_t decoded_offset = 0;
    int64_t decoded_length = 0;
    uint32_t decoded_access = 0;

    if (target != NULL) *target = 0;
    if (offset != NULL) *offset = 0;
    if (length != NULL) *length = 0;
    if (access != NULL) *access = 0;

    if (payload == NULL || target == NULL || offset == NULL ||
        length == NULL || access == NULL ||
        payload_bytes < EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes, sizeof(decoded_target));
    memcpy(&decoded_offset, bytes + sizeof(decoded_target),
        sizeof(decoded_offset));
    memcpy(&decoded_length, bytes + sizeof(decoded_target) +
        sizeof(decoded_offset), sizeof(decoded_length));
    memcpy(&decoded_access, bytes + sizeof(decoded_target) +
        sizeof(decoded_offset) + sizeof(decoded_length),
        sizeof(decoded_access));

    *target = decoded_target;
    *offset = decoded_offset;
    *length = decoded_length;
    *access = decoded_access;
    return 1;
}

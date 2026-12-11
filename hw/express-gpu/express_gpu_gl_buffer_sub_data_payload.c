#include "express-gpu/express_gpu_gl_buffer_sub_data_payload.h"

#include <string.h>

int express_gpu_gl_buffer_sub_data_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *offset,
    int64_t *size)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int64_t decoded_offset = 0;
    int64_t decoded_size = 0;

    if (target != NULL) *target = 0;
    if (offset != NULL) *offset = 0;
    if (size != NULL) *size = 0;

    if (payload == NULL || target == NULL || offset == NULL || size == NULL ||
        payload_bytes < EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes, sizeof(decoded_target));
    memcpy(&decoded_offset, bytes + sizeof(decoded_target),
        sizeof(decoded_offset));
    memcpy(&decoded_size, bytes + sizeof(decoded_target) +
        sizeof(decoded_offset), sizeof(decoded_size));

    *target = decoded_target;
    *offset = decoded_offset;
    *size = decoded_size;
    return 1;
}

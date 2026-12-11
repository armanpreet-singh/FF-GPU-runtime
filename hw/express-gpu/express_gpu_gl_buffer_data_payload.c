#include "express-gpu/express_gpu_gl_buffer_data_payload.h"

#include <string.h>

int express_gpu_gl_buffer_data_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *size,
    uint32_t *usage)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int64_t decoded_size = 0;
    uint32_t decoded_usage = 0;

    if (target != NULL) *target = 0;
    if (size != NULL) *size = 0;
    if (usage != NULL) *usage = 0;

    if (payload == NULL || target == NULL || size == NULL || usage == NULL ||
        payload_bytes < EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes, sizeof(decoded_target));
    memcpy(&decoded_size, bytes + sizeof(decoded_target),
        sizeof(decoded_size));
    memcpy(&decoded_usage, bytes + sizeof(decoded_target) +
        sizeof(decoded_size), sizeof(decoded_usage));

    *target = decoded_target;
    *size = decoded_size;
    *usage = decoded_usage;
    return 1;
}

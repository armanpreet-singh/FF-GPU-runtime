#include "express-gpu/express_gpu_gl_unmap_buffer_payload.h"

#include <string.h>

int express_gpu_gl_unmap_buffer_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target)
{
    uint32_t decoded_target = 0;

    if (target != NULL) {
        *target = 0;
    }

    if (payload == NULL || target == NULL ||
        payload_bytes < EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, payload, sizeof(decoded_target));
    *target = decoded_target;
    return 1;
}

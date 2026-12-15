#include "express-gpu/express_gpu_gl_dispatch_compute_indirect_payload.h"

#include <string.h>

int express_gpu_gl_dispatch_compute_indirect_payload_decode(
    const void *payload,
    size_t payload_bytes,
    int64_t *indirect_offset)
{
    int64_t decoded_offset = 0;

    if (indirect_offset != NULL) {
        *indirect_offset = 0;
    }

    if (payload == NULL || indirect_offset == NULL ||
        payload_bytes < EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_offset, payload, sizeof(decoded_offset));
    *indirect_offset = decoded_offset;
    return 1;
}

#include "express-gpu/express_gpu_gl_tex_buffer_payload.h"

#include <string.h>

int express_gpu_gl_tex_buffer_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    uint32_t *internalformat,
    uint32_t *buffer)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    uint32_t decoded_internalformat = 0;
    uint32_t decoded_buffer = 0;

    if (target != NULL) *target = 0;
    if (internalformat != NULL) *internalformat = 0;
    if (buffer != NULL) *buffer = 0;

    if (payload == NULL || target == NULL || internalformat == NULL ||
        buffer == NULL ||
        payload_bytes < EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes, sizeof(decoded_target));
    memcpy(&decoded_internalformat, bytes + sizeof(decoded_target),
        sizeof(decoded_internalformat));
    memcpy(&decoded_buffer,
        bytes + sizeof(decoded_target) + sizeof(decoded_internalformat),
        sizeof(decoded_buffer));

    *target = decoded_target;
    *internalformat = decoded_internalformat;
    *buffer = decoded_buffer;
    return 1;
}

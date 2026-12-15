#include "express-gpu/express_gpu_egl_queue_buffer_payload.h"

#include <string.h>

int express_gpu_egl_queue_buffer_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *gbuffer_id,
    int32_t *is_composer)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint64_t decoded_gbuffer_id = 0;
    int32_t decoded_is_composer = 0;

    if (gbuffer_id != NULL) *gbuffer_id = 0;
    if (is_composer != NULL) *is_composer = 0;

    if (payload == NULL || gbuffer_id == NULL || is_composer == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_gbuffer_id, bytes, sizeof(decoded_gbuffer_id));
    memcpy(&decoded_is_composer, bytes + 8u, sizeof(decoded_is_composer));

    *gbuffer_id = decoded_gbuffer_id;
    *is_composer = decoded_is_composer;
    return 1;
}

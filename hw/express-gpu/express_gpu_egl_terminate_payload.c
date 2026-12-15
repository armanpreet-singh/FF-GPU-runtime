#include "express-gpu/express_gpu_egl_terminate_payload.h"

#include <string.h>

int express_gpu_egl_terminate_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle)
{
    uint64_t decoded_display_handle = 0;

    if (display_handle != NULL) *display_handle = 0;

    if (payload == NULL || display_handle == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_display_handle, payload, sizeof(decoded_display_handle));
    *display_handle = decoded_display_handle;
    return 1;
}

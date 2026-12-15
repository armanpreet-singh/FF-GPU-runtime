#include "express-gpu/express_gpu_egl_iam_composer_payload.h"

#include <string.h>

int express_gpu_egl_iam_composer_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *surface_handle)
{
    uint64_t decoded_surface_handle = 0;

    if (surface_handle != NULL) *surface_handle = 0;

    if (payload == NULL || surface_handle == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_surface_handle, payload, sizeof(decoded_surface_handle));
    *surface_handle = decoded_surface_handle;
    return 1;
}

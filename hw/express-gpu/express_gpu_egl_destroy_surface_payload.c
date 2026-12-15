#include "express-gpu/express_gpu_egl_destroy_surface_payload.h"

#include <string.h>

int express_gpu_egl_destroy_surface_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *surface_handle)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint64_t decoded_display_handle = 0;
    uint64_t decoded_surface_handle = 0;

    if (display_handle != NULL) *display_handle = 0;
    if (surface_handle != NULL) *surface_handle = 0;

    if (payload == NULL || display_handle == NULL || surface_handle == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_DESTROY_SURFACE_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_display_handle, bytes, sizeof(decoded_display_handle));
    memcpy(&decoded_surface_handle, bytes + 8u, sizeof(decoded_surface_handle));

    *display_handle = decoded_display_handle;
    *surface_handle = decoded_surface_handle;
    return 1;
}

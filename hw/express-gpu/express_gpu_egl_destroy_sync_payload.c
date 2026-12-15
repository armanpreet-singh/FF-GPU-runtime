#include "express-gpu/express_gpu_egl_destroy_sync_payload.h"

#include <string.h>

int express_gpu_egl_destroy_sync_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *sync_handle)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint64_t decoded_display_handle = 0;
    uint64_t decoded_sync_handle = 0;

    if (display_handle != NULL) *display_handle = 0;
    if (sync_handle != NULL) *sync_handle = 0;

    if (payload == NULL || display_handle == NULL || sync_handle == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_display_handle, bytes, sizeof(decoded_display_handle));
    memcpy(&decoded_sync_handle, bytes + 8u, sizeof(decoded_sync_handle));

    *display_handle = decoded_display_handle;
    *sync_handle = decoded_sync_handle;
    return 1;
}

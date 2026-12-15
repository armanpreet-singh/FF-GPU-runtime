#include "express-gpu/express_gpu_egl_client_wait_sync_payload.h"

#include <string.h>

int express_gpu_egl_client_wait_sync_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *sync_handle,
    int32_t *flags,
    uint64_t *timeout_ns)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint64_t decoded_display_handle = 0;
    uint64_t decoded_sync_handle = 0;
    int32_t decoded_flags = 0;
    uint64_t decoded_timeout_ns = 0;

    if (display_handle != NULL) *display_handle = 0;
    if (sync_handle != NULL) *sync_handle = 0;
    if (flags != NULL) *flags = 0;
    if (timeout_ns != NULL) *timeout_ns = 0;

    if (payload == NULL || display_handle == NULL || sync_handle == NULL ||
        flags == NULL || timeout_ns == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_display_handle, bytes, sizeof(decoded_display_handle));
    memcpy(&decoded_sync_handle, bytes + 8u, sizeof(decoded_sync_handle));
    memcpy(&decoded_flags, bytes + 16u, sizeof(decoded_flags));
    /* The 64-bit timeout follows the 32-bit flags at an unaligned offset. */
    memcpy(&decoded_timeout_ns, bytes + 20u, sizeof(decoded_timeout_ns));

    *display_handle = decoded_display_handle;
    *sync_handle = decoded_sync_handle;
    *flags = decoded_flags;
    *timeout_ns = decoded_timeout_ns;
    return 1;
}

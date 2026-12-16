#include "express-gpu/express_gpu_egl_get_display_payload.h"

#include <string.h>

int express_gpu_egl_get_display_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *native_display_handle,
    uint64_t *guest_display_handle)
{
    uint64_t decoded_native_display_handle = 0;
    uint64_t decoded_guest_display_handle = 0;
    const unsigned char *bytes = (const unsigned char *)payload;

    if (native_display_handle != NULL) *native_display_handle = 0;
    if (guest_display_handle != NULL) *guest_display_handle = 0;

    if (payload == NULL || native_display_handle == NULL ||
        guest_display_handle == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_native_display_handle, bytes,
        sizeof(decoded_native_display_handle));
    memcpy(&decoded_guest_display_handle,
        bytes + sizeof(decoded_native_display_handle),
        sizeof(decoded_guest_display_handle));

    *native_display_handle = decoded_native_display_handle;
    *guest_display_handle = decoded_guest_display_handle;
    return 1;
}

#include "express-gpu/express_gpu_egl_get_sync_attrib_payload.h"

#include <string.h>

int express_gpu_egl_get_sync_attrib_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *sync_handle,
    int32_t *attribute)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint64_t decoded_display_handle = 0;
    uint64_t decoded_sync_handle = 0;
    int32_t decoded_attribute = 0;

    if (display_handle != NULL) *display_handle = 0;
    if (sync_handle != NULL) *sync_handle = 0;
    if (attribute != NULL) *attribute = 0;

    if (payload == NULL || display_handle == NULL || sync_handle == NULL ||
        attribute == NULL ||
        payload_bytes < EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_INPUT_BYTES) {
        return 0;
    }

    memcpy(&decoded_display_handle, bytes, sizeof(decoded_display_handle));
    memcpy(&decoded_sync_handle, bytes + 8u, sizeof(decoded_sync_handle));
    memcpy(&decoded_attribute, bytes + 16u, sizeof(decoded_attribute));

    *display_handle = decoded_display_handle;
    *sync_handle = decoded_sync_handle;
    *attribute = decoded_attribute;
    return 1;
}

int express_gpu_egl_get_sync_attrib_result_encode(
    uint64_t value_bits,
    uint32_t result_bits,
    void *output,
    size_t output_bytes)
{
    unsigned char *bytes = (unsigned char *)output;

    if (output == NULL ||
        output_bytes < EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_OUTPUT_BYTES) {
        return 0;
    }

    memcpy(bytes, &value_bits, sizeof(value_bits));
    memcpy(bytes + 8u, &result_bits, sizeof(result_bits));
    return 1;
}

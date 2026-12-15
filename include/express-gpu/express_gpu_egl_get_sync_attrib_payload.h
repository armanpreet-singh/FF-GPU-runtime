#ifndef EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_PAYLOAD_H
#define EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed EGL get-sync-attrib input and result records. */
#define EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_INPUT_BYTES 20u
#define EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_OUTPUT_BYTES 12u

int express_gpu_egl_get_sync_attrib_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *sync_handle,
    int32_t *attribute);

int express_gpu_egl_get_sync_attrib_result_encode(
    uint64_t value_bits,
    uint32_t result_bits,
    void *output,
    size_t output_bytes);

#endif /* EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_PAYLOAD_H */

#ifndef EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_H
#define EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed EGL wait-sync record: two handles and a signed flag. */
#define EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_BYTES 20u

int express_gpu_egl_wait_sync_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *sync_handle,
    int32_t *flags);

#endif /* EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_H */

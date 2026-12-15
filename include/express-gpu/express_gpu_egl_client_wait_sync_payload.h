#ifndef EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_H
#define EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed EGL client-wait record, including its timeout. */
#define EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_BYTES 28u

int express_gpu_egl_client_wait_sync_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *sync_handle,
    int32_t *flags,
    uint64_t *timeout_ns);

#endif /* EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_H */

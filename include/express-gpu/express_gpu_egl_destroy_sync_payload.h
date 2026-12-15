#ifndef EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_H
#define EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed EGL destroy-sync record: display and sync handles. */
#define EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_BYTES 16u

int express_gpu_egl_destroy_sync_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle,
    uint64_t *sync_handle);

#endif /* EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_H */

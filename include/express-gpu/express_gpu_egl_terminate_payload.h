#ifndef EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_H
#define EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed EGL terminate record: one display handle. */
#define EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_BYTES 8u

int express_gpu_egl_terminate_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *display_handle);

#endif /* EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_H */

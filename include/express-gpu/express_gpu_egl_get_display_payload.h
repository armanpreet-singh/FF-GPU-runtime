#ifndef EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_H
#define EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed eglGetDisplay record: native display then guest display. */
#define EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_BYTES 16u

int express_gpu_egl_get_display_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *native_display_handle,
    uint64_t *guest_display_handle);

#endif /* EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_H */

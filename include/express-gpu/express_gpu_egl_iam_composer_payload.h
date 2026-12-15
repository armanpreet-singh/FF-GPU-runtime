#ifndef EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_H
#define EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed EGL composer record: one surface handle. */
#define EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_BYTES 8u

int express_gpu_egl_iam_composer_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *surface_handle);

#endif /* EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_H */

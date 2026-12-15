#ifndef EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_H
#define EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Host-observed packed EGL queue-buffer record:
 * uint64_t graphic-buffer ID followed by a signed 32-bit composer flag.
 */
#define EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_BYTES 12u

int express_gpu_egl_queue_buffer_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint64_t *gbuffer_id,
    int32_t *is_composer);

#endif /* EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_H */

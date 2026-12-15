#ifndef EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_H
#define EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* The inspected host handler reads three consecutive GLuint workgroup counts. */
#define EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_BYTES \
    (3u * sizeof(uint32_t))

int express_gpu_gl_dispatch_compute_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *num_groups_x,
    uint32_t *num_groups_y,
    uint32_t *num_groups_z);

#endif /* EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_H */

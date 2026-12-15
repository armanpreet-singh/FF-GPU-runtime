#ifndef EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_H
#define EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* The inspected host handler reads one signed 64-bit GLintptr indirect offset. */
#define EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_BYTES \
    (sizeof(int64_t))

int express_gpu_gl_dispatch_compute_indirect_payload_decode(
    const void *payload,
    size_t payload_bytes,
    int64_t *indirect_offset);

#endif /* EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_H */

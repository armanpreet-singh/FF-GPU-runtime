#ifndef EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_H
#define EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES (sizeof(uint32_t))

/* Decode the host-observed glUnmapBuffer header: one 32-bit GLenum target. */
int express_gpu_gl_unmap_buffer_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target);

#endif /* EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_H */

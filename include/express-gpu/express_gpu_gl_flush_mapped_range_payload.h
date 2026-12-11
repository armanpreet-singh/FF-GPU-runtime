#ifndef EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_H
#define EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_BYTES \
    (sizeof(uint32_t) + (2u * sizeof(int64_t)))

/*
 * Decode the host-observed glFlushMappedBufferRange header:
 * GLenum target, GLintptr offset, GLsizeiptr length.
 *
 * The wire record uses a 32-bit target followed by two signed 64-bit
 * values (20 bytes total). Bytes beyond that fixed record are ignored.
 */
int express_gpu_gl_flush_mapped_range_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *offset,
    int64_t *length);

#endif /* EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_H */

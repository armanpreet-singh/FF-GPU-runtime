#ifndef EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_H
#define EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_BYTES \
    (sizeof(uint32_t) + (2u * sizeof(int64_t)) + sizeof(uint32_t))

/*
 * Decode the host-observed glMapBufferRange write header:
 * GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access.
 *
 * The fixed record is 24 bytes: 32-bit target, signed 64-bit offset,
 * signed 64-bit length and 32-bit access flags. Trailing bytes are ignored.
 */
int express_gpu_gl_map_buffer_range_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *offset,
    int64_t *length,
    uint32_t *access);

#endif /* EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_H */

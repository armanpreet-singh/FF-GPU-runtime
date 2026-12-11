#ifndef EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_H
#define EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_BYTES \
    (sizeof(uint32_t) + sizeof(int64_t) + sizeof(uint32_t))

/*
 * Decode the host-observed glBufferData custom header:
 * GLenum target, GLsizeiptr size, GLenum usage.
 *
 * The fixed record is 16 bytes: 32-bit target, signed 64-bit size and
 * 32-bit usage. Bytes beyond this header are ignored.
 */
int express_gpu_gl_buffer_data_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *size,
    uint32_t *usage);

#endif /* EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_H */

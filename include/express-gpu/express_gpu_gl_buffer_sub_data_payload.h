#ifndef EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_H
#define EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_BYTES \
    (sizeof(uint32_t) + sizeof(int64_t) + sizeof(int64_t))

/*
 * Decode the host-observed glBufferSubData custom header:
 * GLenum target, GLintptr offset, GLsizeiptr size.
 *
 * The fixed record is 20 bytes: a 32-bit target followed by signed
 * 64-bit offset and size. Bytes beyond this header are ignored.
 */
int express_gpu_gl_buffer_sub_data_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int64_t *offset,
    int64_t *size);

#endif /* EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_H */

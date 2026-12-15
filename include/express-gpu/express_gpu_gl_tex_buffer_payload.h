#ifndef EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_H
#define EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* The inspected host record is three consecutive 32-bit values:
 * GLenum target, GLenum internalformat and GLuint buffer.
 */
#define EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_BYTES (3u * sizeof(uint32_t))

int express_gpu_gl_tex_buffer_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    uint32_t *internalformat,
    uint32_t *buffer);

#endif /* EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_H */

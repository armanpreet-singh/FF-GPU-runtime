#ifndef EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_H
#define EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* The inspected guest record is packed without padding:
 * GLuint unit, GLuint texture, GLint level, GLboolean layered,
 * GLint layer, GLenum access, GLenum format. The GLboolean is a single byte,
 * so the GLint layer begins at unaligned byte offset 13.
 */
#define EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_BYTES \
    (3u * sizeof(uint32_t) + sizeof(uint8_t) + 3u * sizeof(uint32_t))

int express_gpu_gl_bind_image_texture_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *unit,
    uint32_t *texture,
    int32_t *level,
    uint8_t *layered,
    int32_t *layer,
    uint32_t *access,
    uint32_t *format);

#endif /* EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_H */

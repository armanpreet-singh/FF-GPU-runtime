#ifndef EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_H
#define EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_BYTES \
    (sizeof(uint32_t) + sizeof(uint64_t) + \
     sizeof(uint32_t) + sizeof(uint32_t) + sizeof(uint64_t))

/*
 * Decode the host-observed glBindEGLImage record:
 * GLenum target, uint64_t image, GLuint texture, GLuint share_texture,
 * and the 64-bit EGLContext handle token.
 *
 * The fixed record is 28 bytes in the inspected 64-bit host ABI.
 * Trailing descriptor capacity is ignored.
 */
int express_gpu_gl_bind_egl_image_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    uint64_t *image,
    uint32_t *texture,
    uint32_t *share_texture,
    uint64_t *share_context);

#endif /* EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_H */

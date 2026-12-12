#ifndef EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_H
#define EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_BYTES \
    (10u * sizeof(uint32_t))

/*
 * Decode the host-observed glTexImage3D custom header:
 * GLenum target, GLint level, GLint internalformat, GLsizei width,
 * GLsizei height, GLsizei depth, GLint border, GLenum format,
 * GLenum type and GLint buf_len.
 *
 * The fixed record is 40 bytes containing ten 32-bit fields.
 * Bytes beyond this header are ignored.
 */
int express_gpu_gl_tex_image_3d_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int32_t *level,
    int32_t *internalformat,
    int32_t *width,
    int32_t *height,
    int32_t *depth,
    int32_t *border,
    uint32_t *format,
    uint32_t *type,
    int32_t *buf_len);

#endif /* EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_H */

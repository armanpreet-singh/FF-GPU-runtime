#ifndef EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_H
#define EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_BYTES \
    (11u * sizeof(uint32_t))

/*
 * Decode the host-observed glTexSubImage3D custom header:
 * GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset,
 * GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type
 * and GLint buf_len.
 *
 * The fixed record is 44 bytes containing eleven 32-bit fields.
 * Bytes beyond this header are ignored.
 */
int express_gpu_gl_tex_sub_image_3d_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int32_t *level,
    int32_t *xoffset,
    int32_t *yoffset,
    int32_t *zoffset,
    int32_t *width,
    int32_t *height,
    int32_t *depth,
    uint32_t *format,
    uint32_t *type,
    int32_t *buf_len);

#endif /* EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_H */

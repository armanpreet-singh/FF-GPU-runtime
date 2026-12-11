#ifndef EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_H
#define EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES \
    (8u * sizeof(uint32_t))

/*
 * Decode the host-observed glCompressedTexSubImage2D custom header:
 * GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width,
 * GLsizei height, GLenum format and GLsizei imageSize.
 *
 * The fixed record is 32 bytes containing eight 32-bit fields.
 * Bytes beyond this header are ignored.
 */
int express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int32_t *level,
    int32_t *xoffset,
    int32_t *yoffset,
    int32_t *width,
    int32_t *height,
    uint32_t *format,
    int32_t *image_size);

#endif /* EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_H */

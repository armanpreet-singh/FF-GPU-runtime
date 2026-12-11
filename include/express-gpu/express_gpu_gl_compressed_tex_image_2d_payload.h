#ifndef EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_2D_PAYLOAD_H
#define EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_2D_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_2D_PAYLOAD_BYTES \
    (7u * sizeof(uint32_t))

/*
 * Decode the host-observed glCompressedTexImage2D custom header:
 * GLenum target, GLint level, GLenum internalformat, GLsizei width,
 * GLsizei height, GLint border and GLsizei imageSize.
 *
 * The fixed record is 28 bytes containing seven 32-bit fields.
 * Bytes beyond this header are ignored.
 */
int express_gpu_gl_compressed_tex_image_2d_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int32_t *level,
    uint32_t *internalformat,
    int32_t *width,
    int32_t *height,
    int32_t *border,
    int32_t *image_size);

#endif /* EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_2D_PAYLOAD_H */

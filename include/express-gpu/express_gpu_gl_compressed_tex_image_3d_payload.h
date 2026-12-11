#ifndef EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_H
#define EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_BYTES \
    (8u * sizeof(uint32_t))

/*
 * Decode the host-observed glCompressedTexImage3D custom header:
 * GLenum target, GLint level, GLenum internalformat, GLsizei width,
 * GLsizei height, GLsizei depth, GLint border and GLsizei imageSize.
 *
 * The fixed record is 32 bytes containing eight 32-bit fields.
 * Bytes beyond this header are ignored.
 */
int express_gpu_gl_compressed_tex_image_3d_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int32_t *level,
    uint32_t *internalformat,
    int32_t *width,
    int32_t *height,
    int32_t *depth,
    int32_t *border,
    int32_t *image_size);

#endif /* EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_H */

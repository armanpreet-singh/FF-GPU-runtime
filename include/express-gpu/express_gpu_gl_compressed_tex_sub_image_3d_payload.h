#ifndef EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_3D_PAYLOAD_H
#define EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_3D_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

#define EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_3D_PAYLOAD_BYTES \
    (10u * sizeof(uint32_t))

/*
 * Decode the host-observed glCompressedTexSubImage3D custom header:
 * GLenum target; GLint level, xoffset, yoffset, zoffset; GLsizei width,
 * height and depth; GLenum format; and GLsizei imageSize.
 *
 * The fixed record is 40 bytes containing ten 32-bit fields.
 * Bytes beyond this header are ignored.
 */
int express_gpu_gl_compressed_tex_sub_image_3d_payload_layout(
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
    int32_t *image_size);

#endif /* EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_3D_PAYLOAD_H */

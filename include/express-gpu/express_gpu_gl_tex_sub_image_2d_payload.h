#ifndef EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_H
#define EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_H
#include <stddef.h>
#include <stdint.h>
#define EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES (9u * sizeof(uint32_t))
/* Host-observed glTexSubImage2D record: target, level, xoffset, yoffset,
 * width, height, format, type and buf_len. Nine 32-bit fields; descriptor
 * bytes beyond the fixed 36-byte header are ignored. */
int express_gpu_gl_tex_sub_image_2d_payload_layout(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *level, int32_t *xoffset, int32_t *yoffset, int32_t *width,
    int32_t *height, uint32_t *format, uint32_t *type, int32_t *buf_len);
#endif

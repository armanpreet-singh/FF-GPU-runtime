#ifndef EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_H
#define EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_H
#include <stddef.h>
#include <stdint.h>
#define EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_BYTES (9u * sizeof(uint32_t))
/* Host-observed glTexImage2D header: target, level, internalformat, width,
 * height, border, format, type and buf_len. Exactly nine 32-bit fields;
 * bytes beyond the fixed header are ignored. */
int express_gpu_gl_tex_image_2d_payload_layout(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *level, int32_t *internalformat, int32_t *width,
    int32_t *height, int32_t *border, uint32_t *format, uint32_t *type,
    int32_t *buf_len);
#endif

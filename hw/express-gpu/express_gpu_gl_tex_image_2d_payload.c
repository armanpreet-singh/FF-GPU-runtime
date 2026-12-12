#include "express-gpu/express_gpu_gl_tex_image_2d_payload.h"
#include <string.h>
int express_gpu_gl_tex_image_2d_payload_layout(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *level, int32_t *internalformat, int32_t *width,
    int32_t *height, int32_t *border, uint32_t *format, uint32_t *type,
    int32_t *buf_len)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t v_target = 0, v_format = 0, v_type = 0;
    int32_t v_level = 0, v_internalformat = 0, v_width = 0, v_height = 0;
    int32_t v_border = 0, v_buf_len = 0;
    size_t offset = 0;
    if (target) *target = 0;
    if (level) *level = 0;
    if (internalformat) *internalformat = 0;
    if (width) *width = 0;
    if (height) *height = 0;
    if (border) *border = 0;
    if (format) *format = 0;
    if (type) *type = 0;
    if (buf_len) *buf_len = 0;
    if (!payload || !target || !level || !internalformat || !width ||
        !height || !border || !format || !type || !buf_len ||
        payload_bytes < EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_BYTES) return 0;
#define READ_FIELD(value) do { memcpy(&(value), bytes + offset, sizeof(value)); offset += sizeof(value); } while (0)
    READ_FIELD(v_target);
    READ_FIELD(v_level);
    READ_FIELD(v_internalformat);
    READ_FIELD(v_width);
    READ_FIELD(v_height);
    READ_FIELD(v_border);
    READ_FIELD(v_format);
    READ_FIELD(v_type);
    READ_FIELD(v_buf_len);
#undef READ_FIELD
    *target = v_target;
    *level = v_level;
    *internalformat = v_internalformat;
    *width = v_width;
    *height = v_height;
    *border = v_border;
    *format = v_format;
    *type = v_type;
    *buf_len = v_buf_len;
    return 1;
}

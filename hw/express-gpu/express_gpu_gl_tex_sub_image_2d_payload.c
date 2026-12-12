#include "express-gpu/express_gpu_gl_tex_sub_image_2d_payload.h"
#include <string.h>
int express_gpu_gl_tex_sub_image_2d_payload_layout(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *level, int32_t *xoffset, int32_t *yoffset, int32_t *width,
    int32_t *height, uint32_t *format, uint32_t *type, int32_t *buf_len)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t v_target = 0, v_format = 0, v_type = 0;
    int32_t v_level = 0, v_xoffset = 0, v_yoffset = 0, v_width = 0;
    int32_t v_height = 0, v_buf_len = 0;
    size_t offset = 0;
    if (target) *target = 0;
    if (level) *level = 0;
    if (xoffset) *xoffset = 0;
    if (yoffset) *yoffset = 0;
    if (width) *width = 0;
    if (height) *height = 0;
    if (format) *format = 0;
    if (type) *type = 0;
    if (buf_len) *buf_len = 0;
    if (!payload || !target || !level || !xoffset || !yoffset || !width ||
        !height || !format || !type || !buf_len ||
        payload_bytes < EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES) return 0;
#define READ_FIELD(value) do { memcpy(&(value), bytes + offset, sizeof(value)); offset += sizeof(value); } while (0)
    READ_FIELD(v_target);
    READ_FIELD(v_level);
    READ_FIELD(v_xoffset);
    READ_FIELD(v_yoffset);
    READ_FIELD(v_width);
    READ_FIELD(v_height);
    READ_FIELD(v_format);
    READ_FIELD(v_type);
    READ_FIELD(v_buf_len);
#undef READ_FIELD
    *target = v_target; *level = v_level; *xoffset = v_xoffset;
    *yoffset = v_yoffset; *width = v_width; *height = v_height;
    *format = v_format; *type = v_type; *buf_len = v_buf_len;
    return 1;
}

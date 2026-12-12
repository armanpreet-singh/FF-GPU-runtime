#include "express-gpu/express_gpu_gl_tex_sub_image_3d_payload.h"

#include <string.h>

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
    int32_t *buf_len)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    int32_t decoded_xoffset = 0;
    int32_t decoded_yoffset = 0;
    int32_t decoded_zoffset = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    int32_t decoded_depth = 0;
    uint32_t decoded_format = 0;
    uint32_t decoded_type = 0;
    int32_t decoded_buf_len = 0;
    size_t offset = 0;

    if (target != NULL) *target = 0;
    if (level != NULL) *level = 0;
    if (xoffset != NULL) *xoffset = 0;
    if (yoffset != NULL) *yoffset = 0;
    if (zoffset != NULL) *zoffset = 0;
    if (width != NULL) *width = 0;
    if (height != NULL) *height = 0;
    if (depth != NULL) *depth = 0;
    if (format != NULL) *format = 0;
    if (type != NULL) *type = 0;
    if (buf_len != NULL) *buf_len = 0;

    if (payload == NULL || target == NULL || level == NULL ||
        xoffset == NULL || yoffset == NULL || zoffset == NULL ||
        width == NULL || height == NULL || depth == NULL ||
        format == NULL || type == NULL || buf_len == NULL ||
        payload_bytes < EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_BYTES) {
        return 0;
    }

#define READ_FIELD(value) do { \
    memcpy(&(value), bytes + offset, sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    READ_FIELD(decoded_target);
    READ_FIELD(decoded_level);
    READ_FIELD(decoded_xoffset);
    READ_FIELD(decoded_yoffset);
    READ_FIELD(decoded_zoffset);
    READ_FIELD(decoded_width);
    READ_FIELD(decoded_height);
    READ_FIELD(decoded_depth);
    READ_FIELD(decoded_format);
    READ_FIELD(decoded_type);
    READ_FIELD(decoded_buf_len);
#undef READ_FIELD

    *target = decoded_target;
    *level = decoded_level;
    *xoffset = decoded_xoffset;
    *yoffset = decoded_yoffset;
    *zoffset = decoded_zoffset;
    *width = decoded_width;
    *height = decoded_height;
    *depth = decoded_depth;
    *format = decoded_format;
    *type = decoded_type;
    *buf_len = decoded_buf_len;
    return 1;
}

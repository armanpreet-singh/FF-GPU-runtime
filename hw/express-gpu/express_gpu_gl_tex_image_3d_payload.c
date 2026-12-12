#include "express-gpu/express_gpu_gl_tex_image_3d_payload.h"

#include <string.h>

int express_gpu_gl_tex_image_3d_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    int32_t *level,
    int32_t *internalformat,
    int32_t *width,
    int32_t *height,
    int32_t *depth,
    int32_t *border,
    uint32_t *format,
    uint32_t *type,
    int32_t *buf_len)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    int32_t decoded_internalformat = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    int32_t decoded_depth = 0;
    int32_t decoded_border = 0;
    uint32_t decoded_format = 0;
    uint32_t decoded_type = 0;
    int32_t decoded_buf_len = 0;
    size_t offset = 0;

    if (target != NULL) *target = 0;
    if (level != NULL) *level = 0;
    if (internalformat != NULL) *internalformat = 0;
    if (width != NULL) *width = 0;
    if (height != NULL) *height = 0;
    if (depth != NULL) *depth = 0;
    if (border != NULL) *border = 0;
    if (format != NULL) *format = 0;
    if (type != NULL) *type = 0;
    if (buf_len != NULL) *buf_len = 0;

    if (payload == NULL || target == NULL || level == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        depth == NULL || border == NULL || format == NULL || type == NULL ||
        buf_len == NULL ||
        payload_bytes < EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_BYTES) {
        return 0;
    }

#define READ_FIELD(value) do { \
    memcpy(&(value), bytes + offset, sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    READ_FIELD(decoded_target);
    READ_FIELD(decoded_level);
    READ_FIELD(decoded_internalformat);
    READ_FIELD(decoded_width);
    READ_FIELD(decoded_height);
    READ_FIELD(decoded_depth);
    READ_FIELD(decoded_border);
    READ_FIELD(decoded_format);
    READ_FIELD(decoded_type);
    READ_FIELD(decoded_buf_len);
#undef READ_FIELD

    *target = decoded_target;
    *level = decoded_level;
    *internalformat = decoded_internalformat;
    *width = decoded_width;
    *height = decoded_height;
    *depth = decoded_depth;
    *border = decoded_border;
    *format = decoded_format;
    *type = decoded_type;
    *buf_len = decoded_buf_len;
    return 1;
}

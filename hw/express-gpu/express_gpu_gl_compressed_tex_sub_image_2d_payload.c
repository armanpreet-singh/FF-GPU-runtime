#include "express-gpu/express_gpu_gl_compressed_tex_sub_image_2d_payload.h"

#include <string.h>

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
    int32_t *image_size)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    int32_t decoded_xoffset = 0;
    int32_t decoded_yoffset = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    uint32_t decoded_format = 0;
    int32_t decoded_image_size = 0;
    size_t offset = 0;

    if (target != NULL) *target = 0;
    if (level != NULL) *level = 0;
    if (xoffset != NULL) *xoffset = 0;
    if (yoffset != NULL) *yoffset = 0;
    if (width != NULL) *width = 0;
    if (height != NULL) *height = 0;
    if (format != NULL) *format = 0;
    if (image_size != NULL) *image_size = 0;

    if (payload == NULL || target == NULL || level == NULL ||
        xoffset == NULL || yoffset == NULL || width == NULL ||
        height == NULL || format == NULL || image_size == NULL ||
        payload_bytes < EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes + offset, sizeof(decoded_target));
    offset += sizeof(decoded_target);
    memcpy(&decoded_level, bytes + offset, sizeof(decoded_level));
    offset += sizeof(decoded_level);
    memcpy(&decoded_xoffset, bytes + offset, sizeof(decoded_xoffset));
    offset += sizeof(decoded_xoffset);
    memcpy(&decoded_yoffset, bytes + offset, sizeof(decoded_yoffset));
    offset += sizeof(decoded_yoffset);
    memcpy(&decoded_width, bytes + offset, sizeof(decoded_width));
    offset += sizeof(decoded_width);
    memcpy(&decoded_height, bytes + offset, sizeof(decoded_height));
    offset += sizeof(decoded_height);
    memcpy(&decoded_format, bytes + offset, sizeof(decoded_format));
    offset += sizeof(decoded_format);
    memcpy(&decoded_image_size, bytes + offset, sizeof(decoded_image_size));

    *target = decoded_target;
    *level = decoded_level;
    *xoffset = decoded_xoffset;
    *yoffset = decoded_yoffset;
    *width = decoded_width;
    *height = decoded_height;
    *format = decoded_format;
    *image_size = decoded_image_size;
    return 1;
}

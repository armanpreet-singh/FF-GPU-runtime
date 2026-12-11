#include "express-gpu/express_gpu_gl_compressed_tex_image_3d_payload.h"

#include <string.h>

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
    int32_t *image_size)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    uint32_t decoded_internalformat = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    int32_t decoded_depth = 0;
    int32_t decoded_border = 0;
    int32_t decoded_image_size = 0;
    size_t offset = 0;

    if (target != NULL) *target = 0;
    if (level != NULL) *level = 0;
    if (internalformat != NULL) *internalformat = 0;
    if (width != NULL) *width = 0;
    if (height != NULL) *height = 0;
    if (depth != NULL) *depth = 0;
    if (border != NULL) *border = 0;
    if (image_size != NULL) *image_size = 0;

    if (payload == NULL || target == NULL || level == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        depth == NULL || border == NULL || image_size == NULL ||
        payload_bytes < EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_target, bytes + offset, sizeof(decoded_target));
    offset += sizeof(decoded_target);
    memcpy(&decoded_level, bytes + offset, sizeof(decoded_level));
    offset += sizeof(decoded_level);
    memcpy(&decoded_internalformat, bytes + offset, sizeof(decoded_internalformat));
    offset += sizeof(decoded_internalformat);
    memcpy(&decoded_width, bytes + offset, sizeof(decoded_width));
    offset += sizeof(decoded_width);
    memcpy(&decoded_height, bytes + offset, sizeof(decoded_height));
    offset += sizeof(decoded_height);
    memcpy(&decoded_depth, bytes + offset, sizeof(decoded_depth));
    offset += sizeof(decoded_depth);
    memcpy(&decoded_border, bytes + offset, sizeof(decoded_border));
    offset += sizeof(decoded_border);
    memcpy(&decoded_image_size, bytes + offset, sizeof(decoded_image_size));

    *target = decoded_target;
    *level = decoded_level;
    *internalformat = decoded_internalformat;
    *width = decoded_width;
    *height = decoded_height;
    *depth = decoded_depth;
    *border = decoded_border;
    *image_size = decoded_image_size;
    return 1;
}

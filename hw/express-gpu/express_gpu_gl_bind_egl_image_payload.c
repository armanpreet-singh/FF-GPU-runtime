#include "express-gpu/express_gpu_gl_bind_egl_image_payload.h"

#include <string.h>

int express_gpu_gl_bind_egl_image_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    uint64_t *image,
    uint32_t *texture,
    uint32_t *share_texture,
    uint64_t *share_context)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_target = 0;
    uint64_t decoded_image = 0;
    uint32_t decoded_texture = 0;
    uint32_t decoded_share_texture = 0;
    uint64_t decoded_share_context = 0;
    size_t offset = 0;

    if (target != NULL) *target = 0;
    if (image != NULL) *image = 0;
    if (texture != NULL) *texture = 0;
    if (share_texture != NULL) *share_texture = 0;
    if (share_context != NULL) *share_context = 0;

    if (payload == NULL || target == NULL || image == NULL ||
        texture == NULL || share_texture == NULL || share_context == NULL ||
        payload_bytes < EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_BYTES) {
        return 0;
    }

#define READ_FIELD(value) do { \
    memcpy(&(value), bytes + offset, sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    READ_FIELD(decoded_target);
    READ_FIELD(decoded_image);
    READ_FIELD(decoded_texture);
    READ_FIELD(decoded_share_texture);
    READ_FIELD(decoded_share_context);
#undef READ_FIELD

    *target = decoded_target;
    *image = decoded_image;
    *texture = decoded_texture;
    *share_texture = decoded_share_texture;
    *share_context = decoded_share_context;
    return 1;
}

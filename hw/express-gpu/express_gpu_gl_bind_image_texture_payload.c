#include "express-gpu/express_gpu_gl_bind_image_texture_payload.h"

#include <string.h>

int express_gpu_gl_bind_image_texture_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *unit,
    uint32_t *texture,
    int32_t *level,
    uint8_t *layered,
    int32_t *layer,
    uint32_t *access,
    uint32_t *format)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_unit = 0;
    uint32_t decoded_texture = 0;
    int32_t decoded_level = 0;
    uint8_t decoded_layered = 0;
    int32_t decoded_layer = 0;
    uint32_t decoded_access = 0;
    uint32_t decoded_format = 0;
    size_t offset = 0;

    if (unit != NULL) *unit = 0;
    if (texture != NULL) *texture = 0;
    if (level != NULL) *level = 0;
    if (layered != NULL) *layered = 0;
    if (layer != NULL) *layer = 0;
    if (access != NULL) *access = 0;
    if (format != NULL) *format = 0;

    if (payload == NULL || unit == NULL || texture == NULL ||
        level == NULL || layered == NULL || layer == NULL ||
        access == NULL || format == NULL ||
        payload_bytes < EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_BYTES) {
        return 0;
    }

#define READ_FIELD(value) do { \
    memcpy(&(value), bytes + offset, sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    READ_FIELD(decoded_unit);
    READ_FIELD(decoded_texture);
    READ_FIELD(decoded_level);
    READ_FIELD(decoded_layered);
    READ_FIELD(decoded_layer);
    READ_FIELD(decoded_access);
    READ_FIELD(decoded_format);
#undef READ_FIELD

    *unit = decoded_unit;
    *texture = decoded_texture;
    *level = decoded_level;
    *layered = decoded_layered;
    *layer = decoded_layer;
    *access = decoded_access;
    *format = decoded_format;
    return 1;
}

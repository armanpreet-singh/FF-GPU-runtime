#include "express-gpu/express_gpu_gl_draw_tex_payload.h"

#include <string.h>

int express_gpu_gl_draw_tex_i_payload_layout(const void *payload,
    size_t payload_bytes, int32_t coordinates[5],
    uint32_t texture_coordinate_bits[4])
{
    const size_t required_bytes = 9 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    size_t i;

    if (coordinates != NULL) {
        memset(coordinates, 0, 5 * sizeof(coordinates[0]));
    }
    if (texture_coordinate_bits != NULL) {
        memset(texture_coordinate_bits, 0,
            4 * sizeof(texture_coordinate_bits[0]));
    }

    if (bytes == NULL || coordinates == NULL ||
        texture_coordinate_bits == NULL || payload_bytes < required_bytes) {
        return 0;
    }

    for (i = 0; i < 5; ++i) {
        memcpy(&coordinates[i], bytes + i * sizeof(uint32_t),
            sizeof(coordinates[i]));
    }
    for (i = 0; i < 4; ++i) {
        memcpy(&texture_coordinate_bits[i],
            bytes + (5 + i) * sizeof(uint32_t),
            sizeof(texture_coordinate_bits[i]));
    }

    return 1;
}

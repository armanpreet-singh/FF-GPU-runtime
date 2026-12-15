#include "express-gpu/express_gpu_gl_dispatch_compute_payload.h"

#include <string.h>

int express_gpu_gl_dispatch_compute_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *num_groups_x,
    uint32_t *num_groups_y,
    uint32_t *num_groups_z)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t decoded_x = 0;
    uint32_t decoded_y = 0;
    uint32_t decoded_z = 0;

    if (num_groups_x != NULL) *num_groups_x = 0;
    if (num_groups_y != NULL) *num_groups_y = 0;
    if (num_groups_z != NULL) *num_groups_z = 0;

    if (payload == NULL || num_groups_x == NULL || num_groups_y == NULL ||
        num_groups_z == NULL ||
        payload_bytes < EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_BYTES) {
        return 0;
    }

    memcpy(&decoded_x, bytes, sizeof(decoded_x));
    memcpy(&decoded_y, bytes + sizeof(decoded_x), sizeof(decoded_y));
    memcpy(&decoded_z, bytes + sizeof(decoded_x) + sizeof(decoded_y),
        sizeof(decoded_z));

    *num_groups_x = decoded_x;
    *num_groups_y = decoded_y;
    *num_groups_z = decoded_z;
    return 1;
}

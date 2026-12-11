#ifndef EXPRESS_GPU_GL_DRAW_TEX_PAYLOAD_H
#define EXPRESS_GPU_GL_DRAW_TEX_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Decode the fixed DrawTexiOES record: five signed 32-bit values followed
 * by four 32-bit GLfloat bit patterns. Extra descriptor tail bytes are
 * ignored; a truncated record is rejected and outputs are cleared.
 */
int express_gpu_gl_draw_tex_i_payload_layout(const void *payload,
    size_t payload_bytes, int32_t coordinates[5],
    uint32_t texture_coordinate_bits[4]);

#endif /* EXPRESS_GPU_GL_DRAW_TEX_PAYLOAD_H */

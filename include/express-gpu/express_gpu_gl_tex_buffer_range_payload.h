#ifndef EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_H
#define EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* The inspected host record is packed: three 32-bit values followed by
 * signed 64-bit offset and size values, with no alignment padding.
 */
#define EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_BYTES 28u

int express_gpu_gl_tex_buffer_range_payload_decode(
    const void *payload,
    size_t payload_bytes,
    uint32_t *target,
    uint32_t *internalformat,
    uint32_t *buffer,
    int64_t *offset,
    int64_t *size);

#endif /* EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_H */

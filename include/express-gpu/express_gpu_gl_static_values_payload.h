#ifndef EXPRESS_GPU_GL_STATIC_VALUES_PAYLOAD_H
#define EXPRESS_GPU_GL_STATIC_VALUES_PAYLOAD_H

#include <stddef.h>

int express_gpu_gl_static_values_payload_size(size_t static_values_size,
    size_t *payload_bytes);

int express_gpu_gl_static_values_copy_size(size_t guest_data_len,
    size_t payload_bytes, size_t *copy_bytes);

#endif

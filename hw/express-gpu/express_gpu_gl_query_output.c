#include "express-gpu/express_gpu_gl_query_output.h"
#include <stdint.h>
#include <string.h>
int express_gpu_gl_sync_wait_header_decode(const void *payload,
    size_t payload_bytes, uint64_t *sync_handle, uint32_t *flags,
    uint64_t *timeout)
{
    const size_t required_bytes = 2 * sizeof(uint64_t) + sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;

    if (sync_handle == NULL || flags == NULL || timeout == NULL) return 0;
    *sync_handle = 0;
    *flags = 0;
    *timeout = 0;
    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(sync_handle, bytes, sizeof(*sync_handle));
    memcpy(flags, bytes + sizeof(*sync_handle), sizeof(*flags));
    memcpy(timeout, bytes + sizeof(*sync_handle) + sizeof(*flags),
        sizeof(*timeout));
    return 1;
}

int express_gpu_gl_query_output_bytes(int32_t variable_bytes, size_t fixed_bytes,
    size_t available_bytes, size_t *required_bytes)
{
    size_t variable_size;
    size_t total;
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (variable_bytes < 0) return 0;
    variable_size = (size_t)variable_bytes;
    if (variable_size > SIZE_MAX - fixed_bytes) return 0;
    total = fixed_bytes + variable_size;
    if (total > available_bytes) return 0;
    *required_bytes = total;
    return 1;
}

int express_gpu_gl_query_matrix_output_bytes(size_t element_size,
    size_t available_bytes, size_t *required_bytes)
{
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (element_size != sizeof(uint32_t)) return 0;
    return express_gpu_gl_query_output_bytes(
        (int32_t)(33 * sizeof(uint32_t)), 0, available_bytes, required_bytes);
}

int express_gpu_gl_shader_precision_output_bytes(size_t element_size,
    size_t available_bytes, size_t *required_bytes)
{
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (element_size != sizeof(uint32_t)) return 0;
    return express_gpu_gl_query_output_bytes(
        (int32_t)(2 * sizeof(uint32_t)), sizeof(uint32_t),
        available_bytes, required_bytes);
}

int express_gpu_gl_signed_output_bytes(int64_t requested_bytes,
    size_t available_bytes, size_t *required_bytes)
{
    uint64_t requested_size;

    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (requested_bytes <= 0) return 0;

    requested_size = (uint64_t)requested_bytes;
    {
        size_t converted_size = (size_t)requested_size;
        if ((uint64_t)converted_size != requested_size ||
            converted_size > available_bytes) {
            return 0;
        }
        *required_bytes = converted_size;
    }
    return 1;
}

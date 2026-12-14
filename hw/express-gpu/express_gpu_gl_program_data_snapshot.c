#include "express-gpu/express_gpu_gl_program_data_snapshot.h"

#include <limits.h>
#include <stdint.h>

int express_gpu_gl_program_data_snapshot_size(
    int32_t uniform_count,
    int32_t attribute_count,
    int32_t uniform_block_count,
    int32_t max_uniform_name_length,
    int32_t max_attribute_name_length,
    int32_t max_uniform_block_name_length,
    size_t *name_capacity,
    size_t *allocation_bytes)
{
    size_t record_count;
    size_t max_name_length;
    size_t per_record_bytes;
    size_t metadata_bytes;
    size_t total_bytes;

    if (name_capacity != NULL) *name_capacity = 0;
    if (allocation_bytes != NULL) *allocation_bytes = 0;
    if (name_capacity == NULL || allocation_bytes == NULL) return 0;

    if (uniform_count < 0 || attribute_count < 0 ||
        uniform_block_count < 0 || max_uniform_name_length < 0 ||
        max_attribute_name_length < 0 ||
        max_uniform_block_name_length < 0) {
        return 0;
    }

    max_name_length = (size_t)max_uniform_name_length;
    if ((size_t)max_attribute_name_length > max_name_length)
        max_name_length = (size_t)max_attribute_name_length;
    if ((size_t)max_uniform_block_name_length > max_name_length)
        max_name_length = (size_t)max_uniform_block_name_length;

    if (max_name_length >= (size_t)INT_MAX) return 0;
    *name_capacity = max_name_length + 1u;

    record_count = (size_t)uniform_count;
    if (record_count > SIZE_MAX - (size_t)attribute_count) goto invalid;
    record_count += (size_t)attribute_count;
    if (record_count > SIZE_MAX - (size_t)uniform_block_count) goto invalid;
    record_count += (size_t)uniform_block_count;

    if (*name_capacity > SIZE_MAX - 4u * sizeof(int32_t)) goto invalid;
    per_record_bytes = 4u * sizeof(int32_t) + *name_capacity;
    if (record_count != 0 &&
        per_record_bytes > SIZE_MAX / record_count) goto invalid;
    metadata_bytes = record_count * per_record_bytes;

    /* Match the old allocation formula:
     * (name_capacity + 4*sizeof(int)) * record_count
     *     + 10*sizeof(int) + name_capacity.
     */
    if (metadata_bytes > SIZE_MAX - 10u * sizeof(int32_t)) goto invalid;
    total_bytes = metadata_bytes + 10u * sizeof(int32_t);
    if (*name_capacity > SIZE_MAX - total_bytes) goto invalid;
    total_bytes += *name_capacity;

    if (total_bytes == 0 || total_bytes > (size_t)INT_MAX) goto invalid;
    *allocation_bytes = total_bytes;
    return 1;

invalid:
    *name_capacity = 0;
    *allocation_bytes = 0;
    return 0;
}

int express_gpu_gl_program_data_readback_bytes(
    size_t snapshot_bytes,
    int32_t requested_bytes,
    size_t *readback_bytes)
{
    if (readback_bytes != NULL) *readback_bytes = 0;
    if (readback_bytes == NULL || requested_bytes <= 0 ||
        snapshot_bytes == 0 || (size_t)requested_bytes > snapshot_bytes) {
        return 0;
    }

    *readback_bytes = (size_t)requested_bytes;
    return 1;
}

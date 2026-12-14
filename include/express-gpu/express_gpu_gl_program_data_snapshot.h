#ifndef EXPRESS_GPU_GL_PROGRAM_DATA_SNAPSHOT_H
#define EXPRESS_GPU_GL_PROGRAM_DATA_SNAPSHOT_H

#include <stddef.h>
#include <stdint.h>

/* Calculate the maximum allocation required by the existing serialized
 * program metadata snapshot. Counts and GL name capacities are signed 32-bit
 * values reported by the host GL implementation. Outputs are cleared on
 * failure. The result is bounded to the legacy signed-int length contract.
 */
int express_gpu_gl_program_data_snapshot_size(
    int32_t uniform_count,
    int32_t attribute_count,
    int32_t uniform_block_count,
    int32_t max_uniform_name_length,
    int32_t max_attribute_name_length,
    int32_t max_uniform_block_name_length,
    size_t *name_capacity,
    size_t *allocation_bytes);

/* Validate the requested readback extent against the stored snapshot extent.
 * Short reads remain supported; requests beyond the saved length are rejected.
 */
int express_gpu_gl_program_data_readback_bytes(
    size_t snapshot_bytes,
    int32_t requested_bytes,
    size_t *readback_bytes);

#endif

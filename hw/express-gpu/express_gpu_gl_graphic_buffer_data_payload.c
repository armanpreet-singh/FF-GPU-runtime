#include "express-gpu/express_gpu_gl_graphic_buffer_data_payload.h"

#include <limits.h>
#include <string.h>

int express_gpu_gl_graphic_buffer_data_payload_layout(
    const void *payload,
    size_t payload_bytes,
    uint64_t *context_token,
    uint64_t *graphic_buffer_id,
    int32_t *width,
    int32_t *height,
    int32_t *buffer_length,
    int32_t *row_byte_length,
    int32_t *stride)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    uint64_t decoded_context = 0;
    uint64_t decoded_buffer_id = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    int32_t decoded_buffer_length = 0;
    int32_t decoded_row_byte_length = 0;
    int32_t decoded_stride = 0;
    size_t offset = 0;

    if (context_token != NULL) *context_token = 0;
    if (graphic_buffer_id != NULL) *graphic_buffer_id = 0;
    if (width != NULL) *width = 0;
    if (height != NULL) *height = 0;
    if (buffer_length != NULL) *buffer_length = 0;
    if (row_byte_length != NULL) *row_byte_length = 0;
    if (stride != NULL) *stride = 0;

    if (payload == NULL || context_token == NULL ||
        graphic_buffer_id == NULL || width == NULL || height == NULL ||
        buffer_length == NULL || row_byte_length == NULL || stride == NULL ||
        payload_bytes < EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_BYTES) {
        return 0;
    }

#define READ_FIELD(value) do { \
    memcpy(&(value), bytes + offset, sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    READ_FIELD(decoded_context);
    READ_FIELD(decoded_buffer_id);
    READ_FIELD(decoded_width);
    READ_FIELD(decoded_height);
    READ_FIELD(decoded_buffer_length);
    READ_FIELD(decoded_row_byte_length);
    READ_FIELD(decoded_stride);
#undef READ_FIELD

    *context_token = decoded_context;
    *graphic_buffer_id = decoded_buffer_id;
    *width = decoded_width;
    *height = decoded_height;
    *buffer_length = decoded_buffer_length;
    *row_byte_length = decoded_row_byte_length;
    *stride = decoded_stride;
    return 1;
}

int express_gpu_gl_graphic_buffer_data_sizes(
    int32_t width,
    int32_t height,
    int32_t buffer_length,
    int32_t row_byte_length,
    int32_t stride,
    size_t guest_capacity,
    size_t *mapped_bytes,
    size_t *source_bytes)
{
    uint64_t real_width;
    uint64_t pixel_bytes_per_column;
    uint64_t guest_row_byte_length;
    uint64_t mapped;
    uint64_t source_offset;
    uint64_t source_required;

    if (mapped_bytes != NULL) *mapped_bytes = 0;
    if (source_bytes != NULL) *source_bytes = 0;

    if (mapped_bytes == NULL || source_bytes == NULL ||
        width <= 0 || height <= 0 || buffer_length <= 0 ||
        row_byte_length <= 0 || stride <= 0 ||
        row_byte_length < width) {
        return 0;
    }

    real_width = (uint64_t)(uint32_t)width;
    if (real_width % (uint64_t)(uint32_t)stride != 0) {
        uint64_t step = (uint64_t)(uint32_t)stride;
        uint64_t remainder = real_width % step;
        uint64_t padding = step - remainder;
        if (real_width > (uint64_t)INT32_MAX - padding) return 0;
        real_width += padding;
    }

    pixel_bytes_per_column = (uint64_t)(uint32_t)row_byte_length /
        (uint64_t)(uint32_t)width;
    if (pixel_bytes_per_column == 0 ||
        real_width > (uint64_t)INT32_MAX / pixel_bytes_per_column) {
        return 0;
    }
    guest_row_byte_length = pixel_bytes_per_column * real_width;

    mapped = (uint64_t)(uint32_t)row_byte_length *
        (uint64_t)(uint32_t)height;
    if (mapped > (uint64_t)INT32_MAX ||
        mapped > (uint64_t)(uint32_t)buffer_length) {
        return 0;
    }

    source_offset = (uint64_t)(uint32_t)(height - 1) *
        guest_row_byte_length;
    if (source_offset > (uint64_t)INT32_MAX ||
        source_offset > UINT64_MAX - (uint64_t)(uint32_t)row_byte_length) {
        return 0;
    }
    source_required = source_offset + (uint64_t)(uint32_t)row_byte_length;
    if (source_required > (uint64_t)INT32_MAX ||
        source_required > (uint64_t)(uint32_t)buffer_length ||
        source_required > (uint64_t)guest_capacity) {
        return 0;
    }

    *mapped_bytes = (size_t)mapped;
    *source_bytes = (size_t)source_required;
    return 1;
}

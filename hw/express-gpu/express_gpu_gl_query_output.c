#include "express-gpu/express_gpu_gl_query_output.h"
#include "express-gpu/express_gpu_gl_uniform_payload.h"
#include <stdint.h>
#include <string.h>

int express_gpu_gl_uint_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *value)
{
    const size_t required_bytes = sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t value_copy;

    if (value == NULL) return 0;
    *value = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&value_copy, bytes, sizeof(value_copy));
    *value = value_copy;
    return 1;
}

int express_gpu_gl_fixed_boolean_header_decode(const void *payload,
    size_t payload_bytes, int32_t *fixed_value, uint8_t *boolean_value)
{
    const size_t required_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    int32_t fixed_copy;
    uint8_t boolean_copy;

    if (fixed_value == NULL || boolean_value == NULL) return 0;
    *fixed_value = 0;
    *boolean_value = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&fixed_copy, bytes, sizeof(fixed_copy));
    memcpy(&boolean_copy, bytes + sizeof(uint32_t), sizeof(boolean_copy));

    *fixed_value = fixed_copy;
    *boolean_value = boolean_copy;
    return 1;
}

int express_gpu_gl_two_uint_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *first, uint32_t *second)
{
    const size_t required_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t first_value;
    uint32_t second_value;

    if (first == NULL || second == NULL) return 0;
    *first = 0;
    *second = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&first_value, bytes, sizeof(first_value));
    memcpy(&second_value, bytes + sizeof(first_value), sizeof(second_value));

    *first = first_value;
    *second = second_value;
    return 1;
}

int express_gpu_gl_program_uniform_1i_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, int32_t *value)
{
    const size_t required_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value;

    if (program == NULL || location == NULL || value == NULL) return 0;
    *program = 0;
    *location = 0;
    *value = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value));

    *program = program_value;
    *location = location_value;
    *value = uniform_value;
    return 1;
}

int express_gpu_gl_program_uniform_2i_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, int32_t *value0, int32_t *value1)
{
    const size_t required_bytes = 4 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value0;
    int32_t uniform_value1;

    if (program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0 = 0;
    *value1 = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0));
    memcpy(&uniform_value1, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1));

    *program = program_value;
    *location = location_value;
    *value0 = uniform_value0;
    *value1 = uniform_value1;
    return 1;
}

int express_gpu_gl_program_uniform_3i_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, int32_t *value0, int32_t *value1, int32_t *value2)
{
    const size_t required_bytes = 5 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value0;
    int32_t uniform_value1;
    int32_t uniform_value2;

    if (program == NULL || location == NULL || value0 == NULL ||
        value1 == NULL || value2 == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0 = 0;
    *value1 = 0;
    *value2 = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0));
    memcpy(&uniform_value1, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1));
    memcpy(&uniform_value2, bytes + 4 * sizeof(uint32_t),
        sizeof(uniform_value2));

    *program = program_value;
    *location = location_value;
    *value0 = uniform_value0;
    *value1 = uniform_value1;
    *value2 = uniform_value2;
    return 1;
}

int express_gpu_gl_program_uniform_4i_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, int32_t *value0, int32_t *value1, int32_t *value2,
    int32_t *value3)
{
    const size_t required_bytes = 6 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value0;
    int32_t uniform_value1;
    int32_t uniform_value2;
    int32_t uniform_value3;

    if (program == NULL || location == NULL || value0 == NULL ||
        value1 == NULL || value2 == NULL || value3 == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0 = 0;
    *value1 = 0;
    *value2 = 0;
    *value3 = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0));
    memcpy(&uniform_value1, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1));
    memcpy(&uniform_value2, bytes + 4 * sizeof(uint32_t),
        sizeof(uniform_value2));
    memcpy(&uniform_value3, bytes + 5 * sizeof(uint32_t),
        sizeof(uniform_value3));

    *program = program_value;
    *location = location_value;
    *value0 = uniform_value0;
    *value1 = uniform_value1;
    *value2 = uniform_value2;
    *value3 = uniform_value3;
    return 1;
}

int express_gpu_gl_program_uniform_1ui_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value)
{
    const size_t required_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value;

    if (program == NULL || location == NULL || value == NULL) return 0;
    *program = 0;
    *location = 0;
    *value = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value));

    *program = program_value;
    *location = location_value;
    *value = uniform_value;
    return 1;
}

int express_gpu_gl_program_uniform_3ui_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value0, uint32_t *value1,
    uint32_t *value2)
{
    const size_t required_bytes = 5 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0;
    uint32_t uniform_value1;
    uint32_t uniform_value2;

    if (program == NULL || location == NULL || value0 == NULL ||
        value1 == NULL || value2 == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0 = 0;
    *value1 = 0;
    *value2 = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0));
    memcpy(&uniform_value1, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1));
    memcpy(&uniform_value2, bytes + 4 * sizeof(uint32_t),
        sizeof(uniform_value2));

    *program = program_value;
    *location = location_value;
    *value0 = uniform_value0;
    *value1 = uniform_value1;
    *value2 = uniform_value2;
    return 1;
}

int express_gpu_gl_program_uniform_2ui_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value0, uint32_t *value1)
{
    const size_t required_bytes = 4 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0;
    uint32_t uniform_value1;

    if (program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0 = 0;
    *value1 = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0));
    memcpy(&uniform_value1, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1));

    *program = program_value;
    *location = location_value;
    *value0 = uniform_value0;
    *value1 = uniform_value1;
    return 1;
}

int express_gpu_gl_program_uniform_4ui_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value0, uint32_t *value1,
    uint32_t *value2, uint32_t *value3)
{
    const size_t required_bytes = 6 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0;
    uint32_t uniform_value1;
    uint32_t uniform_value2;
    uint32_t uniform_value3;

    if (program == NULL || location == NULL || value0 == NULL ||
        value1 == NULL || value2 == NULL || value3 == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0 = 0;
    *value1 = 0;
    *value2 = 0;
    *value3 = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0));
    memcpy(&uniform_value1, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1));
    memcpy(&uniform_value2, bytes + 4 * sizeof(uint32_t),
        sizeof(uniform_value2));
    memcpy(&uniform_value3, bytes + 5 * sizeof(uint32_t),
        sizeof(uniform_value3));

    *program = program_value;
    *location = location_value;
    *value0 = uniform_value0;
    *value1 = uniform_value1;
    *value2 = uniform_value2;
    *value3 = uniform_value3;
    return 1;
}


int express_gpu_gl_program_uniform_1f_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value_bits)
{
    const size_t required_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value_bits;

    if (program == NULL || location == NULL || value_bits == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value_bits = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value_bits, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value_bits));

    *program = program_value;
    *location = location_value;
    *value_bits = uniform_value_bits;
    return 1;
}


int express_gpu_gl_program_uniform_2f_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value0_bits, uint32_t *value1_bits)
{
    const size_t required_bytes = 4 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0_bits;
    uint32_t uniform_value1_bits;

    if (program == NULL || location == NULL ||
        value0_bits == NULL || value1_bits == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0_bits = 0;
    *value1_bits = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0_bits, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0_bits));
    memcpy(&uniform_value1_bits, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1_bits));

    *program = program_value;
    *location = location_value;
    *value0_bits = uniform_value0_bits;
    *value1_bits = uniform_value1_bits;
    return 1;
}


int express_gpu_gl_program_uniform_3f_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value0_bits, uint32_t *value1_bits,
    uint32_t *value2_bits)
{
    const size_t required_bytes = 5 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0_bits;
    uint32_t uniform_value1_bits;
    uint32_t uniform_value2_bits;

    if (program == NULL || location == NULL || value0_bits == NULL ||
        value1_bits == NULL || value2_bits == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0_bits = 0;
    *value1_bits = 0;
    *value2_bits = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0_bits, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0_bits));
    memcpy(&uniform_value1_bits, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1_bits));
    memcpy(&uniform_value2_bits, bytes + 4 * sizeof(uint32_t),
        sizeof(uniform_value2_bits));

    *program = program_value;
    *location = location_value;
    *value0_bits = uniform_value0_bits;
    *value1_bits = uniform_value1_bits;
    *value2_bits = uniform_value2_bits;
    return 1;
}

int express_gpu_gl_program_uniform_4f_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *program,
    int32_t *location, uint32_t *value0_bits, uint32_t *value1_bits,
    uint32_t *value2_bits, uint32_t *value3_bits)
{
    const size_t required_bytes = 6 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0_bits;
    uint32_t uniform_value1_bits;
    uint32_t uniform_value2_bits;
    uint32_t uniform_value3_bits;

    if (program == NULL || location == NULL || value0_bits == NULL ||
        value1_bits == NULL || value2_bits == NULL || value3_bits == NULL) {
        return 0;
    }
    *program = 0;
    *location = 0;
    *value0_bits = 0;
    *value1_bits = 0;
    *value2_bits = 0;
    *value3_bits = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(program_value),
        sizeof(location_value));
    memcpy(&uniform_value0_bits, bytes + 2 * sizeof(uint32_t),
        sizeof(uniform_value0_bits));
    memcpy(&uniform_value1_bits, bytes + 3 * sizeof(uint32_t),
        sizeof(uniform_value1_bits));
    memcpy(&uniform_value2_bits, bytes + 4 * sizeof(uint32_t),
        sizeof(uniform_value2_bits));
    memcpy(&uniform_value3_bits, bytes + 5 * sizeof(uint32_t),
        sizeof(uniform_value3_bits));

    *program = program_value;
    *location = location_value;
    *value0_bits = uniform_value0_bits;
    *value1_bits = uniform_value1_bits;
    *value2_bits = uniform_value2_bits;
    *value3_bits = uniform_value3_bits;
    return 1;
}

int express_gpu_gl_renderbuffer_storage_multisample_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *samples, uint32_t *internalformat, int32_t *width,
    int32_t *height)
{
    const size_t required_bytes = 5 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t target_value;
    int32_t samples_value;
    uint32_t internalformat_value;
    int32_t width_value;
    int32_t height_value;
    size_t offset = 0;

    if (target == NULL || samples == NULL || internalformat == NULL ||
        width == NULL || height == NULL) {
        return 0;
    }
    *target = 0;
    *samples = 0;
    *internalformat = 0;
    *width = 0;
    *height = 0;

    if (bytes == NULL || payload_bytes < required_bytes) {
        return 0;
    }

    memcpy(&target_value, bytes + offset, sizeof(target_value));
    offset += sizeof(target_value);
    memcpy(&samples_value, bytes + offset, sizeof(samples_value));
    offset += sizeof(samples_value);
    memcpy(&internalformat_value, bytes + offset,
        sizeof(internalformat_value));
    offset += sizeof(internalformat_value);
    memcpy(&width_value, bytes + offset, sizeof(width_value));
    offset += sizeof(width_value);
    memcpy(&height_value, bytes + offset, sizeof(height_value));

    *target = target_value;
    *samples = samples_value;
    *internalformat = internalformat_value;
    *width = width_value;
    *height = height_value;
    return 1;
}

int express_gpu_gl_tex_storage_2d_multisample_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *samples, uint32_t *internalformat, int32_t *width,
    int32_t *height, uint8_t *fixedsamplelocations)
{
    const size_t required_bytes = 5 * sizeof(uint32_t) + sizeof(uint8_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t target_value;
    int32_t samples_value;
    uint32_t internalformat_value;
    int32_t width_value;
    int32_t height_value;
    uint8_t fixedsamplelocations_value;
    size_t cursor = 0;

    if (target == NULL || samples == NULL || internalformat == NULL ||
        width == NULL || height == NULL || fixedsamplelocations == NULL) {
        return 0;
    }
    *target = 0;
    *samples = 0;
    *internalformat = 0;
    *width = 0;
    *height = 0;
    *fixedsamplelocations = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&target_value, bytes + cursor, sizeof(target_value));
    cursor += sizeof(target_value);
    memcpy(&samples_value, bytes + cursor, sizeof(samples_value));
    cursor += sizeof(samples_value);
    memcpy(&internalformat_value, bytes + cursor, sizeof(internalformat_value));
    cursor += sizeof(internalformat_value);
    memcpy(&width_value, bytes + cursor, sizeof(width_value));
    cursor += sizeof(width_value);
    memcpy(&height_value, bytes + cursor, sizeof(height_value));
    cursor += sizeof(height_value);
    memcpy(&fixedsamplelocations_value, bytes + cursor,
        sizeof(fixedsamplelocations_value));

    *target = target_value;
    *samples = samples_value;
    *internalformat = internalformat_value;
    *width = width_value;
    *height = height_value;
    *fixedsamplelocations = fixedsamplelocations_value;
    return 1;
}

int express_gpu_gl_discard_framebuffer_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *target,
    int32_t *num_attachments, uint32_t *attachments,
    size_t attachment_capacity)
{
    const size_t prefix_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t target_value;
    int32_t count_value;
    size_t required_bytes = 0;
    size_t i;

    if (target == NULL || num_attachments == NULL) return 0;
    *target = 0;
    *num_attachments = 0;
    if (bytes == NULL || payload_bytes < prefix_bytes) return 0;

    memcpy(&target_value, bytes, sizeof(target_value));
    memcpy(&count_value, bytes + sizeof(target_value), sizeof(count_value));

    if (count_value < 0) {
        *target = target_value;
        *num_attachments = count_value;
        return 1;
    }

    if ((size_t)count_value > attachment_capacity ||
        (count_value > 0 && attachments == NULL) ||
        !express_gpu_gl_counted_array_bytes_with_prefix(count_value,
            sizeof(uint32_t), prefix_bytes, payload_bytes, &required_bytes)) {
        return 0;
    }

    for (i = 0; i < (size_t)count_value; ++i) {
        memcpy(&attachments[i],
            bytes + prefix_bytes + i * sizeof(uint32_t),
            sizeof(attachments[i]));
    }

    *target = target_value;
    *num_attachments = count_value;
    return 1;
}

int express_gpu_gl_bind_vertex_buffer_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *bindingindex, uint32_t *buffer,
    int64_t *offset, int32_t *stride)
{
    const size_t required_bytes = 2 * sizeof(uint32_t) +
        sizeof(int64_t) + sizeof(int32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t bindingindex_value;
    uint32_t buffer_value;
    int64_t offset_value;
    int32_t stride_value;
    size_t cursor = 0;

    if (bindingindex == NULL || buffer == NULL || offset == NULL ||
        stride == NULL) {
        return 0;
    }
    *bindingindex = 0;
    *buffer = 0;
    *offset = 0;
    *stride = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&bindingindex_value, bytes + cursor, sizeof(bindingindex_value));
    cursor += sizeof(bindingindex_value);
    memcpy(&buffer_value, bytes + cursor, sizeof(buffer_value));
    cursor += sizeof(buffer_value);
    memcpy(&offset_value, bytes + cursor, sizeof(offset_value));
    cursor += sizeof(offset_value);
    memcpy(&stride_value, bytes + cursor, sizeof(stride_value));

    *bindingindex = bindingindex_value;
    *buffer = buffer_value;
    *offset = offset_value;
    *stride = stride_value;
    return 1;
}
int express_gpu_gl_bind_buffer_range_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *target,
    uint32_t *index, uint32_t *buffer, int64_t *offset, int64_t *size)
{
    const size_t required_bytes = 3 * sizeof(uint32_t) + 2 * sizeof(int64_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t target_value;
    uint32_t index_value;
    uint32_t buffer_value;
    int64_t offset_value;
    int64_t size_value;
    size_t cursor = 0;

    if (target == NULL || index == NULL || buffer == NULL ||
        offset == NULL || size == NULL) {
        return 0;
    }
    *target = 0;
    *index = 0;
    *buffer = 0;
    *offset = 0;
    *size = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&target_value, bytes + cursor, sizeof(target_value));
    cursor += sizeof(target_value);
    memcpy(&index_value, bytes + cursor, sizeof(index_value));
    cursor += sizeof(index_value);
    memcpy(&buffer_value, bytes + cursor, sizeof(buffer_value));
    cursor += sizeof(buffer_value);
    memcpy(&offset_value, bytes + cursor, sizeof(offset_value));
    cursor += sizeof(offset_value);
    memcpy(&size_value, bytes + cursor, sizeof(size_value));

    *target = target_value;
    *index = index_value;
    *buffer = buffer_value;
    *offset = offset_value;
    *size = size_value;
    return 1;
}

int express_gpu_gl_draw_arrays_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *mode, int32_t *first, int32_t *count)
{
    const size_t required_bytes = sizeof(uint32_t) + 2 * sizeof(int32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    int32_t first_value;
    int32_t count_value;

    if (mode == NULL || first == NULL || count == NULL) return 0;
    *mode = 0;
    *first = 0;
    *count = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes, sizeof(mode_value));
    memcpy(&first_value, bytes + sizeof(mode_value), sizeof(first_value));
    memcpy(&count_value, bytes + sizeof(mode_value) + sizeof(first_value),
        sizeof(count_value));

    *mode = mode_value;
    *first = first_value;
    *count = count_value;
    return 1;
}

int express_gpu_gl_draw_arrays_instanced_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *mode, int32_t *first, int32_t *count,
    int32_t *instance_count)
{
    const size_t required_bytes = sizeof(uint32_t) + 3 * sizeof(int32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    int32_t first_value;
    int32_t count_value;
    int32_t instance_count_value;

    if (mode == NULL || first == NULL || count == NULL ||
        instance_count == NULL) {
        return 0;
    }
    *mode = 0;
    *first = 0;
    *count = 0;
    *instance_count = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes, sizeof(mode_value));
    memcpy(&first_value, bytes + sizeof(mode_value), sizeof(first_value));
    memcpy(&count_value, bytes + sizeof(mode_value) + sizeof(first_value),
        sizeof(count_value));
    memcpy(&instance_count_value,
        bytes + sizeof(mode_value) + sizeof(first_value) + sizeof(count_value),
        sizeof(instance_count_value));

    *mode = mode_value;
    *first = first_value;
    *count = count_value;
    *instance_count = instance_count_value;
    return 1;
}

int express_gpu_gl_draw_buffers_payload_layout(const void *payload,
    size_t payload_bytes, int32_t *buffer_count, size_t *buffers_offset,
    size_t *required_bytes)
{
    const size_t header_bytes = sizeof(int32_t);
    const size_t element_bytes = sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    int32_t count_value;
    size_t count_size;
    size_t total_bytes;

    if (buffer_count == NULL || buffers_offset == NULL ||
        required_bytes == NULL) {
        return 0;
    }

    *buffer_count = 0;
    *buffers_offset = 0;
    *required_bytes = 0;

    if (bytes == NULL || payload_bytes < header_bytes) return 0;

    memcpy(&count_value, bytes, sizeof(count_value));
    if (count_value < 0) return 0;
    if ((size_t)count_value > (SIZE_MAX - header_bytes) / element_bytes) {
        return 0;
    }

    count_size = (size_t)count_value;
    total_bytes = header_bytes + count_size * element_bytes;
    if (total_bytes > payload_bytes) return 0;

    *buffer_count = count_value;
    *buffers_offset = header_bytes;
    *required_bytes = total_bytes;
    return 1;
}

int express_gpu_gl_program_binary_payload_layout(const void *payload,
    size_t payload_bytes, uint32_t *program, uint32_t *binary_format,
    int32_t *binary_length, size_t *binary_offset, size_t *required_bytes)
{
    const size_t header_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    uint32_t format_value;
    int32_t length_value;
    size_t total_bytes;

    if (program == NULL || binary_format == NULL || binary_length == NULL ||
        binary_offset == NULL || required_bytes == NULL) {
        return 0;
    }

    *program = 0;
    *binary_format = 0;
    *binary_length = 0;
    *binary_offset = 0;
    *required_bytes = 0;

    if (bytes == NULL || payload_bytes < header_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&format_value, bytes + sizeof(program_value), sizeof(format_value));
    memcpy(&length_value, bytes + sizeof(program_value) + sizeof(format_value),
        sizeof(length_value));

    if (length_value < 0) return 0;
    if ((size_t)length_value > SIZE_MAX - header_bytes) return 0;

    total_bytes = header_bytes + (size_t)length_value;
    if (total_bytes > payload_bytes) return 0;

    *program = program_value;
    *binary_format = format_value;
    *binary_length = length_value;
    *binary_offset = header_bytes;
    *required_bytes = total_bytes;
    return 1;
}

int express_gpu_gl_shader_binary_payload_layout(const void *payload,
    size_t payload_bytes, int32_t *shader_count, uint32_t *binary_format,
    int32_t *binary_length, size_t *shader_ids_offset, size_t *binary_offset,
    size_t *required_bytes)
{
    const size_t header_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    int32_t count_value;
    uint32_t format_value;
    int32_t length_value;
    size_t shader_bytes;
    size_t shader_end;
    size_t binary_size;
    size_t total_bytes;

    if (shader_count == NULL || binary_format == NULL ||
        binary_length == NULL || shader_ids_offset == NULL ||
        binary_offset == NULL || required_bytes == NULL) {
        return 0;
    }

    *shader_count = 0;
    *binary_format = 0;
    *binary_length = 0;
    *shader_ids_offset = 0;
    *binary_offset = 0;
    *required_bytes = 0;

    if (bytes == NULL || payload_bytes < header_bytes) return 0;

    memcpy(&count_value, bytes, sizeof(count_value));
    memcpy(&format_value, bytes + sizeof(count_value), sizeof(format_value));
    memcpy(&length_value, bytes + sizeof(count_value) + sizeof(format_value),
        sizeof(length_value));

    if (count_value < 0 || length_value < 0) return 0;

    if ((size_t)count_value > (SIZE_MAX - header_bytes) / sizeof(uint32_t)) {
        return 0;
    }
    shader_bytes = (size_t)count_value * sizeof(uint32_t);
    shader_end = header_bytes + shader_bytes;
    if ((size_t)length_value > SIZE_MAX - shader_end) return 0;

    binary_size = (size_t)length_value;
    total_bytes = shader_end + binary_size;
    if (total_bytes > payload_bytes) return 0;

    *shader_count = count_value;
    *binary_format = format_value;
    *binary_length = length_value;
    *shader_ids_offset = header_bytes;
    *binary_offset = shader_end;
    *required_bytes = total_bytes;
    return 1;
}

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

int express_gpu_gl_draw_elements_instanced_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type, int64_t *indices,
    int32_t *instance_count)
{
    const size_t required_bytes = 3 * sizeof(uint32_t) +
        sizeof(int64_t) + sizeof(int32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    int32_t count_value;
    uint32_t type_value;
    int64_t indices_value;
    int32_t instance_count_value;
    size_t offset = 0;

    if (mode == NULL || count == NULL || type == NULL ||
        indices == NULL || instance_count == NULL) {
        return 0;
    }
    *mode = 0;
    *count = 0;
    *type = 0;
    *indices = 0;
    *instance_count = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes + offset, sizeof(mode_value));
    offset += sizeof(mode_value);
    memcpy(&count_value, bytes + offset, sizeof(count_value));
    offset += sizeof(count_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));
    offset += sizeof(type_value);
    memcpy(&indices_value, bytes + offset, sizeof(indices_value));
    offset += sizeof(indices_value);
    memcpy(&instance_count_value, bytes + offset,
        sizeof(instance_count_value));

    *mode = mode_value;
    *count = count_value;
    *type = type_value;
    *indices = indices_value;
    *instance_count = instance_count_value;
    return 1;
}


int express_gpu_gl_draw_elements_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type, int64_t *indices)
{
    const size_t required_bytes = 3 * sizeof(uint32_t) + sizeof(int64_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    int32_t count_value;
    uint32_t type_value;
    int64_t indices_value;
    size_t offset = 0;

    if (mode == NULL || count == NULL || type == NULL || indices == NULL) {
        return 0;
    }
    *mode = 0;
    *count = 0;
    *type = 0;
    *indices = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes + offset, sizeof(mode_value));
    offset += sizeof(mode_value);
    memcpy(&count_value, bytes + offset, sizeof(count_value));
    offset += sizeof(count_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));
    offset += sizeof(type_value);
    memcpy(&indices_value, bytes + offset, sizeof(indices_value));

    *mode = mode_value;
    *count = count_value;
    *type = type_value;
    *indices = indices_value;
    return 1;
}


int express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type, int32_t *instance_count)
{
    const size_t required_bytes = 3 * sizeof(uint32_t) + sizeof(int32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    int32_t count_value;
    uint32_t type_value;
    int32_t instance_count_value;
    size_t offset = 0;

    if (mode == NULL || count == NULL || type == NULL ||
        instance_count == NULL) {
        return 0;
    }
    *mode = 0;
    *count = 0;
    *type = 0;
    *instance_count = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes + offset, sizeof(mode_value));
    offset += sizeof(mode_value);
    memcpy(&count_value, bytes + offset, sizeof(count_value));
    offset += sizeof(count_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));
    offset += sizeof(type_value);
    memcpy(&instance_count_value, bytes + offset, sizeof(instance_count_value));

    *mode = mode_value;
    *count = count_value;
    *type = type_value;
    *instance_count = instance_count_value;
    return 1;
}

/* Decode the fixed glDrawElements header without a bound element buffer.
 * The separate index payload remains in its original second parameter.
 */
int express_gpu_gl_draw_elements_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    int32_t *count, uint32_t *type)
{
    const size_t required_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    int32_t count_value;
    uint32_t type_value;
    size_t offset = 0;

    if (mode == NULL || count == NULL || type == NULL) {
        return 0;
    }
    *mode = 0;
    *count = 0;
    *type = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes + offset, sizeof(mode_value));
    offset += sizeof(mode_value);
    memcpy(&count_value, bytes + offset, sizeof(count_value));
    offset += sizeof(count_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));

    *mode = mode_value;
    *count = count_value;
    *type = type_value;
    return 1;
}

/* Decode the fixed glDrawRangeElements header without a bound element buffer.
 * The separate index payload remains in its original second parameter.
 */
int express_gpu_gl_draw_range_elements_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    uint32_t *start, uint32_t *end, int32_t *count, uint32_t *type)
{
    const size_t required_bytes = 4 * sizeof(uint32_t) + sizeof(int32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    uint32_t start_value;
    uint32_t end_value;
    int32_t count_value;
    uint32_t type_value;
    size_t offset = 0;

    if (mode == NULL || start == NULL || end == NULL || count == NULL ||
        type == NULL) {
        return 0;
    }
    *mode = 0;
    *start = 0;
    *end = 0;
    *count = 0;
    *type = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes + offset, sizeof(mode_value));
    offset += sizeof(mode_value);
    memcpy(&start_value, bytes + offset, sizeof(start_value));
    offset += sizeof(start_value);
    memcpy(&end_value, bytes + offset, sizeof(end_value));
    offset += sizeof(end_value);
    memcpy(&count_value, bytes + offset, sizeof(count_value));
    offset += sizeof(count_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));

    *mode = mode_value;
    *start = start_value;
    *end = end_value;
    *count = count_value;
    *type = type_value;
    return 1;
}

/* Decode the fixed bound glDrawRangeElements header:
 * mode, start, end, count, type and the 64-bit indices buffer offset.
 */
int express_gpu_gl_draw_range_elements_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *mode,
    uint32_t *start, uint32_t *end, int32_t *count, uint32_t *type,
    int64_t *indices)
{
    const size_t required_bytes = 5 * sizeof(uint32_t) + sizeof(int64_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t mode_value;
    uint32_t start_value;
    uint32_t end_value;
    int32_t count_value;
    uint32_t type_value;
    int64_t indices_value;
    size_t offset = 0;

    if (mode == NULL || start == NULL || end == NULL || count == NULL ||
        type == NULL || indices == NULL) {
        return 0;
    }
    *mode = 0;
    *start = 0;
    *end = 0;
    *count = 0;
    *type = 0;
    *indices = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&mode_value, bytes + offset, sizeof(mode_value));
    offset += sizeof(mode_value);
    memcpy(&start_value, bytes + offset, sizeof(start_value));
    offset += sizeof(start_value);
    memcpy(&end_value, bytes + offset, sizeof(end_value));
    offset += sizeof(end_value);
    memcpy(&count_value, bytes + offset, sizeof(count_value));
    offset += sizeof(count_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));
    offset += sizeof(type_value);
    memcpy(&indices_value, bytes + offset, sizeof(indices_value));

    *mode = mode_value;
    *start = start_value;
    *end = end_value;
    *count = count_value;
    *type = type_value;
    *indices = indices_value;
    return 1;
}

/* Decode the fixed glVertexAttribPointer-with-bound header:
 * GLuint index, GLint size, GLenum type, GLboolean normalized in a four-byte
 * slot, GLsizei stride and the 64-bit GLintptr pointer offset.
 */
int express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, uint8_t *normalized, int32_t *stride,
    int64_t *pointer)
{
    const size_t required_bytes = 3 * sizeof(uint32_t) + sizeof(uint32_t) +
        sizeof(int32_t) + sizeof(int64_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t index_value;
    int32_t size_value;
    uint32_t type_value;
    uint8_t normalized_value;
    int32_t stride_value;
    int64_t pointer_value;
    size_t offset = 0;

    if (index == NULL || size == NULL || type == NULL ||
        normalized == NULL || stride == NULL || pointer == NULL) {
        return 0;
    }
    *index = 0;
    *size = 0;
    *type = 0;
    *normalized = 0;
    *stride = 0;
    *pointer = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&index_value, bytes + offset, sizeof(index_value));
    offset += sizeof(index_value);
    memcpy(&size_value, bytes + offset, sizeof(size_value));
    offset += sizeof(size_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));
    offset += sizeof(type_value);
    memcpy(&normalized_value, bytes + offset, sizeof(normalized_value));
    offset += sizeof(uint32_t);
    memcpy(&stride_value, bytes + offset, sizeof(stride_value));
    offset += sizeof(stride_value);
    memcpy(&pointer_value, bytes + offset, sizeof(pointer_value));

    *index = index_value;
    *size = size_value;
    *type = type_value;
    *normalized = normalized_value;
    *stride = stride_value;
    *pointer = pointer_value;
    return 1;
}


/* Decode the fixed glVertexAttribPointer offset header:
 * GLuint index, GLuint size, GLenum type, GLboolean normalized in a four-byte
 * slot, GLsizei stride, GLuint parent-buffer index and 64-bit GLintptr offset.
 */
int express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    uint32_t *size, uint32_t *type, uint8_t *normalized, int32_t *stride,
    uint32_t *index_father, int64_t *offset)
{
    const size_t required_bytes = 6 * sizeof(uint32_t) + sizeof(int64_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t index_value;
    uint32_t size_value;
    uint32_t type_value;
    uint8_t normalized_value;
    int32_t stride_value;
    uint32_t index_father_value;
    int64_t offset_value;
    size_t cursor = 0;

    if (index == NULL || size == NULL || type == NULL ||
        normalized == NULL || stride == NULL || index_father == NULL ||
        offset == NULL) {
        return 0;
    }
    *index = 0;
    *size = 0;
    *type = 0;
    *normalized = 0;
    *stride = 0;
    *index_father = 0;
    *offset = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&index_value, bytes + cursor, sizeof(index_value));
    cursor += sizeof(index_value);
    memcpy(&size_value, bytes + cursor, sizeof(size_value));
    cursor += sizeof(size_value);
    memcpy(&type_value, bytes + cursor, sizeof(type_value));
    cursor += sizeof(type_value);
    memcpy(&normalized_value, bytes + cursor, sizeof(normalized_value));
    cursor += sizeof(uint32_t);
    memcpy(&stride_value, bytes + cursor, sizeof(stride_value));
    cursor += sizeof(stride_value);
    memcpy(&index_father_value, bytes + cursor, sizeof(index_father_value));
    cursor += sizeof(index_father_value);
    memcpy(&offset_value, bytes + cursor, sizeof(offset_value));

    *index = index_value;
    *size = size_value;
    *type = type_value;
    *normalized = normalized_value;
    *stride = stride_value;
    *index_father = index_father_value;
    *offset = offset_value;
    return 1;
}


/* Decode the fixed glVertexAttribIPointer-with-bound header:
 * GLuint index, GLint size, GLenum type, GLsizei stride and the complete
 * 64-bit GLintptr pointer offset.
 */
int express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, int32_t *stride, int64_t *pointer)
{
    const size_t required_bytes = 4 * sizeof(uint32_t) + sizeof(int64_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t index_value;
    int32_t size_value;
    uint32_t type_value;
    int32_t stride_value;
    int64_t pointer_value;
    size_t offset = 0;

    if (index == NULL || size == NULL || type == NULL || stride == NULL ||
        pointer == NULL) {
        return 0;
    }
    *index = 0;
    *size = 0;
    *type = 0;
    *stride = 0;
    *pointer = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&index_value, bytes + offset, sizeof(index_value));
    offset += sizeof(index_value);
    memcpy(&size_value, bytes + offset, sizeof(size_value));
    offset += sizeof(size_value);
    memcpy(&type_value, bytes + offset, sizeof(type_value));
    offset += sizeof(type_value);
    memcpy(&stride_value, bytes + offset, sizeof(stride_value));
    offset += sizeof(stride_value);
    memcpy(&pointer_value, bytes + offset, sizeof(pointer_value));

    *index = index_value;
    *size = size_value;
    *type = type_value;
    *stride = stride_value;
    *pointer = pointer_value;
    return 1;
}


/* Decode the fixed glVertexAttribIPointer offset header:
 * GLuint index, GLint size, GLenum type, GLsizei stride, parent-buffer index
 * and the complete 64-bit GLintptr offset.
 */
int express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, int32_t *stride,
    uint32_t *index_father, int64_t *offset)
{
    const size_t required_bytes = 5 * sizeof(uint32_t) + sizeof(int64_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t index_value;
    int32_t size_value;
    uint32_t type_value;
    int32_t stride_value;
    uint32_t index_father_value;
    int64_t offset_value;
    size_t cursor = 0;

    if (index == NULL || size == NULL || type == NULL || stride == NULL ||
        index_father == NULL || offset == NULL) {
        return 0;
    }
    *index = 0;
    *size = 0;
    *type = 0;
    *stride = 0;
    *index_father = 0;
    *offset = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&index_value, bytes + cursor, sizeof(index_value));
    cursor += sizeof(index_value);
    memcpy(&size_value, bytes + cursor, sizeof(size_value));
    cursor += sizeof(size_value);
    memcpy(&type_value, bytes + cursor, sizeof(type_value));
    cursor += sizeof(type_value);
    memcpy(&stride_value, bytes + cursor, sizeof(stride_value));
    cursor += sizeof(stride_value);
    memcpy(&index_father_value, bytes + cursor, sizeof(index_father_value));
    cursor += sizeof(index_father_value);
    memcpy(&offset_value, bytes + cursor, sizeof(offset_value));

    *index = index_value;
    *size = size_value;
    *type = type_value;
    *stride = stride_value;
    *index_father = index_father_value;
    *offset = offset_value;
    return 1;
}


/* Decode the fixed glVertexAttribPointer-without-bound header:
 * GLuint index, GLint size, GLenum type, GLboolean normalized in a four-byte
 * slot, GLsizei stride, GLuint data offset and GLuint data length.
 * The vertex-data bytes remain in the separate second call parameter.
 */
int express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, uint8_t *normalized, int32_t *stride,
    uint32_t *data_offset, uint32_t *data_length)
{
    const size_t required_bytes = 7 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t index_value;
    int32_t size_value;
    uint32_t type_value;
    uint8_t normalized_value;
    int32_t stride_value;
    uint32_t data_offset_value;
    uint32_t data_length_value;
    size_t cursor = 0;

    if (index == NULL || size == NULL || type == NULL ||
        normalized == NULL || stride == NULL || data_offset == NULL ||
        data_length == NULL) {
        return 0;
    }
    *index = 0;
    *size = 0;
    *type = 0;
    *normalized = 0;
    *stride = 0;
    *data_offset = 0;
    *data_length = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&index_value, bytes + cursor, sizeof(index_value));
    cursor += sizeof(index_value);
    memcpy(&size_value, bytes + cursor, sizeof(size_value));
    cursor += sizeof(size_value);
    memcpy(&type_value, bytes + cursor, sizeof(type_value));
    cursor += sizeof(type_value);
    memcpy(&normalized_value, bytes + cursor, sizeof(normalized_value));
    cursor += sizeof(uint32_t);
    memcpy(&stride_value, bytes + cursor, sizeof(stride_value));
    cursor += sizeof(stride_value);
    memcpy(&data_offset_value, bytes + cursor, sizeof(data_offset_value));
    cursor += sizeof(data_offset_value);
    memcpy(&data_length_value, bytes + cursor, sizeof(data_length_value));

    *index = index_value;
    *size = size_value;
    *type = type_value;
    *normalized = normalized_value;
    *stride = stride_value;
    *data_offset = data_offset_value;
    *data_length = data_length_value;
    return 1;
}


int express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *index,
    int32_t *size, uint32_t *type, int32_t *stride,
    uint32_t *data_offset, uint32_t *data_length)
{
    const size_t required_bytes = 6 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t index_value;
    int32_t size_value;
    uint32_t type_value;
    int32_t stride_value;
    uint32_t data_offset_value;
    uint32_t data_length_value;
    size_t cursor = 0;

    if (index == NULL || size == NULL || type == NULL || stride == NULL ||
        data_offset == NULL || data_length == NULL) {
        return 0;
    }
    *index = 0;
    *size = 0;
    *type = 0;
    *stride = 0;
    *data_offset = 0;
    *data_length = 0;

    /* Any bytes after this fixed header belong to descriptor capacity only. */
    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&index_value, bytes + cursor, sizeof(index_value));
    cursor += sizeof(index_value);
    memcpy(&size_value, bytes + cursor, sizeof(size_value));
    cursor += sizeof(size_value);
    memcpy(&type_value, bytes + cursor, sizeof(type_value));
    cursor += sizeof(type_value);
    memcpy(&stride_value, bytes + cursor, sizeof(stride_value));
    cursor += sizeof(stride_value);
    memcpy(&data_offset_value, bytes + cursor, sizeof(data_offset_value));
    cursor += sizeof(data_offset_value);
    memcpy(&data_length_value, bytes + cursor, sizeof(data_length_value));

    *index = index_value;
    *size = size_value;
    *type = type_value;
    *stride = stride_value;
    *data_offset = data_offset_value;
    *data_length = data_length_value;
    return 1;
}


int express_gpu_gl_vertex_attrib_format_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *attribindex,
    int32_t *size, uint32_t *type, uint8_t *normalized,
    uint32_t *relativeoffset)
{
    const size_t required_bytes = 3 * sizeof(uint32_t) +
        sizeof(uint8_t) + sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t attribindex_value;
    int32_t size_value;
    uint32_t type_value;
    uint8_t normalized_value;
    uint32_t relativeoffset_value;
    size_t cursor = 0;

    if (attribindex == NULL || size == NULL || type == NULL ||
        normalized == NULL || relativeoffset == NULL) {
        return 0;
    }
    *attribindex = 0;
    *size = 0;
    *type = 0;
    *normalized = 0;
    *relativeoffset = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&attribindex_value, bytes + cursor, sizeof(attribindex_value));
    cursor += sizeof(attribindex_value);
    memcpy(&size_value, bytes + cursor, sizeof(size_value));
    cursor += sizeof(size_value);
    memcpy(&type_value, bytes + cursor, sizeof(type_value));
    cursor += sizeof(type_value);
    memcpy(&normalized_value, bytes + cursor, sizeof(normalized_value));
    cursor += sizeof(normalized_value);
    memcpy(&relativeoffset_value, bytes + cursor, sizeof(relativeoffset_value));

    *attribindex = attribindex_value;
    *size = size_value;
    *type = type_value;
    *normalized = normalized_value;
    *relativeoffset = relativeoffset_value;
    return 1;
}


int express_gpu_gl_vertex_attrib_iformat_header_decode(
    const void *payload, size_t payload_bytes, uint32_t *attribindex,
    int32_t *size, uint32_t *type, uint32_t *relativeoffset)
{
    const size_t required_bytes = 4 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t attribindex_value;
    int32_t size_value;
    uint32_t type_value;
    uint32_t relativeoffset_value;
    size_t cursor = 0;

    if (attribindex == NULL || size == NULL || type == NULL ||
        relativeoffset == NULL) {
        return 0;
    }
    *attribindex = 0;
    *size = 0;
    *type = 0;
    *relativeoffset = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&attribindex_value, bytes + cursor, sizeof(attribindex_value));
    cursor += sizeof(attribindex_value);
    memcpy(&size_value, bytes + cursor, sizeof(size_value));
    cursor += sizeof(size_value);
    memcpy(&type_value, bytes + cursor, sizeof(type_value));
    cursor += sizeof(type_value);
    memcpy(&relativeoffset_value, bytes + cursor, sizeof(relativeoffset_value));

    *attribindex = attribindex_value;
    *size = size_value;
    *type = type_value;
    *relativeoffset = relativeoffset_value;
    return 1;
}

int express_gpu_gl_bind_framebuffer_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *target, uint32_t *framebuffer)
{
    const size_t required_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t target_value;
    uint32_t framebuffer_value;

    if (target == NULL || framebuffer == NULL) return 0;
    *target = 0;
    *framebuffer = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&target_value, bytes, sizeof(target_value));
    memcpy(&framebuffer_value, bytes + sizeof(target_value),
        sizeof(framebuffer_value));

    *target = target_value;
    *framebuffer = framebuffer_value;
    return 1;
}

int express_gpu_gl_bind_sampler_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *unit, uint32_t *sampler)
{
    const size_t required_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t unit_value;
    uint32_t sampler_value;

    if (unit == NULL || sampler == NULL) return 0;
    *unit = 0;
    *sampler = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&unit_value, bytes, sizeof(unit_value));
    memcpy(&sampler_value, bytes + sizeof(unit_value), sizeof(sampler_value));

    *unit = unit_value;
    *sampler = sampler_value;
    return 1;
}

int express_gpu_gl_bind_renderbuffer_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *target, uint32_t *renderbuffer)
{
    const size_t required_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t target_value;
    uint32_t renderbuffer_value;

    if (target == NULL || renderbuffer == NULL) return 0;
    *target = 0;
    *renderbuffer = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&target_value, bytes, sizeof(target_value));
    memcpy(&renderbuffer_value, bytes + sizeof(target_value),
        sizeof(renderbuffer_value));

    *target = target_value;
    *renderbuffer = renderbuffer_value;
    return 1;
}

int express_gpu_gl_bind_texture_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *target, uint32_t *texture)
{
    const size_t required_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t target_value;
    uint32_t texture_value;

    if (target == NULL || texture == NULL) return 0;
    *target = 0;
    *texture = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&target_value, bytes, sizeof(target_value));
    memcpy(&texture_value, bytes + sizeof(target_value), sizeof(texture_value));

    *target = target_value;
    *texture = texture_value;
    return 1;
}

int express_gpu_gl_three_uint_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *first, uint32_t *second, uint32_t *third)
{
    const size_t required_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t first_value;
    uint32_t second_value;
    uint32_t third_value;

    if (first == NULL || second == NULL || third == NULL) return 0;
    *first = 0;
    *second = 0;
    *third = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&first_value, bytes, sizeof(first_value));
    memcpy(&second_value, bytes + sizeof(first_value), sizeof(second_value));
    memcpy(&third_value, bytes + sizeof(first_value) + sizeof(second_value),
        sizeof(third_value));

    *first = first_value;
    *second = second_value;
    *third = third_value;
    return 1;
}

/* Validate two packed GLenum fields and a typed pname-sized value array. */
int express_gpu_gl_enum_enum_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    uint32_t *first_enum, uint32_t *pname, size_t *values_offset,
    size_t *required_bytes)
{
    const size_t prefix_bytes = 2 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t first_enum_value;
    uint32_t pname_value;
    size_t total_bytes;

    if (first_enum == NULL || pname == NULL || values_offset == NULL ||
        required_bytes == NULL) return 0;
    *first_enum = 0;
    *pname = 0;
    *values_offset = 0;
    *required_bytes = 0;

    if (bytes == NULL || payload_bytes < prefix_bytes ||
        (element_size != sizeof(uint32_t) && element_size != sizeof(float)) ||
        value_count > (SIZE_MAX - prefix_bytes) / element_size) return 0;

    total_bytes = prefix_bytes + value_count * element_size;
    if (total_bytes > payload_bytes) return 0;

    memcpy(&first_enum_value, bytes, sizeof(first_enum_value));
    memcpy(&pname_value, bytes + sizeof(first_enum_value), sizeof(pname_value));
    *first_enum = first_enum_value;
    *pname = pname_value;
    *values_offset = prefix_bytes;
    *required_bytes = total_bytes;
    return 1;
}

/* Backward-compatible texture-parameter name for existing host contracts. */
int express_gpu_gl_texture_parameter_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    uint32_t *target, uint32_t *pname, size_t *values_offset,
    size_t *required_bytes)
{
    return express_gpu_gl_enum_enum_vector_payload_layout(payload,
        payload_bytes, element_size, value_count, target, pname,
        values_offset, required_bytes);
}

/* Validate one GLenum followed by a fixed-width GLfixed vector. */
int express_gpu_gl_enum_fixed_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t value_count, uint32_t *enum_value,
    size_t *values_offset, size_t *required_bytes)
{
    const size_t prefix_bytes = sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t enum_copy;
    size_t total_bytes;

    if (enum_value == NULL || values_offset == NULL || required_bytes == NULL) {
        return 0;
    }
    *enum_value = 0;
    *values_offset = 0;
    *required_bytes = 0;

    if (bytes == NULL || value_count == 0 ||
        value_count > (SIZE_MAX - prefix_bytes) / sizeof(uint32_t)) {
        return 0;
    }

    total_bytes = prefix_bytes + value_count * sizeof(uint32_t);
    if (total_bytes > payload_bytes) return 0;

    memcpy(&enum_copy, bytes, sizeof(enum_copy));
    *enum_value = enum_copy;
    *values_offset = prefix_bytes;
    *required_bytes = total_bytes;
    return 1;
}

/* Validate an unprefixed fixed-width vector, ignoring descriptor tail bytes. */
int express_gpu_gl_fixed_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    size_t *required_bytes)
{
    const unsigned char *bytes = (const unsigned char *)payload;
    size_t total_bytes;

    if (required_bytes == NULL) return 0;
    *required_bytes = 0;

    if (bytes == NULL || element_size != sizeof(uint32_t) ||
        value_count == 0 || value_count > SIZE_MAX / element_size) {
        return 0;
    }

    total_bytes = value_count * element_size;
    if (total_bytes > payload_bytes) return 0;

    *required_bytes = total_bytes;
    return 1;
}

/* Validate a packed GLenum pname followed by a fixed-size value array. */
int express_gpu_gl_enum_vector_payload_layout(const void *payload,
    size_t payload_bytes, size_t element_size, size_t value_count,
    uint32_t *pname, size_t *values_offset, size_t *required_bytes)
{
    const size_t prefix_bytes = sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t pname_value;
    size_t total_bytes;

    if (pname == NULL || values_offset == NULL || required_bytes == NULL) {
        return 0;
    }
    *pname = 0;
    *values_offset = 0;
    *required_bytes = 0;

    if (bytes == NULL || payload_bytes < prefix_bytes ||
        (element_size != sizeof(uint32_t) && element_size != sizeof(float)) ||
        value_count > (SIZE_MAX - prefix_bytes) / element_size) {
        return 0;
    }

    total_bytes = prefix_bytes + value_count * element_size;
    if (total_bytes > payload_bytes) return 0;

    memcpy(&pname_value, bytes, sizeof(pname_value));
    *pname = pname_value;
    *values_offset = prefix_bytes;
    *required_bytes = total_bytes;
    return 1;
}

/* Return the pname-sized value count used by glTexGenxvOES. The mode pname
 * carries one fixed value; object-plane and eye-plane pnames carry four.
 * Keep the host's historical one-value fallback for unknown pnames so the GL
 * implementation can report the normal invalid-enum error.
 */
int express_gpu_gl_tex_gen_value_count(uint32_t pname, size_t *value_count)
{
    if (value_count == NULL) return 0;
    *value_count = 0;

    switch (pname) {
    case UINT32_C(0x2501): /* GL_OBJECT_PLANE */
    case UINT32_C(0x2502): /* GL_EYE_PLANE */
        *value_count = 4;
        break;
    case UINT32_C(0x2500): /* GL_TEXTURE_GEN_MODE_OES */
    default:
        *value_count = 1;
        break;
    }

    return 1;
}

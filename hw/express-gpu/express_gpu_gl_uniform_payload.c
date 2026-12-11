#include "express-gpu/express_gpu_gl_uniform_payload.h"
#include "glad/glad.h"

#include <string.h>

int express_gpu_gl_vertex_attrib_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes)
{
    int32_t component_count = 1;

    if (required_bytes == NULL) return 0;
    *required_bytes = 0;

    switch (pname) {
    case GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING:
    case GL_VERTEX_ATTRIB_ARRAY_ENABLED:
    case GL_VERTEX_ATTRIB_ARRAY_SIZE:
    case GL_VERTEX_ATTRIB_ARRAY_STRIDE:
    case GL_VERTEX_ATTRIB_ARRAY_TYPE:
    case GL_VERTEX_ATTRIB_ARRAY_NORMALIZED:
    case GL_VERTEX_ATTRIB_ARRAY_INTEGER:
    case GL_VERTEX_ATTRIB_ARRAY_LONG:
    case GL_VERTEX_ATTRIB_ARRAY_DIVISOR:
    case GL_VERTEX_ATTRIB_BINDING:
    case GL_VERTEX_ATTRIB_RELATIVE_OFFSET:
        break;
    case GL_CURRENT_VERTEX_ATTRIB:
        component_count = 4;
        break;
    default:
        return 0;
    }

    if (element_size != sizeof(GLfloat) &&
        element_size != sizeof(GLint) &&
        element_size != sizeof(GLuint)) {
        return 0;
    }

    return express_gpu_gl_counted_array_bytes(component_count, element_size,
        available_bytes, required_bytes);
}

int express_gpu_gl_buffer_parameter_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes)
{
    int supported = 0;
    int supports_64bit = 0;

    if (required_bytes == NULL) return 0;
    *required_bytes = 0;

    switch (pname) {
    case GL_BUFFER_SIZE:
        supported = 1;
        supports_64bit = 1;
        break;
    case GL_BUFFER_USAGE:
    case GL_BUFFER_ACCESS:
    case GL_BUFFER_MAPPED:
    case GL_BUFFER_ACCESS_FLAGS:
    case GL_BUFFER_IMMUTABLE_STORAGE:
    case GL_BUFFER_STORAGE_FLAGS:
        supported = 1;
        break;
    case GL_BUFFER_MAP_LENGTH:
    case GL_BUFFER_MAP_OFFSET:
        supported = 1;
        supports_64bit = 1;
        break;
    default:
        return 0;
    }

    if (!supported ||
        (element_size != sizeof(int32_t) &&
         element_size != sizeof(int64_t)) ||
        (element_size == sizeof(int64_t) && !supports_64bit)) {
        return 0;
    }

    return express_gpu_gl_counted_array_bytes(1, element_size,
        available_bytes, required_bytes);
}

int express_gpu_gl_uniform_component_count(uint32_t uniform_type,
    size_t *component_count)
{
    if (component_count == NULL) return 0;
    *component_count = 0;

    switch (uniform_type) {
    case GL_FLOAT:
    case GL_INT:
    case GL_UNSIGNED_INT:
    case GL_BOOL:
    case GL_DOUBLE:
    case GL_FLOAT16_NV:
    case GL_INT8_NV:
    case GL_INT16_NV:
    case GL_INT64_NV:
    case GL_UNSIGNED_INT8_NV:
    case GL_UNSIGNED_INT16_NV:
    case GL_UNSIGNED_INT64_NV:
    case GL_UNSIGNED_INT_ATOMIC_COUNTER:
    case GL_SAMPLER_1D:
    case GL_SAMPLER_2D:
    case GL_SAMPLER_3D:
    case GL_SAMPLER_CUBE:
    case GL_SAMPLER_1D_SHADOW:
    case GL_SAMPLER_2D_SHADOW:
    case GL_SAMPLER_2D_RECT:
    case GL_SAMPLER_2D_RECT_SHADOW:
    case GL_SAMPLER_1D_ARRAY:
    case GL_SAMPLER_2D_ARRAY:
    case GL_SAMPLER_1D_ARRAY_SHADOW:
    case GL_SAMPLER_2D_ARRAY_SHADOW:
    case GL_SAMPLER_CUBE_SHADOW:
    case GL_SAMPLER_BUFFER:
    case GL_SAMPLER_2D_MULTISAMPLE:
    case GL_SAMPLER_2D_MULTISAMPLE_ARRAY:
    case GL_SAMPLER_CUBE_MAP_ARRAY:
    case GL_SAMPLER_CUBE_MAP_ARRAY_SHADOW:
    case GL_SAMPLER_EXTERNAL_OES:
    case GL_SAMPLER_EXTERNAL_2D_Y2Y_EXT:
    case GL_SAMPLER_RENDERBUFFER_NV:
    case GL_INT_SAMPLER_1D:
    case GL_INT_SAMPLER_2D:
    case GL_INT_SAMPLER_3D:
    case GL_INT_SAMPLER_CUBE:
    case GL_INT_SAMPLER_2D_RECT:
    case GL_INT_SAMPLER_1D_ARRAY:
    case GL_INT_SAMPLER_2D_ARRAY:
    case GL_INT_SAMPLER_BUFFER:
    case GL_INT_SAMPLER_2D_MULTISAMPLE:
    case GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY:
    case GL_INT_SAMPLER_CUBE_MAP_ARRAY:
    case GL_INT_SAMPLER_RENDERBUFFER_NV:
    case GL_UNSIGNED_INT_SAMPLER_1D:
    case GL_UNSIGNED_INT_SAMPLER_2D:
    case GL_UNSIGNED_INT_SAMPLER_3D:
    case GL_UNSIGNED_INT_SAMPLER_CUBE:
    case GL_UNSIGNED_INT_SAMPLER_2D_RECT:
    case GL_UNSIGNED_INT_SAMPLER_1D_ARRAY:
    case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
    case GL_UNSIGNED_INT_SAMPLER_BUFFER:
    case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE:
    case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY:
    case GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY:
    case GL_UNSIGNED_INT_SAMPLER_RENDERBUFFER_NV:
    case GL_IMAGE_1D:
    case GL_IMAGE_2D:
    case GL_IMAGE_3D:
    case GL_IMAGE_2D_RECT:
    case GL_IMAGE_CUBE:
    case GL_IMAGE_BUFFER:
    case GL_IMAGE_1D_ARRAY:
    case GL_IMAGE_2D_ARRAY:
    case GL_IMAGE_CUBE_MAP_ARRAY:
    case GL_IMAGE_2D_MULTISAMPLE:
    case GL_IMAGE_2D_MULTISAMPLE_ARRAY:
    case GL_INT_IMAGE_1D:
    case GL_INT_IMAGE_2D:
    case GL_INT_IMAGE_3D:
    case GL_INT_IMAGE_2D_RECT:
    case GL_INT_IMAGE_CUBE:
    case GL_INT_IMAGE_BUFFER:
    case GL_INT_IMAGE_1D_ARRAY:
    case GL_INT_IMAGE_2D_ARRAY:
    case GL_INT_IMAGE_CUBE_MAP_ARRAY:
    case GL_INT_IMAGE_2D_MULTISAMPLE:
    case GL_INT_IMAGE_2D_MULTISAMPLE_ARRAY:
    case GL_UNSIGNED_INT_IMAGE_1D:
    case GL_UNSIGNED_INT_IMAGE_2D:
    case GL_UNSIGNED_INT_IMAGE_3D:
    case GL_UNSIGNED_INT_IMAGE_2D_RECT:
    case GL_UNSIGNED_INT_IMAGE_CUBE:
    case GL_UNSIGNED_INT_IMAGE_BUFFER:
    case GL_UNSIGNED_INT_IMAGE_1D_ARRAY:
    case GL_UNSIGNED_INT_IMAGE_2D_ARRAY:
    case GL_UNSIGNED_INT_IMAGE_CUBE_MAP_ARRAY:
    case GL_UNSIGNED_INT_IMAGE_2D_MULTISAMPLE:
    case GL_UNSIGNED_INT_IMAGE_2D_MULTISAMPLE_ARRAY:
        *component_count = 1;
        return 1;
    case GL_FLOAT_VEC2:
    case GL_INT_VEC2:
    case GL_UNSIGNED_INT_VEC2:
    case GL_BOOL_VEC2:
    case GL_DOUBLE_VEC2:
    case GL_FLOAT16_VEC2_NV:
    case GL_INT8_VEC2_NV:
    case GL_INT16_VEC2_NV:
    case GL_INT64_VEC2_NV:
    case GL_UNSIGNED_INT8_VEC2_NV:
    case GL_UNSIGNED_INT16_VEC2_NV:
    case GL_UNSIGNED_INT64_VEC2_NV:
        *component_count = 2;
        return 1;
    case GL_FLOAT_VEC3:
    case GL_INT_VEC3:
    case GL_UNSIGNED_INT_VEC3:
    case GL_BOOL_VEC3:
    case GL_DOUBLE_VEC3:
    case GL_FLOAT16_VEC3_NV:
    case GL_INT8_VEC3_NV:
    case GL_INT16_VEC3_NV:
    case GL_INT64_VEC3_NV:
    case GL_UNSIGNED_INT8_VEC3_NV:
    case GL_UNSIGNED_INT16_VEC3_NV:
    case GL_UNSIGNED_INT64_VEC3_NV:
        *component_count = 3;
        return 1;
    case GL_FLOAT_VEC4:
    case GL_INT_VEC4:
    case GL_UNSIGNED_INT_VEC4:
    case GL_BOOL_VEC4:
    case GL_DOUBLE_VEC4:
    case GL_FLOAT16_VEC4_NV:
    case GL_INT8_VEC4_NV:
    case GL_INT16_VEC4_NV:
    case GL_INT64_VEC4_NV:
    case GL_UNSIGNED_INT8_VEC4_NV:
    case GL_UNSIGNED_INT16_VEC4_NV:
    case GL_UNSIGNED_INT64_VEC4_NV:
        *component_count = 4;
        return 1;
    case GL_FLOAT_MAT2:
    case GL_DOUBLE_MAT2:
    case GL_FLOAT16_MAT2_AMD:
        *component_count = 4;
        return 1;
    case GL_FLOAT_MAT3:
    case GL_DOUBLE_MAT3:
    case GL_FLOAT16_MAT3_AMD:
        *component_count = 9;
        return 1;
    case GL_FLOAT_MAT4:
    case GL_DOUBLE_MAT4:
    case GL_FLOAT16_MAT4_AMD:
        *component_count = 16;
        return 1;
    case GL_FLOAT_MAT2x3:
    case GL_FLOAT_MAT3x2:
    case GL_DOUBLE_MAT2x3:
    case GL_DOUBLE_MAT3x2:
    case GL_FLOAT16_MAT2x3_AMD:
    case GL_FLOAT16_MAT3x2_AMD:
        *component_count = 6;
        return 1;
    case GL_FLOAT_MAT2x4:
    case GL_FLOAT_MAT4x2:
    case GL_DOUBLE_MAT2x4:
    case GL_DOUBLE_MAT4x2:
    case GL_FLOAT16_MAT2x4_AMD:
    case GL_FLOAT16_MAT4x2_AMD:
        *component_count = 8;
        return 1;
    case GL_FLOAT_MAT3x4:
    case GL_FLOAT_MAT4x3:
    case GL_DOUBLE_MAT3x4:
    case GL_DOUBLE_MAT4x3:
    case GL_FLOAT16_MAT3x4_AMD:
    case GL_FLOAT16_MAT4x3_AMD:
        *component_count = 12;
        return 1;
    default:
        return 0;
    }
}


int express_gpu_gl_program_uniform_fv_payload_required_bytes(
    const void *header, size_t header_bytes, size_t components,
    size_t *required_bytes)
{
    const size_t fixed_header_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)header;
    int32_t count_value = 0;
    size_t value_bytes;

    if (required_bytes != NULL) *required_bytes = 0;
    if (bytes == NULL || required_bytes == NULL ||
        header_bytes < fixed_header_bytes || components == 0 || components > 4 ||
        components > ((size_t)-1) / sizeof(uint32_t)) {
        return 0;
    }

    memcpy(&count_value, bytes + 2 * sizeof(uint32_t), sizeof(count_value));
    value_bytes = components * sizeof(uint32_t);
    return express_gpu_gl_counted_array_bytes_with_prefix(count_value,
        value_bytes, fixed_header_bytes, (size_t)-1, required_bytes);
}

int express_gpu_gl_program_uniform_fv_payload_layout(
    const void *payload, size_t payload_bytes, size_t components,
    uint32_t *program, int32_t *location, int32_t *count,
    size_t *required_bytes)
{
    const size_t header_bytes = 3 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    int32_t count_value;
    size_t value_bytes;
    size_t total_bytes;

    if (program != NULL) *program = 0;
    if (location != NULL) *location = 0;
    if (count != NULL) *count = 0;
    if (required_bytes != NULL) *required_bytes = 0;

    if (bytes == NULL || program == NULL || location == NULL ||
        count == NULL || required_bytes == NULL ||
        payload_bytes < header_bytes || components == 0 || components > 4 ||
        components > ((size_t)-1) / sizeof(uint32_t)) {
        return 0;
    }

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(uint32_t),
        sizeof(location_value));
    memcpy(&count_value, bytes + 2 * sizeof(uint32_t),
        sizeof(count_value));

    value_bytes = components * sizeof(uint32_t);
    if (!express_gpu_gl_counted_array_bytes_with_prefix(count_value,
            value_bytes, header_bytes, payload_bytes, &total_bytes)) {
        return 0;
    }

    *program = program_value;
    *location = location_value;
    *count = count_value;
    *required_bytes = total_bytes;
    return 1;
}

int express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
    const void *header, size_t header_bytes, size_t components,
    size_t *required_bytes)
{
    const size_t fixed_header_bytes = 4 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)header;
    int32_t count_value = 0;
    size_t value_bytes;

    if (required_bytes != NULL) *required_bytes = 0;
    if (bytes == NULL || required_bytes == NULL ||
        header_bytes < fixed_header_bytes || components == 0 ||
        components > 16 ||
        components > ((size_t)-1) / sizeof(uint32_t)) {
        return 0;
    }

    memcpy(&count_value, bytes + 2 * sizeof(uint32_t), sizeof(count_value));
    value_bytes = components * sizeof(uint32_t);
    return express_gpu_gl_counted_array_bytes_with_prefix(count_value,
        value_bytes, fixed_header_bytes, (size_t)-1, required_bytes);
}

int express_gpu_gl_program_uniform_matrix_fv_payload_layout(
    const void *payload, size_t payload_bytes, size_t components,
    uint32_t *program, int32_t *location, int32_t *count,
    uint8_t *transpose, size_t *required_bytes)
{
    const size_t header_bytes = 4 * sizeof(uint32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t location_value;
    int32_t count_value;
    uint8_t transpose_value;
    size_t value_bytes;
    size_t total_bytes;

    if (program != NULL) *program = 0;
    if (location != NULL) *location = 0;
    if (count != NULL) *count = 0;
    if (transpose != NULL) *transpose = 0;
    if (required_bytes != NULL) *required_bytes = 0;

    if (bytes == NULL || program == NULL || location == NULL ||
        count == NULL || transpose == NULL || required_bytes == NULL ||
        payload_bytes < header_bytes || components == 0 || components > 16 ||
        components > ((size_t)-1) / sizeof(uint32_t)) {
        return 0;
    }

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&location_value, bytes + sizeof(uint32_t),
        sizeof(location_value));
    memcpy(&count_value, bytes + 2 * sizeof(uint32_t),
        sizeof(count_value));
    memcpy(&transpose_value, bytes + 3 * sizeof(uint32_t),
        sizeof(transpose_value));

    value_bytes = components * sizeof(uint32_t);
    if (!express_gpu_gl_counted_array_bytes_with_prefix(count_value,
            value_bytes, header_bytes, payload_bytes, &total_bytes)) {
        return 0;
    }

    *program = program_value;
    *location = location_value;
    *count = count_value;
    *transpose = transpose_value;
    *required_bytes = total_bytes;
    return 1;
}

int express_gpu_gl_counted_array_bytes_with_prefix(
    int32_t count, size_t element_size, size_t prefix_bytes,
    size_t available_bytes, size_t *required_bytes)
{
    size_t max_size = (size_t)-1;
    size_t array_bytes;
    size_t total_bytes;

    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (count < 0 || element_size == 0 ||
        (size_t)count > (max_size - prefix_bytes) / element_size) return 0;

    array_bytes = (size_t)count * element_size;
    total_bytes = prefix_bytes + array_bytes;
    if (total_bytes > available_bytes) return 0;

    *required_bytes = total_bytes;
    return 1;
}

int express_gpu_gl_counted_array_bytes(
    int32_t count, size_t element_size, size_t available_bytes,
    size_t *required_bytes)
{
    return express_gpu_gl_counted_array_bytes_with_prefix(count, element_size,
        0, available_bytes, required_bytes);
}

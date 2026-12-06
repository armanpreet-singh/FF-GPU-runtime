#include "express-gpu/express_gpu_gl_fixed_query.h"
#include "express-gpu/express_gpu_gl_uniform_payload.h"
#include "glad/glad.h"

static int checked_fixed_count(size_t count, size_t element_size,
    size_t available_bytes, size_t *required_bytes)
{
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (count > INT32_MAX) return 0;
    return express_gpu_gl_counted_array_bytes((int32_t)count, element_size,
        available_bytes, required_bytes);
}

int express_gpu_gl_fixed_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes)
{
    size_t count;
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (element_size != sizeof(int32_t)) return 0;
    switch (pname) {
    case GL_MODELVIEW_MATRIX:
    case GL_PROJECTION_MATRIX:
    case GL_TEXTURE_MATRIX:
        count = 16;
        break;
    case GL_ALIASED_LINE_WIDTH_RANGE:
    case GL_ALIASED_POINT_SIZE_RANGE:
    case GL_DEPTH_RANGE:
    case GL_MAX_VIEWPORT_DIMS:
    case GL_SMOOTH_POINT_SIZE_RANGE:
    case GL_SMOOTH_LINE_WIDTH_RANGE:
    case GL_SAMPLE_POSITION:
        count = 2;
        break;
    case GL_AMBIENT:
    case GL_DIFFUSE:
    case GL_SPECULAR:
    case GL_POSITION:
    case GL_EMISSION:
    case GL_AMBIENT_AND_DIFFUSE:
    case GL_TEXTURE_ENV_COLOR:
    case GL_FOG_COLOR:
    case GL_LIGHT_MODEL_AMBIENT:
    case GL_TEXTURE_BORDER_COLOR:
    case GL_CURRENT_COLOR:
    case GL_CURRENT_TEXTURE_COORDS:
    case GL_CURRENT_VERTEX_ATTRIB:
    case GL_SCISSOR_BOX:
    case GL_VIEWPORT:
    case GL_COLOR_CLEAR_VALUE:
    case GL_COLOR_WRITEMASK:
    case GL_BLEND_COLOR:
    case GL_CURRENT_RASTER_COLOR:
    case GL_CURRENT_RASTER_TEXTURE_COORDS:
    case GL_CURRENT_RASTER_POSITION:
        count = 4;
        break;
    case GL_SPOT_DIRECTION:
    case GL_CURRENT_NORMAL:
    case GL_POINT_DISTANCE_ATTENUATION:
        count = 3;
        break;
    case GL_OBJECT_PLANE:
    case GL_EYE_PLANE:
        count = 4;
        break;
    case GL_COLOR_INDEXES:
        count = 3;
        break;
    case GL_CURRENT_INDEX:
    case GL_CURRENT_RASTER_DISTANCE:
    case GL_SPOT_EXPONENT:
    case GL_SPOT_CUTOFF:
    case GL_CONSTANT_ATTENUATION:
    case GL_LINEAR_ATTENUATION:
    case GL_QUADRATIC_ATTENUATION:
    case GL_SHININESS:
    case GL_TEXTURE_ENV_MODE:
    case GL_TEXTURE_GEN_MODE:
    case GL_TEXTURE_MAG_FILTER:
    case GL_TEXTURE_MIN_FILTER:
    case GL_TEXTURE_WRAP_S:
    case GL_TEXTURE_WRAP_T:
    case GL_FOG_MODE:
    case GL_FOG_DENSITY:
    case GL_FOG_START:
    case GL_FOG_END:
    case GL_POINT_SIZE:
    case GL_LIGHT_MODEL_TWO_SIDE:
    case GL_MATRIX_MODE:
    case GL_MODELVIEW_STACK_DEPTH:
    case GL_PROJECTION_STACK_DEPTH:
    case GL_TEXTURE_STACK_DEPTH:
    case GL_ACTIVE_TEXTURE:
    case GL_MAX_TEXTURE_UNITS:
    case GL_MAX_LIGHTS:
    case GL_MAX_TEXTURE_SIZE:
        count = 1;
        break;
    default:
        return 0;
    }
    return checked_fixed_count(count, element_size, available_bytes,
        required_bytes);
}

int express_gpu_gl_fixed_light_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes)
{
    size_t count;
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (element_size != sizeof(int32_t)) return 0;
    switch (pname) {
    case GL_AMBIENT:
    case GL_DIFFUSE:
    case GL_SPECULAR:
    case GL_POSITION:
        count = 4;
        break;
    case GL_SPOT_DIRECTION:
        count = 3;
        break;
    case GL_SPOT_EXPONENT:
    case GL_SPOT_CUTOFF:
    case GL_CONSTANT_ATTENUATION:
    case GL_LINEAR_ATTENUATION:
    case GL_QUADRATIC_ATTENUATION:
        count = 1;
        break;
    default:
        return 0;
    }
    return checked_fixed_count(count, element_size, available_bytes,
        required_bytes);
}

int express_gpu_gl_fixed_material_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes)
{
    size_t count;
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (element_size != sizeof(int32_t)) return 0;
    switch (pname) {
    case GL_AMBIENT:
    case GL_DIFFUSE:
    case GL_SPECULAR:
    case GL_EMISSION:
    case GL_AMBIENT_AND_DIFFUSE:
        count = 4;
        break;
    case GL_SHININESS:
        count = 1;
        break;
    case GL_COLOR_INDEXES:
        count = 3;
        break;
    default:
        return 0;
    }
    return checked_fixed_count(count, element_size, available_bytes,
        required_bytes);
}

int express_gpu_gl_fixed_texgen_query_output_bytes(uint32_t pname,
    size_t element_size, size_t available_bytes, size_t *required_bytes)
{
    size_t count;
    if (required_bytes == NULL) return 0;
    *required_bytes = 0;
    if (element_size != sizeof(int32_t)) return 0;
    switch (pname) {
    case GL_TEXTURE_GEN_MODE:
        count = 1;
        break;
    case GL_OBJECT_PLANE:
    case GL_EYE_PLANE:
        count = 4;
        break;
    default:
        return 0;
    }
    return checked_fixed_count(count, element_size, available_bytes,
        required_bytes);
}

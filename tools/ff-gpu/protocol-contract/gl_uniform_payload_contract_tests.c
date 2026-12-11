#include "express-gpu/express_gpu_gl_uniform_payload.h"
#include "glad/glad.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static int failures, checks;
static void check(int condition, const char *message) {
    ++checks;
    if (!condition) { ++failures; fprintf(stderr, "FAIL: %s\n", message); }
}
int main(void) {
    size_t required = 99;
    check(express_gpu_gl_counted_array_bytes(3, sizeof(uint32_t), 12, &required),
          "complete counted array is accepted");
    check(required == 12, "counted array byte size is exact");
    check(!express_gpu_gl_counted_array_bytes(2, sizeof(uint32_t), 7, &required),
          "short counted array is rejected");
    check(required == 0, "failed size check clears output");
    check(!express_gpu_gl_counted_array_bytes(-1, sizeof(uint32_t), 16, &required),
          "negative element count is rejected");
    check(express_gpu_gl_counted_array_bytes(0, sizeof(uint32_t), 0, &required) &&
          required == 0, "empty array accepts an empty payload");
    check(!express_gpu_gl_counted_array_bytes(1, 0, 0, &required),
          "zero element size is rejected");
    check(!express_gpu_gl_counted_array_bytes(INT32_MAX, (size_t)-1,
          (size_t)-1, &required), "multiplication overflow is rejected");
    check(!express_gpu_gl_counted_array_bytes(1, sizeof(uint32_t), 4, NULL),
          "missing output size pointer is rejected");

    check(express_gpu_gl_counted_array_bytes_with_prefix(3, sizeof(uint32_t),
          sizeof(uint32_t), 16, &required),
          "fixed metadata plus counted output array is accepted");
    check(required == 16, "required size includes the fixed metadata prefix");
    check(!express_gpu_gl_counted_array_bytes_with_prefix(3, sizeof(uint32_t),
          sizeof(uint32_t), 15, &required),
          "counted output array must fit after its metadata prefix");
    check(required == 0, "failed prefixed size check clears output");
    check(!express_gpu_gl_counted_array_bytes_with_prefix(0, sizeof(uint32_t),
          sizeof(uint32_t), sizeof(uint32_t) - 1, &required),
          "descriptor too short for fixed metadata is rejected");
    check(express_gpu_gl_counted_array_bytes_with_prefix(0, sizeof(uint32_t),
          sizeof(uint32_t), sizeof(uint32_t), &required) &&
          required == sizeof(uint32_t),
          "zero-count output still reserves fixed metadata");
    check(!express_gpu_gl_counted_array_bytes_with_prefix(1, 1, (size_t)-1,
          (size_t)-1, &required), "metadata plus array addition overflow is rejected");
    check(!express_gpu_gl_counted_array_bytes_with_prefix(0, sizeof(uint32_t),
          sizeof(uint32_t), sizeof(uint32_t), NULL),
          "missing prefixed output size pointer is rejected");

    check(express_gpu_gl_counted_array_bytes(5, sizeof(int32_t),
          5 * sizeof(int32_t), &required) &&
          required == 5 * sizeof(int32_t),
          "active uniform index array fits the reported active-uniform count");
    check(!express_gpu_gl_counted_array_bytes(5, sizeof(int32_t),
          5 * sizeof(int32_t) - 1, &required),
          "active uniform index array rejects a truncated output descriptor");
    check(express_gpu_gl_counted_array_bytes(0, sizeof(int32_t), 0,
          &required) && required == 0,
          "uniform block with no active uniforms requires no index bytes");
    check(!express_gpu_gl_counted_array_bytes(-1, sizeof(int32_t), 0,
          &required),
          "invalid active-uniform count is rejected");

    const int32_t compressed_format_count = 13;
    check(express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(int32_t), (size_t)compressed_format_count * sizeof(int32_t),
          &required),
          "compressed texture format array accepts its reported element count");
    check(required == (size_t)compressed_format_count * sizeof(int32_t),
          "compressed texture format array byte size is exact");
    check(!express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(int32_t), (size_t)compressed_format_count * sizeof(int32_t) - 1,
          &required),
          "compressed texture format array rejects a truncated descriptor");
    check(required == 0,
          "failed compressed texture format size check clears output");
    check(!express_gpu_gl_counted_array_bytes(-1, sizeof(int32_t), 0,
          &required),
          "negative compressed texture format count is rejected");
    check(express_gpu_gl_counted_array_bytes(0, sizeof(int32_t), 0,
          &required) && required == 0,
          "zero compressed texture format count accepts an empty result");

    check(express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(uint8_t), (size_t)compressed_format_count * sizeof(uint8_t),
          &required),
          "compressed format query supports GLboolean-sized output");
    check(required == (size_t)compressed_format_count * sizeof(uint8_t),
          "GLboolean compressed format output size is exact");
    check(!express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(uint8_t), (size_t)compressed_format_count * sizeof(uint8_t) - 1,
          &required) && required == 0,
          "GLboolean compressed format output rejects a truncated descriptor");
    check(express_gpu_gl_counted_array_bytes(0, sizeof(uint8_t), 0, &required) &&
          required == 0,
          "zero compressed format count is valid for GLboolean output");
    check(!express_gpu_gl_counted_array_bytes(-1, sizeof(uint8_t), 0, &required),
          "negative compressed format count is rejected for GLboolean output");

    check(express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(float), (size_t)compressed_format_count * sizeof(float),
          &required),
          "compressed format query supports GLfloat-sized output");
    check(required == (size_t)compressed_format_count * sizeof(float),
          "GLfloat compressed format output size is exact");
    check(!express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(float), (size_t)compressed_format_count * sizeof(float) - 1,
          &required) && required == 0,
          "GLfloat compressed format output rejects a truncated descriptor");
    check(express_gpu_gl_counted_array_bytes(0, sizeof(float), 0, &required) &&
          required == 0,
          "zero compressed format count is valid for GLfloat output");
    check(!express_gpu_gl_counted_array_bytes(-1, sizeof(float), 0, &required),
          "negative compressed format count is rejected for GLfloat output");

    check(express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(int64_t), (size_t)compressed_format_count * sizeof(int64_t),
          &required),
          "integer64 compressed format query result fits its counted byte size");
    check(required == (size_t)compressed_format_count * sizeof(int64_t),
          "GLint64 compressed format output size is exact");
    check(!express_gpu_gl_counted_array_bytes(compressed_format_count,
          sizeof(int64_t), (size_t)compressed_format_count * sizeof(int64_t) - 1,
          &required) && required == 0,
          "GLint64 compressed format output rejects a truncated descriptor");
    check(express_gpu_gl_counted_array_bytes(0, sizeof(int64_t), 0, &required) &&
          required == 0,
          "zero compressed format count is valid for GLint64 output");
    check(!express_gpu_gl_counted_array_bytes(-1, sizeof(int64_t), 0, &required),
          "negative compressed format count is rejected for GLint64 output");

    const int32_t indexed_vector_count = 4;
    check(express_gpu_gl_counted_array_bytes(indexed_vector_count,
          sizeof(uint8_t), 4 * sizeof(uint8_t), &required) &&
          required == 4 * sizeof(uint8_t),
          "indexed four-boolean vector output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(indexed_vector_count,
          sizeof(uint8_t), 4 * sizeof(uint8_t) - 1, &required) && required == 0,
          "indexed four-boolean vector rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(1, sizeof(uint8_t),
          sizeof(uint8_t), &required) && required == sizeof(uint8_t),
          "indexed scalar boolean output remains one byte");

    check(express_gpu_gl_counted_array_bytes(indexed_vector_count,
          sizeof(int32_t), 4 * sizeof(int32_t), &required) &&
          required == 4 * sizeof(int32_t),
          "indexed four-integer vector output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(indexed_vector_count,
          sizeof(int32_t), 4 * sizeof(int32_t) - 1, &required) && required == 0,
          "indexed four-integer vector rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(1, sizeof(int32_t),
          sizeof(int32_t), &required) && required == sizeof(int32_t),
          "indexed scalar integer output remains one element");

    check(express_gpu_gl_counted_array_bytes(indexed_vector_count,
          sizeof(int64_t), 4 * sizeof(int64_t), &required) &&
          required == 4 * sizeof(int64_t),
          "indexed four-64-bit vector output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(indexed_vector_count,
          sizeof(int64_t), 4 * sizeof(int64_t) - 1, &required) && required == 0,
          "indexed four-64-bit vector rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(1, sizeof(int64_t),
          sizeof(int64_t), &required) && required == sizeof(int64_t),
          "indexed scalar 64-bit output remains one element");


    const int32_t internalformat_result_count = 7;
    check(express_gpu_gl_counted_array_bytes(internalformat_result_count,
          sizeof(int32_t),
          (size_t)internalformat_result_count * sizeof(int32_t), &required),
          "glGetInternalformativ accepts its explicit GLint result count");
    check(required == (size_t)internalformat_result_count * sizeof(int32_t),
          "glGetInternalformativ result capacity is sized in GLint bytes");
    check(!express_gpu_gl_counted_array_bytes(internalformat_result_count,
          sizeof(int32_t),
          (size_t)internalformat_result_count * sizeof(int32_t) - 1,
          &required) && required == 0,
          "glGetInternalformativ rejects a truncated result descriptor");
    check(!express_gpu_gl_counted_array_bytes(-1, sizeof(int32_t), 0,
          &required),
          "glGetInternalformativ rejects a negative guest count");
    check(express_gpu_gl_counted_array_bytes(0, sizeof(int32_t), 0,
          &required) && required == 0,
          "glGetInternalformativ accepts a zero-count empty result");


    const int32_t multisample_position_components = 2;
    check(express_gpu_gl_counted_array_bytes(multisample_position_components,
          sizeof(float), 2 * sizeof(float), &required),
          "glGetMultisamplefv GL_SAMPLE_POSITION accepts two GLfloat values");
    check(required == 2 * sizeof(float),
          "multisample-position result uses the exact two-float byte size");
    check(!express_gpu_gl_counted_array_bytes(multisample_position_components,
          sizeof(float), 2 * sizeof(float) - 1, &required) && required == 0,
          "multisample-position result rejects a truncated output descriptor");
    check(express_gpu_gl_counted_array_bytes(multisample_position_components,
          sizeof(float), 3 * sizeof(float), &required) &&
          required == 2 * sizeof(float),
          "multisample-position copy-back extent excludes descriptor tail capacity");


    const int32_t sync_result_count = 3;
    const size_t sync_length_prefix = sizeof(int32_t);
    check(express_gpu_gl_counted_array_bytes_with_prefix(sync_result_count,
          sizeof(int32_t), sync_length_prefix,
          sync_length_prefix + 3 * sizeof(int32_t), &required),
          "glGetSynciv accepts length metadata plus its requested GLint array");
    check(required == sync_length_prefix + 3 * sizeof(int32_t),
          "glGetSynciv result extent includes the length prefix exactly");
    check(!express_gpu_gl_counted_array_bytes_with_prefix(sync_result_count,
          sizeof(int32_t), sync_length_prefix,
          sync_length_prefix + 3 * sizeof(int32_t) - 1, &required) &&
          required == 0,
          "glGetSynciv rejects output shorter than its length prefix and array");
    check(express_gpu_gl_counted_array_bytes_with_prefix(0,
          sizeof(int32_t), sync_length_prefix, sync_length_prefix, &required) &&
          required == sync_length_prefix,
          "glGetSynciv zero-count result still reserves the length prefix");
    check(!express_gpu_gl_counted_array_bytes_with_prefix(-1,
          sizeof(int32_t), sync_length_prefix,
          sync_length_prefix + sizeof(int32_t), &required),
          "glGetSynciv rejects a negative guest bufSize");
    check(express_gpu_gl_counted_array_bytes_with_prefix(sync_result_count,
          sizeof(int32_t), sync_length_prefix,
          sync_length_prefix + 4 * sizeof(int32_t), &required) &&
          required == sync_length_prefix + 3 * sizeof(int32_t),
          "glGetSynciv exact copy-back excludes excess descriptor tail capacity");

    const int32_t texture_level_scalar_count = 1;
    const int32_t texture_level_vector_count = 4;

    check(express_gpu_gl_counted_array_bytes(texture_level_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "texture-level scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_level_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "texture-level scalar GLint output rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(texture_level_vector_count,
          sizeof(int32_t), 5 * sizeof(int32_t), &required) &&
          required == 4 * sizeof(int32_t),
          "texture-level vector GLint output excludes descriptor tail capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_level_vector_count,
          sizeof(int32_t), 4 * sizeof(int32_t) - 1, &required) && required == 0,
          "texture-level vector GLint output rejects a truncated descriptor");

    check(express_gpu_gl_counted_array_bytes(texture_level_scalar_count,
          sizeof(float), sizeof(float), &required) &&
          required == sizeof(float),
          "texture-level scalar GLfloat output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_level_scalar_count,
          sizeof(float), sizeof(float) - 1, &required) && required == 0,
          "texture-level scalar GLfloat output rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(texture_level_vector_count,
          sizeof(float), 5 * sizeof(float), &required) &&
          required == 4 * sizeof(float),
          "texture-level vector GLfloat output excludes descriptor tail capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_level_vector_count,
          sizeof(float), 4 * sizeof(float) - 1, &required) && required == 0,
          "texture-level vector GLfloat output rejects a truncated descriptor");

    const int32_t texture_parameter_scalar_count = 1;
    const int32_t texture_parameter_vector_count = 4;

    check(express_gpu_gl_counted_array_bytes(texture_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "texture-parameter scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "texture-parameter scalar GLint output rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(texture_parameter_vector_count,
          sizeof(int32_t), 5 * sizeof(int32_t), &required) &&
          required == 4 * sizeof(int32_t),
          "texture-parameter vector GLint output excludes descriptor tail capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_parameter_vector_count,
          sizeof(int32_t), 4 * sizeof(int32_t) - 1, &required) && required == 0,
          "texture-parameter vector GLint output rejects a truncated descriptor");

    check(express_gpu_gl_counted_array_bytes(texture_parameter_scalar_count,
          sizeof(float), sizeof(float), &required) &&
          required == sizeof(float),
          "texture-parameter scalar GLfloat output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_parameter_scalar_count,
          sizeof(float), sizeof(float) - 1, &required) && required == 0,
          "texture-parameter scalar GLfloat output rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(texture_parameter_vector_count,
          sizeof(float), 5 * sizeof(float), &required) &&
          required == 4 * sizeof(float),
          "texture-parameter vector GLfloat output excludes descriptor tail capacity");
    check(!express_gpu_gl_counted_array_bytes(texture_parameter_vector_count,
          sizeof(float), 4 * sizeof(float) - 1, &required) && required == 0,
          "texture-parameter vector GLfloat output rejects a truncated descriptor");

    const int32_t sampler_parameter_scalar_count = 1;
    const int32_t sampler_parameter_vector_count = 4;

    check(express_gpu_gl_counted_array_bytes(sampler_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "sampler-parameter scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(sampler_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "sampler-parameter scalar GLint output rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(sampler_parameter_vector_count,
          sizeof(int32_t), 5 * sizeof(int32_t), &required) &&
          required == 4 * sizeof(int32_t),
          "sampler GL_TEXTURE_BORDER_COLOR vector GLint output excludes descriptor tail capacity");
    check(!express_gpu_gl_counted_array_bytes(sampler_parameter_vector_count,
          sizeof(int32_t), 4 * sizeof(int32_t) - 1, &required) && required == 0,
          "sampler GL_TEXTURE_BORDER_COLOR vector GLint output rejects a truncated descriptor");

    check(express_gpu_gl_counted_array_bytes(sampler_parameter_scalar_count,
          sizeof(float), sizeof(float), &required) &&
          required == sizeof(float),
          "sampler-parameter scalar GLfloat output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(sampler_parameter_scalar_count,
          sizeof(float), sizeof(float) - 1, &required) && required == 0,
          "sampler-parameter scalar GLfloat output rejects a short descriptor");
    check(express_gpu_gl_counted_array_bytes(sampler_parameter_vector_count,
          sizeof(float), 5 * sizeof(float), &required) &&
          required == 4 * sizeof(float),
          "sampler GL_TEXTURE_BORDER_COLOR vector GLfloat output excludes descriptor tail capacity");
    check(!express_gpu_gl_counted_array_bytes(sampler_parameter_vector_count,
          sizeof(float), 4 * sizeof(float) - 1, &required) && required == 0,
          "sampler GL_TEXTURE_BORDER_COLOR vector GLfloat output rejects a truncated descriptor");

    const int32_t query_scalar_count = 1;

    check(express_gpu_gl_counted_array_bytes(query_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetQueryiv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(query_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetQueryiv rejects a truncated scalar GLint descriptor");
    check(express_gpu_gl_counted_array_bytes(query_scalar_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetQueryiv copy-back excludes excess descriptor capacity");

    check(express_gpu_gl_counted_array_bytes(query_scalar_count,
          sizeof(uint32_t), sizeof(uint32_t), &required) &&
          required == sizeof(uint32_t),
          "glGetQueryObjectuiv scalar GLuint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(query_scalar_count,
          sizeof(uint32_t), sizeof(uint32_t) - 1, &required) && required == 0,
          "glGetQueryObjectuiv rejects a truncated scalar GLuint descriptor");
    check(express_gpu_gl_counted_array_bytes(query_scalar_count,
          sizeof(uint32_t), 2 * sizeof(uint32_t), &required) &&
          required == sizeof(uint32_t),
          "glGetQueryObjectuiv copy-back excludes excess descriptor capacity");

    const int32_t framebuffer_query_scalar_count = 1;

    check(express_gpu_gl_counted_array_bytes(framebuffer_query_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetFramebufferAttachmentParameteriv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(framebuffer_query_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetFramebufferAttachmentParameteriv rejects a truncated scalar output");
    check(express_gpu_gl_counted_array_bytes(framebuffer_query_scalar_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetFramebufferAttachmentParameteriv copy-back excludes descriptor tail capacity");

    check(express_gpu_gl_counted_array_bytes(framebuffer_query_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetRenderbufferParameteriv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(framebuffer_query_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetRenderbufferParameteriv rejects a truncated scalar output");
    check(express_gpu_gl_counted_array_bytes(framebuffer_query_scalar_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetRenderbufferParameteriv copy-back excludes descriptor tail capacity");

    const int32_t program_scalar_result_count = 1;
    const int32_t program_work_group_result_count = 3;
    const int32_t shader_scalar_result_count = 1;

    check(express_gpu_gl_counted_array_bytes(program_scalar_result_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetProgramiv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(program_scalar_result_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetProgramiv rejects a truncated scalar result descriptor");
    check(express_gpu_gl_counted_array_bytes(program_scalar_result_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetProgramiv scalar copy-back excludes descriptor tail capacity");

    check(express_gpu_gl_counted_array_bytes(program_work_group_result_count,
          sizeof(int32_t), 3 * sizeof(int32_t), &required) &&
          required == 3 * sizeof(int32_t),
          "glGetProgramiv compute work-group result reserves three GLint components");
    check(!express_gpu_gl_counted_array_bytes(program_work_group_result_count,
          sizeof(int32_t), 3 * sizeof(int32_t) - 1, &required) && required == 0,
          "glGetProgramiv rejects a truncated three-component result descriptor");
    check(express_gpu_gl_counted_array_bytes(program_work_group_result_count,
          sizeof(int32_t), 4 * sizeof(int32_t), &required) &&
          required == 3 * sizeof(int32_t),
          "glGetProgramiv three-component copy-back excludes descriptor tail capacity");

    check(express_gpu_gl_counted_array_bytes(shader_scalar_result_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetShaderiv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(shader_scalar_result_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetShaderiv rejects a truncated scalar result descriptor");
    check(express_gpu_gl_counted_array_bytes(shader_scalar_result_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetShaderiv scalar copy-back excludes descriptor tail capacity");

    const int32_t framebuffer_parameter_scalar_count = 1;
    const int32_t pipeline_parameter_scalar_count = 1;

    check(express_gpu_gl_counted_array_bytes(framebuffer_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetFramebufferParameteriv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(framebuffer_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetFramebufferParameteriv rejects a truncated scalar descriptor");
    check(express_gpu_gl_counted_array_bytes(framebuffer_parameter_scalar_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetFramebufferParameteriv copy-back excludes descriptor tail capacity");

    check(express_gpu_gl_counted_array_bytes(pipeline_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetProgramPipelineiv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(pipeline_parameter_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetProgramPipelineiv rejects a truncated scalar descriptor");
    check(express_gpu_gl_counted_array_bytes(pipeline_parameter_scalar_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetProgramPipelineiv copy-back excludes descriptor tail capacity");

    const int32_t program_interface_scalar_count = 1;
    check(express_gpu_gl_counted_array_bytes(program_interface_scalar_count,
          sizeof(int32_t), sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetProgramInterfaceiv scalar GLint output has exact byte capacity");
    check(!express_gpu_gl_counted_array_bytes(program_interface_scalar_count,
          sizeof(int32_t), sizeof(int32_t) - 1, &required) && required == 0,
          "glGetProgramInterfaceiv rejects a truncated scalar descriptor");
    check(express_gpu_gl_counted_array_bytes(program_interface_scalar_count,
          sizeof(int32_t), 2 * sizeof(int32_t), &required) &&
          required == sizeof(int32_t),
          "glGetProgramInterfaceiv copy-back excludes descriptor tail capacity");

    size_t components = 99;
    check(express_gpu_gl_uniform_component_count(GL_FLOAT, &components) &&
          components == 1, "scalar float uniform has one component");
    check(express_gpu_gl_uniform_component_count(GL_BOOL_VEC3, &components) &&
          components == 3, "boolean vec3 uniform has three components");
    check(express_gpu_gl_uniform_component_count(GL_UNSIGNED_INT_VEC4, &components) &&
          components == 4, "unsigned integer vec4 uniform has four components");
    check(express_gpu_gl_uniform_component_count(GL_FLOAT_MAT2, &components) &&
          components == 4, "mat2 uniform has four components");
    check(express_gpu_gl_uniform_component_count(GL_FLOAT_MAT3x4, &components) &&
          components == 12, "mat3x4 uniform has twelve components");
    check(express_gpu_gl_uniform_component_count(GL_DOUBLE_MAT4x3, &components) &&
          components == 12, "double mat4x3 uniform has twelve components");
    check(express_gpu_gl_uniform_component_count(GL_INT64_VEC2_NV, &components) &&
          components == 2, "int64 vec2 extension uniform has two components");
    check(express_gpu_gl_uniform_component_count(GL_FLOAT16_MAT4x3_AMD, &components) &&
          components == 12, "float16 mat4x3 extension uniform has twelve components");
    check(express_gpu_gl_uniform_component_count(GL_SAMPLER_2D_ARRAY_SHADOW, &components) &&
          components == 1, "array shadow sampler uniform is a scalar");
    check(express_gpu_gl_uniform_component_count(GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY, &components) &&
          components == 1, "unsigned multisample sampler uniform is a scalar");
    check(express_gpu_gl_uniform_component_count(GL_IMAGE_CUBE_MAP_ARRAY, &components) &&
          components == 1, "image uniform is a scalar");
    check(express_gpu_gl_uniform_component_count(GL_UNSIGNED_INT_ATOMIC_COUNTER, &components) &&
          components == 1, "atomic counter uniform is a scalar");
    check(!express_gpu_gl_uniform_component_count(0xffffffffu, &components) &&
          components == 0, "unknown uniform type is rejected and clears component count");
    check(!express_gpu_gl_uniform_component_count(GL_FLOAT, NULL),
          "missing uniform component-count output is rejected");

    const size_t buffer_i32_size = sizeof(int32_t);
    const size_t buffer_i64_size = sizeof(int64_t);
    size_t buffer_bytes = 99;
    check(express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_USAGE,
          buffer_i32_size, buffer_i32_size, &buffer_bytes) &&
          buffer_bytes == buffer_i32_size,
          "buffer usage GLint query accepts its exact scalar capacity");
    check(express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_MAPPED,
          buffer_i32_size, 2 * buffer_i32_size, &buffer_bytes) &&
          buffer_bytes == buffer_i32_size,
          "buffer mapped query excludes excess descriptor tail capacity");
    check(!express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_SIZE,
          buffer_i32_size, buffer_i32_size - 1, &buffer_bytes) &&
          buffer_bytes == 0,
          "buffer size GLint query rejects a truncated scalar descriptor");
    check(express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_SIZE,
          buffer_i64_size, buffer_i64_size, &buffer_bytes) &&
          buffer_bytes == buffer_i64_size,
          "buffer size GLint64 query accepts its exact 64-bit capacity");
    check(express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_MAP_OFFSET,
          buffer_i64_size, 2 * buffer_i64_size, &buffer_bytes) &&
          buffer_bytes == buffer_i64_size,
          "buffer map-offset GLint64 query excludes descriptor tail capacity");
    check(express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_MAP_LENGTH,
          buffer_i64_size, buffer_i64_size, &buffer_bytes) &&
          buffer_bytes == buffer_i64_size,
          "buffer map-length GLint64 query accepts exact capacity");
    check(!express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_USAGE,
          buffer_i64_size, buffer_i64_size, &buffer_bytes) && buffer_bytes == 0,
          "buffer usage query rejects an unsupported 64-bit result width");
    check(!express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_MAP_POINTER,
          buffer_i32_size, buffer_i32_size, &buffer_bytes) && buffer_bytes == 0,
          "buffer map-pointer pname is rejected by the scalar getter contract");
    check(!express_gpu_gl_buffer_parameter_output_bytes(0xffffffffu,
          buffer_i32_size, buffer_i32_size, &buffer_bytes) && buffer_bytes == 0,
          "unknown buffer pname is rejected");
    check(!express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_SIZE,
          sizeof(uint16_t), buffer_i32_size, &buffer_bytes) && buffer_bytes == 0,
          "buffer query rejects unsupported element widths");
    check(!express_gpu_gl_buffer_parameter_output_bytes(GL_BUFFER_SIZE,
          buffer_i64_size, buffer_i64_size, NULL),
          "buffer query rejects missing output-size pointer");

    const uint32_t vertex_attrib_scalar_pnames[] = {
        GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING,
        GL_VERTEX_ATTRIB_ARRAY_ENABLED,
        GL_VERTEX_ATTRIB_ARRAY_SIZE,
        GL_VERTEX_ATTRIB_ARRAY_STRIDE,
        GL_VERTEX_ATTRIB_ARRAY_TYPE,
        GL_VERTEX_ATTRIB_ARRAY_NORMALIZED,
        GL_VERTEX_ATTRIB_ARRAY_INTEGER,
        GL_VERTEX_ATTRIB_ARRAY_LONG,
        GL_VERTEX_ATTRIB_ARRAY_DIVISOR,
        GL_VERTEX_ATTRIB_BINDING,
        GL_VERTEX_ATTRIB_RELATIVE_OFFSET
    };
    size_t vertex_attrib_pname_index;
    size_t vertex_attrib_bytes = 99;
    const size_t vertex_attrib_vec4_bytes = 4 * sizeof(GLfloat);

    for (vertex_attrib_pname_index = 0;
         vertex_attrib_pname_index <
             sizeof(vertex_attrib_scalar_pnames) /
                 sizeof(vertex_attrib_scalar_pnames[0]);
         ++vertex_attrib_pname_index) {
        check(express_gpu_gl_vertex_attrib_output_bytes(
              vertex_attrib_scalar_pnames[vertex_attrib_pname_index],
              sizeof(GLint), sizeof(GLint), &vertex_attrib_bytes) &&
              vertex_attrib_bytes == sizeof(GLint),
              "supported vertex-attrib array-state pname has one GLint");
    }

    check(express_gpu_gl_vertex_attrib_output_bytes(
          GL_VERTEX_ATTRIB_ARRAY_ENABLED, sizeof(GLfloat),
          sizeof(GLfloat), &vertex_attrib_bytes) &&
          vertex_attrib_bytes == sizeof(GLfloat),
          "glGetVertexAttribfv scalar array-state pname has one GLfloat");
    check(express_gpu_gl_vertex_attrib_output_bytes(
          GL_CURRENT_VERTEX_ATTRIB, sizeof(GLfloat),
          vertex_attrib_vec4_bytes, &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 4 * sizeof(GLfloat),
          "glGetVertexAttribfv current value requires four GLfloat components");
    check(express_gpu_gl_vertex_attrib_output_bytes(
          GL_CURRENT_VERTEX_ATTRIB, sizeof(GLint),
          5 * sizeof(GLint), &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 4 * sizeof(GLint),
          "glGetVertexAttribIiv current value returns exactly four GLint components");
    check(express_gpu_gl_vertex_attrib_output_bytes(
          GL_CURRENT_VERTEX_ATTRIB, sizeof(GLuint),
          4 * sizeof(GLuint), &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 4 * sizeof(GLuint),
          "glGetVertexAttribIuiv current value returns four GLuint components");
    check(!express_gpu_gl_vertex_attrib_output_bytes(
          GL_CURRENT_VERTEX_ATTRIB, sizeof(GLfloat),
          4 * sizeof(GLfloat) - 1, &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 0,
          "current vertex-attrib descriptor rejects truncated vec4 capacity");
    check(express_gpu_gl_vertex_attrib_output_bytes(
          GL_CURRENT_VERTEX_ATTRIB, sizeof(GLfloat),
          5 * sizeof(GLfloat), &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 4 * sizeof(GLfloat),
          "current vertex-attrib copy-back excludes excess descriptor tail");
    check(!express_gpu_gl_vertex_attrib_output_bytes(
          GL_VERTEX_ATTRIB_ARRAY_POINTER, sizeof(GLuint),
          sizeof(GLuint), &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 0,
          "vertex-attrib pointer pname is rejected by value getters");
    check(!express_gpu_gl_vertex_attrib_output_bytes(0xffffffffu,
          sizeof(GLuint), sizeof(GLuint), &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 0,
          "unknown vertex-attrib pname is rejected");
    check(!express_gpu_gl_vertex_attrib_output_bytes(
          GL_CURRENT_VERTEX_ATTRIB, sizeof(uint64_t),
          4 * sizeof(uint64_t), &vertex_attrib_bytes) &&
          vertex_attrib_bytes == 0,
          "vertex-attrib value query rejects unsupported element widths");
    check(!express_gpu_gl_vertex_attrib_output_bytes(
          GL_CURRENT_VERTEX_ATTRIB, sizeof(GLfloat),
          vertex_attrib_vec4_bytes, NULL),
          "vertex-attrib value query rejects missing output-size pointer");

    /* First-stage sizing reads only the fixed header and validates arithmetic. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t header[3 * sizeof(uint32_t)] = {0};
        const int32_t count = 7;
        size_t required_bytes = 99;
        memcpy(header + 2 * sizeof(uint32_t), &count, sizeof(count));
        check(express_gpu_gl_program_uniform_fv_payload_required_bytes(header,
                  header_bytes, 1, &required_bytes) &&
                  required_bytes == header_bytes + 7 * sizeof(uint32_t),
              "counted-float sizing computes the required length from only the fixed header");
        check(express_gpu_gl_program_uniform_fv_payload_required_bytes(header,
                  header_bytes, 4, &required_bytes) &&
                  required_bytes == header_bytes + 28 * sizeof(uint32_t),
              "counted-float sizing accounts for the component width");
        {
            const int32_t negative_count = -1;
            memcpy(header + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            required_bytes = 99;
            check(!express_gpu_gl_program_uniform_fv_payload_required_bytes(
                      header, header_bytes, 1, &required_bytes) &&
                      required_bytes == 0,
                  "counted-float sizing rejects negative counts and clears output");
        }
        {
            const int32_t maximum_count = INT32_MAX;
            memcpy(header + 2 * sizeof(uint32_t), &maximum_count,
                sizeof(maximum_count));
            required_bytes = 99;
#if SIZE_MAX <= UINT32_MAX
            check(!express_gpu_gl_program_uniform_fv_payload_required_bytes(
                      header, header_bytes, 4, &required_bytes) &&
                      required_bytes == 0,
                  "counted-float sizing rejects size overflow on 32-bit size_t");
#else
            check(express_gpu_gl_program_uniform_fv_payload_required_bytes(
                      header, header_bytes, 4, &required_bytes) &&
                      required_bytes == header_bytes +
                          (size_t)INT32_MAX * 4 * sizeof(uint32_t),
                  "counted-float sizing computes the largest 64-bit payload without overflow");
#endif
        }
        check(!express_gpu_gl_program_uniform_fv_payload_required_bytes(
                  header, header_bytes - 1, 1, &required_bytes),
              "counted-float sizing rejects a truncated fixed header");
        check(!express_gpu_gl_program_uniform_fv_payload_required_bytes(
                  NULL, header_bytes, 1, &required_bytes),
              "counted-float sizing rejects a null header");
        check(!express_gpu_gl_program_uniform_fv_payload_required_bytes(
                  header, header_bytes, 0, &required_bytes),
              "counted-float sizing rejects zero components");
        check(!express_gpu_gl_program_uniform_fv_payload_required_bytes(
                  header, header_bytes, 5, &required_bytes),
              "counted-float sizing rejects components above four");
        check(!express_gpu_gl_program_uniform_fv_payload_required_bytes(
                  header, header_bytes, 1, NULL),
              "counted-float sizing rejects a missing output pointer");
    }

    /* glProgramUniform1fv uses a 12-byte header followed by count floats. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xF1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(73);
        const int32_t expected_count = 3;
        const uint32_t expected_values[3] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC12345), UINT32_C(0xFF800000)
        };
        uint8_t payload[3 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(99);
        int32_t decoded_count = INT32_C(99);
        size_t required_bytes = 99;
        size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0xA5, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 1, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform1fv accepts an unaligned counted-float record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count,
              "glProgramUniform1fv decodes program, signed location and count in order");
        check(required_bytes == expected_bytes,
              "glProgramUniform1fv computes the exact header plus counted-float byte length");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniform1fv payload retains negative-zero, NaN and infinity bit patterns");
        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes, 1, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniform1fv accepts exact capacity and ignores descriptor tail bytes");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes - 1, 1, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform1fv rejects a truncated counted-float payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && required_bytes == 0,
              "glProgramUniform1fv clears decoded outputs after truncation");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      sizeof(payload), 1, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes),
                  "glProgramUniform1fv rejects a negative element count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      header_bytes, 1, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes) &&
                      decoded_count == 0 && required_bytes == header_bytes,
                  "glProgramUniform1fv accepts zero count with a header-only payload");
        }

        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 0, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "counted-float layout rejects zero components");
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 5, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "counted-float layout rejects components above four");
        check(!express_gpu_gl_program_uniform_fv_payload_layout(NULL,
                  sizeof(payload), 1, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "counted-float layout rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && required_bytes == 0,
              "counted-float layout clears outputs after null input");
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 1, NULL, &decoded_location,
                  &decoded_count, &required_bytes),
              "counted-float layout rejects a missing program output");
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 1, &decoded_program, NULL,
                  &decoded_count, &required_bytes),
              "counted-float layout rejects a missing location output");
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 1, &decoded_program, &decoded_location,
                  NULL, &required_bytes),
              "counted-float layout rejects a missing count output");
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 1, &decoded_program, &decoded_location,
                  &decoded_count, NULL),
              "counted-float layout rejects a missing required-size output");
    }

    /* glProgramUniform2fv uses two raw floats per counted element. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xE7654321);
        const int32_t expected_location = INT32_MIN + INT32_C(19);
        const int32_t expected_count = 2;
        const uint32_t expected_values[4] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC54321),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000)
        };
        uint8_t payload[3 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x5A, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 2, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform2fv accepts an unaligned two-component record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count,
              "glProgramUniform2fv preserves program, signed location and count fields");
        check(required_bytes == expected_bytes,
              "glProgramUniform2fv computes header plus two floats per element");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniform2fv preserves negative-zero, NaN and infinity float bits");
        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes, 2, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniform2fv ignores unused descriptor tail capacity");

        required_bytes = 99;
        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes - 1, 2, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform2fv rejects a truncated vector payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && required_bytes == 0,
              "glProgramUniform2fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      sizeof(payload), 2, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes),
                  "glProgramUniform2fv rejects a negative count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      header_bytes, 2, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes) &&
                      decoded_count == 0 && required_bytes == header_bytes,
                  "glProgramUniform2fv accepts zero count with a header-only record");
        }
    }

    /* glProgramUniform3fv uses three raw floats per counted element. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xD6543210);
        const int32_t expected_location = INT32_MIN + INT32_C(41);
        const int32_t expected_count = 2;
        const uint32_t expected_values[6] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC34567),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000)
        };
        uint8_t payload[3 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0xC3, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_fv_payload_required_bytes(
                  unaligned, header_bytes, 3, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniform3fv sizing computes three floats per element from the fixed header");
        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 3, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform3fv accepts an unaligned three-component record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count,
              "glProgramUniform3fv preserves program, signed location and count fields");
        check(required_bytes == expected_bytes,
              "glProgramUniform3fv computes header plus three floats per element");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniform3fv preserves negative-zero, NaN, infinities and finite float bit patterns");
        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes, 3, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniform3fv ignores unused descriptor tail capacity");

        required_bytes = 99;
        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes - 1, 3, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform3fv rejects a truncated vector payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && required_bytes == 0,
              "glProgramUniform3fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      sizeof(payload), 3, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes),
                  "glProgramUniform3fv rejects a negative count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      header_bytes, 3, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes) &&
                      decoded_count == 0 && required_bytes == header_bytes,
                  "glProgramUniform3fv accepts zero count with a header-only record");
        }
    }

    /* glProgramUniform4fv uses four raw floats per counted element. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xC543210F);
        const int32_t expected_location = INT32_MIN + INT32_C(87);
        const int32_t expected_count = 2;
        const uint32_t expected_values[8] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC76543),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF)
        };
        uint8_t payload[3 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0xD4, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_fv_payload_required_bytes(
                  unaligned, header_bytes, 4, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniform4fv sizing computes four floats per element from the fixed header");
        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  sizeof(payload), 4, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform4fv accepts an unaligned four-component record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count,
              "glProgramUniform4fv preserves program, signed location and count fields");
        check(required_bytes == expected_bytes,
              "glProgramUniform4fv computes header plus four floats per element");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniform4fv preserves negative-zero, NaN, infinities and finite float bit patterns");
        check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes, 4, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniform4fv ignores unused descriptor tail capacity");

        required_bytes = 99;
        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                  expected_bytes - 1, 4, &decoded_program, &decoded_location,
                  &decoded_count, &required_bytes),
              "glProgramUniform4fv rejects a truncated vector payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && required_bytes == 0,
              "glProgramUniform4fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      sizeof(payload), 4, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes),
                  "glProgramUniform4fv rejects a negative count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_fv_payload_layout(unaligned,
                      header_bytes, 4, &decoded_program, &decoded_location,
                      &decoded_count, &required_bytes) &&
                      decoded_count == 0 && required_bytes == header_bytes,
                  "glProgramUniform4fv accepts zero count with a header-only record");
        }
    }

    /* glProgramUniformMatrix2fv uses four floats per matrix and a
     * 16-byte header with transpose in the first byte of its final slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xB43210EF);
        const int32_t expected_location = INT32_MIN + INT32_C(123);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[8] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC24680),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0xA7,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x5C, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 4, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix2fv sizing uses a 16-byte header and four floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 4, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix2fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix2fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix2fv computes exact matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix2fv preserves raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 4, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix2fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 4, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix2fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix2fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 4, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix2fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 4, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix2fv accepts a zero-count header-only record");
        }

        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, header_bytes, 17, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "counted-matrix layout rejects component widths above sixteen");
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(NULL,
                  header_bytes, 4, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "counted-matrix layout rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "counted-matrix layout clears outputs after null input");
    }

    /* glProgramUniformMatrix3fv uses nine floats per matrix with the
     * same 16-byte header and four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xA3210FED);
        const int32_t expected_location = INT32_MIN + INT32_C(211);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 0;
        const uint32_t expected_values[18] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC13579),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x40490FDB),
            UINT32_C(0x3EAAAAAB), UINT32_C(0xBEAAAAAB),
            UINT32_C(0x41200000), UINT32_C(0xC1200000),
            UINT32_C(0x00800000), UINT32_C(0x80800000),
            UINT32_C(0x7FC00001), UINT32_C(0xFF800000),
            UINT32_C(0x3F000000)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0xB9,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x6D, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 9, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix3fv sizing uses a 16-byte header and nine floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 9, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix3fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix3fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix3fv computes exact matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix3fv preserves all raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 9, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix3fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 9, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix3fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix3fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 9, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix3fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 9, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix3fv accepts a zero-count header-only record");
        }
    }

    /* glProgramUniformMatrix4fv uses sixteen floats per matrix with
     * the same 16-byte header and four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0x91234567);
        const int32_t expected_location = INT32_MIN + INT32_C(317);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[32] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC01234),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x40490FDB), UINT32_C(0xC0490FDB),
            UINT32_C(0x00800000), UINT32_C(0x80800000),
            UINT32_C(0x3EAAAAAB), UINT32_C(0xBEAAAAAB),
            UINT32_C(0x41200000), UINT32_C(0xC1200000),
            UINT32_C(0x3F000000), UINT32_C(0xBF000000),
            UINT32_C(0x7FC00001), UINT32_C(0xFFC00001),
            UINT32_C(0x00000002), UINT32_C(0x80000002),
            UINT32_C(0x3F4CCCCD), UINT32_C(0xBF4CCCCD),
            UINT32_C(0x3F99999A), UINT32_C(0xBF99999A),
            UINT32_C(0x40000000), UINT32_C(0xC0000000),
            UINT32_C(0x3F800001), UINT32_C(0xBF800001),
            UINT32_C(0x00800001), UINT32_C(0x80800001)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0xD7,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x73, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 16, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix4fv sizing uses a 16-byte header and sixteen floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 16, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix4fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix4fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix4fv computes exact matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix4fv preserves all raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 16, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix4fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 16, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix4fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix4fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 16, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix4fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 16, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix4fv accepts a zero-count header-only record");
        }
    }

    /* glProgramUniformMatrix2x3fv uses six floats per matrix with
     * the existing 16-byte header and four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0x8123ABCD);
        const int32_t expected_location = INT32_MIN + INT32_C(401);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[12] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC01234),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x40490FDB), UINT32_C(0xC0490FDB),
            UINT32_C(0x3EAAAAAB), UINT32_C(0xBEAAAAAB)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0x93,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x48, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 6, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix2x3fv sizing uses a 16-byte header and six floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 6, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix2x3fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix2x3fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix2x3fv computes exact six-float matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix2x3fv preserves raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 6, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix2x3fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 6, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix2x3fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix2x3fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 6, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix2x3fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 6, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix2x3fv accepts a zero-count header-only record");
        }
    }

    /* glProgramUniformMatrix3x2fv uses six floats per matrix with
     * the existing 16-byte header and four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0x93AB5E71);
        const int32_t expected_location = INT32_MIN + INT32_C(509);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[12] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC01234),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x3F000000), UINT32_C(0xBF000000),
            UINT32_C(0x3F400000), UINT32_C(0xBF400000)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0x93,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x48, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 6, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix3x2fv sizing uses a 16-byte header and six floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 6, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix3x2fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix3x2fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix3x2fv computes exact six-float matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix3x2fv preserves raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 6, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix3x2fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 6, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix3x2fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix3x2fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 6, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix3x2fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 6, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix3x2fv accepts a zero-count header-only record");
        }
    }


    /* glProgramUniformMatrix2x4fv uses eight floats per matrix and the
     * existing 16-byte header with a four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xB24F8A61);
        const int32_t expected_location = INT32_MIN + INT32_C(811);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[16] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC04567),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x3F000000), UINT32_C(0xBF000000),
            UINT32_C(0x3F400000), UINT32_C(0xBF400000),
            UINT32_C(0x40400000), UINT32_C(0xC0400000),
            UINT32_C(0x00800000), UINT32_C(0x80800000)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0xB2,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x6B, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 8, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix2x4fv sizing uses a 16-byte header and eight floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 8, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix2x4fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix2x4fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix2x4fv computes exact eight-float matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix2x4fv preserves raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 8, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix2x4fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 8, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix2x4fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix2x4fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 8, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix2x4fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 8, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix2x4fv accepts a zero-count header-only record");
        }
    }


    /* glProgramUniformMatrix4x2fv uses eight floats per matrix and the
     * existing 16-byte header with a four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xC4A25D73);
        const int32_t expected_location = INT32_MIN + INT32_C(1021);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[16] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC0ABCD),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x3F000000), UINT32_C(0xBF000000),
            UINT32_C(0x3F400000), UINT32_C(0xBF400000),
            UINT32_C(0x40400000), UINT32_C(0xC0400000),
            UINT32_C(0x00800000), UINT32_C(0x80800000)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0xC4,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x73, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 8, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix4x2fv sizing uses a 16-byte header and eight floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 8, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix4x2fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix4x2fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix4x2fv computes exact eight-float matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix4x2fv preserves raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 8, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix4x2fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 8, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix4x2fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix4x2fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 8, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix4x2fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 8, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix4x2fv accepts a zero-count header-only record");
        }
    }


    /* glProgramUniformMatrix3x4fv uses twelve floats per matrix and the
     * existing 16-byte header with a four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0xB6D31A85);
        const int32_t expected_location = INT32_MIN + INT32_C(2047);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[24] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC0ABCD),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x3F000000), UINT32_C(0xBF000000),
            UINT32_C(0x3F400000), UINT32_C(0xBF400000),
            UINT32_C(0x40400000), UINT32_C(0xC0400000),
            UINT32_C(0x00800000), UINT32_C(0x80800000),
            UINT32_C(0x40000000), UINT32_C(0xC0000000),
            UINT32_C(0x40800000), UINT32_C(0xC0800000),
            UINT32_C(0x41200000), UINT32_C(0xC1200000),
            UINT32_C(0x3E800000), UINT32_C(0xBE800000)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0xB6,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0x85, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 12, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix3x4fv sizing uses a 16-byte header and twelve floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 12, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix3x4fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix3x4fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix3x4fv computes exact twelve-float matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix3x4fv preserves raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 12, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix3x4fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 12, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix3x4fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix3x4fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 12, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix3x4fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 12, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix3x4fv accepts a zero-count header-only record");
        }
    }

    /* glProgramUniformMatrix4x3fv uses twelve floats per matrix and the
     * existing 16-byte header with a four-byte transpose slot.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        const uint32_t expected_program = UINT32_C(0x7A3E91C6);
        const int32_t expected_location = INT32_MIN + INT32_C(4093);
        const int32_t expected_count = 2;
        const uint8_t expected_transpose = 1;
        const uint32_t expected_values[24] = {
            UINT32_C(0x80000000), UINT32_C(0x7FC0ABCD),
            UINT32_C(0x7F800000), UINT32_C(0xFF800000),
            UINT32_C(0x3F800000), UINT32_C(0xBF800000),
            UINT32_C(0x00000001), UINT32_C(0x7F7FFFFF),
            UINT32_C(0x3F000000), UINT32_C(0xBF000000),
            UINT32_C(0x3F400000), UINT32_C(0xBF400000),
            UINT32_C(0x40400000), UINT32_C(0xC0400000),
            UINT32_C(0x00800000), UINT32_C(0x80800000),
            UINT32_C(0x40000000), UINT32_C(0xC0000000),
            UINT32_C(0x40800000), UINT32_C(0xC0800000),
            UINT32_C(0x41200000), UINT32_C(0xC1200000),
            UINT32_C(0x3E800000), UINT32_C(0xBE800000)
        };
        uint8_t payload[4 * sizeof(uint32_t) + sizeof(expected_values) +
            sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        uint32_t decoded_program = UINT32_MAX;
        int32_t decoded_location = INT32_MAX;
        int32_t decoded_count = INT32_MAX;
        uint8_t decoded_transpose = UINT8_MAX;
        size_t required_bytes = 99;
        const size_t expected_bytes = header_bytes + sizeof(expected_values);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(uint32_t), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_count,
            sizeof(expected_count));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_transpose,
            sizeof(expected_transpose));
        memset(payload + 3 * sizeof(uint32_t) + 1, 0x7A,
            sizeof(uint32_t) - 1);
        memcpy(payload + header_bytes, expected_values, sizeof(expected_values));
        memset(payload + expected_bytes, 0xC6, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
                  unaligned, header_bytes, 12, &required_bytes) &&
                  required_bytes == expected_bytes,
              "glProgramUniformMatrix4x3fv sizing uses a 16-byte header and twelve floats per matrix");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(unaligned,
                  sizeof(payload), 12, &decoded_program, &decoded_location,
                  &decoded_count, &decoded_transpose, &required_bytes),
              "glProgramUniformMatrix4x3fv accepts an unaligned matrix record");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_count == expected_count &&
                  decoded_transpose == expected_transpose,
              "glProgramUniformMatrix4x3fv preserves program, signed location, count and transpose");
        check(required_bytes == expected_bytes,
              "glProgramUniformMatrix4x3fv computes exact twelve-float matrix payload size");
        check(memcmp(unaligned + header_bytes, expected_values,
                  sizeof(expected_values)) == 0,
              "glProgramUniformMatrix4x3fv preserves raw float bit patterns");
        check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes, 12, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes) && required_bytes == expected_bytes,
              "glProgramUniformMatrix4x3fv ignores descriptor tail capacity");

        decoded_program = UINT32_MAX;
        decoded_location = INT32_MAX;
        decoded_count = INT32_MAX;
        decoded_transpose = UINT8_MAX;
        required_bytes = 99;
        check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                  unaligned, expected_bytes - 1, 12, &decoded_program,
                  &decoded_location, &decoded_count, &decoded_transpose,
                  &required_bytes),
              "glProgramUniformMatrix4x3fv rejects a truncated matrix payload");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_count == 0 && decoded_transpose == 0 &&
                  required_bytes == 0,
              "glProgramUniformMatrix4x3fv clears outputs after truncated input");

        {
            const int32_t negative_count = -1;
            memcpy(payload + 2 * sizeof(uint32_t), &negative_count,
                sizeof(negative_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(!express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, sizeof(payload), 12, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes),
                  "glProgramUniformMatrix4x3fv rejects a negative matrix count");
        }

        {
            const int32_t zero_count = 0;
            memcpy(payload + 2 * sizeof(uint32_t), &zero_count,
                sizeof(zero_count));
            memcpy(unaligned, payload, sizeof(payload));
            check(express_gpu_gl_program_uniform_matrix_fv_payload_layout(
                      unaligned, header_bytes, 12, &decoded_program,
                      &decoded_location, &decoded_count, &decoded_transpose,
                      &required_bytes) &&
                      decoded_count == 0 && decoded_transpose == expected_transpose &&
                      required_bytes == header_bytes,
                  "glProgramUniformMatrix4x3fv accepts a zero-count header-only record");
        }
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d GL query-output checks failed\n", failures, checks);
        return 1;
    }
    printf("bounded GL query-output contract: %d checks passed\n", checks);
    return 0;
}

#ifndef GLV3_PROGRAM_H
#define GLV3_PROGRAM_H

#include "direct-express/express_device_common.h"
#include "direct-express/express_log.h"
#include "express-gpu/express_gpu_render.h"
#include "express-gpu/glv3_context.h"

void get_program_data(GLuint program, int buf_len, GLchar *program_data);

int init_program_data(void *context, GLuint program);

void glv3_program_metadata_remove(Share_Resources *share_resources, GLuint program);

void glv3_program_metadata_destroy(Share_Resources *share_resources);

void d_glLinkProgram_special(void *context, GLuint program, int *program_data_len);

void d_glProgramBinary_special(void *context, GLuint program, GLenum binaryFormat, const void *binary, GLsizei length, int *program_data_len);

void d_glGetProgramData(void *context, GLuint program, int buf_len, void *program_data);

void d_glShaderSource_special(void *context, GLuint shader, GLsizei count, GLint *length, const GLchar **string);

void d_glUseProgram_special(void *context, GLuint program);

void change_GLSL_version(char *start, char *end, int try_cnt);

void d_glCompileShader_special(void *context, GLuint id);

#endif
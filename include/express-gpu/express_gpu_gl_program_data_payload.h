#ifndef EXPRESS_GPU_GL_PROGRAM_DATA_PAYLOAD_H
#define EXPRESS_GPU_GL_PROGRAM_DATA_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Decode the host-observed 8-byte glGetProgramData header:
 * GLuint program followed by signed int32_t buf_len. Descriptor tail bytes
 * are ignored. Program zero and nonpositive output lengths are invalid.
 */
int express_gpu_gl_program_data_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *buf_len);

#endif

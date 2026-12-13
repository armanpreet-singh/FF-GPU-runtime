#include "express-gpu/express_gpu_gl_program_data_payload.h"

#include <string.h>

int express_gpu_gl_program_data_header_decode(const void *payload,
    size_t payload_bytes, uint32_t *program, int32_t *buf_len)
{
    const size_t required_bytes = sizeof(uint32_t) + sizeof(int32_t);
    const unsigned char *bytes = (const unsigned char *)payload;
    uint32_t program_value;
    int32_t buf_len_value;

    if (program == NULL || buf_len == NULL) return 0;
    *program = 0;
    *buf_len = 0;

    if (bytes == NULL || payload_bytes < required_bytes) return 0;

    memcpy(&program_value, bytes, sizeof(program_value));
    memcpy(&buf_len_value, bytes + sizeof(program_value),
        sizeof(buf_len_value));

    if (program_value == 0 || buf_len_value <= 0) return 0;

    *program = program_value;
    *buf_len = buf_len_value;
    return 1;
}

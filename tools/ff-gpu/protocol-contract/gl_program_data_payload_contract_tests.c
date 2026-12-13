#include "express-gpu/express_gpu_gl_program_data_payload.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL:%d: %s\\n", __LINE__, #condition); \
        failures++; \
    } \
} while (0)

static void write_header(unsigned char *bytes, uint32_t program,
    int32_t buf_len)
{
    memcpy(bytes, &program, sizeof(program));
    memcpy(bytes + sizeof(program), &buf_len, sizeof(buf_len));
}

int main(void)
{
    unsigned char storage[16] = {0};
    unsigned char *unaligned = storage + 1;
    uint32_t program = 0;
    int32_t buf_len = 0;

    write_header(unaligned, UINT32_C(0x12345678), 37);
    unaligned[8] = 0xa5;
    unaligned[9] = 0x5a;

    CHECK(express_gpu_gl_program_data_header_decode(unaligned, 8u,
        &program, &buf_len));
    CHECK(program == UINT32_C(0x12345678));
    CHECK(buf_len == 37);

    program = 1;
    buf_len = 1;
    CHECK(express_gpu_gl_program_data_header_decode(unaligned, 10u,
        &program, &buf_len));
    CHECK(program == UINT32_C(0x12345678));
    CHECK(buf_len == 37);

    program = 1;
    buf_len = 1;
    CHECK(!express_gpu_gl_program_data_header_decode(unaligned, 7u,
        &program, &buf_len));
    CHECK(program == 0u);
    CHECK(buf_len == 0);

    write_header(unaligned, 0u, 37);
    CHECK(!express_gpu_gl_program_data_header_decode(unaligned, 8u,
        &program, &buf_len));
    CHECK(program == 0u);
    CHECK(buf_len == 0);

    write_header(unaligned, 9u, 0);
    CHECK(!express_gpu_gl_program_data_header_decode(unaligned, 8u,
        &program, &buf_len));
    CHECK(program == 0u);
    CHECK(buf_len == 0);

    write_header(unaligned, 9u, -1);
    CHECK(!express_gpu_gl_program_data_header_decode(unaligned, 8u,
        &program, &buf_len));
    CHECK(program == 0u);
    CHECK(buf_len == 0);

    write_header(unaligned, 9u, INT32_MIN);
    CHECK(!express_gpu_gl_program_data_header_decode(unaligned, 8u,
        &program, &buf_len));
    CHECK(program == 0u);
    CHECK(buf_len == 0);

    CHECK(!express_gpu_gl_program_data_header_decode(NULL, 8u,
        &program, &buf_len));
    CHECK(!express_gpu_gl_program_data_header_decode(unaligned, 8u,
        NULL, &buf_len));
    CHECK(!express_gpu_gl_program_data_header_decode(unaligned, 8u,
        &program, NULL));

    if (failures != 0) {
        fprintf(stderr, "%d program-data payload contract check(s) failed\\n",
            failures);
        return 1;
    }

    puts("program-data payload contract checks passed");
    return 0;
}

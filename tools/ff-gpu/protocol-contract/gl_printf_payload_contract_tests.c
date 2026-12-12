#include "express-gpu/express_gpu_gl_printf_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

int main(void)
{
    const size_t required_bytes = EXPRESS_GPU_GL_PRINTF_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_PRINTF_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    int32_t expected = 73;
    int32_t decoded = INT32_MIN;

    memset(storage, 0xA5, sizeof(storage));
    memcpy(unaligned, &expected, sizeof(expected));
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 4u,
        "glPrintf wire header is exactly four bytes");
    check(express_gpu_gl_printf_payload_layout(unaligned, required_bytes,
              &decoded),
        "glPrintf decodes an unaligned exact-size header");
    check(decoded == expected,
        "glPrintf preserves the signed buffer length");

    decoded = -1;
    check(express_gpu_gl_printf_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded),
        "glPrintf ignores bytes beyond the fixed header");
    check(decoded == expected,
        "glPrintf descriptor-tail bytes do not change buf_len");

    expected = INT32_MIN;
    memcpy(unaligned, &expected, sizeof(expected));
    check(express_gpu_gl_printf_payload_layout(unaligned, required_bytes,
              &decoded),
        "glPrintf decodes INT32_MIN without changing its bit pattern");
    check(decoded == INT32_MIN,
        "glPrintf preserves the negative signed boundary");

    expected = INT32_MAX;
    memcpy(unaligned, &expected, sizeof(expected));
    check(express_gpu_gl_printf_payload_layout(unaligned, required_bytes,
              &decoded),
        "glPrintf decodes INT32_MAX");
    check(decoded == INT32_MAX,
        "glPrintf preserves the positive signed boundary");

    decoded = 99;
    check(!express_gpu_gl_printf_payload_layout(unaligned,
              required_bytes - 1u, &decoded),
        "glPrintf rejects a truncated header");
    check(decoded == 0,
        "glPrintf clears buf_len after truncated input");

    decoded = 99;
    check(!express_gpu_gl_printf_payload_layout(NULL, required_bytes,
              &decoded),
        "glPrintf rejects null input");
    check(decoded == 0,
        "glPrintf clears buf_len after null input");

    check(!express_gpu_gl_printf_payload_layout(unaligned, required_bytes,
              NULL),
        "glPrintf rejects a missing output pointer");

    check(express_gpu_gl_printf_output_length_valid(1, 1),
        "glPrintf accepts a one-byte output that fits exactly");
    check(express_gpu_gl_printf_output_length_valid(32, 64),
        "glPrintf accepts a positive length within capacity");
    check(express_gpu_gl_printf_output_length_valid(64, 64),
        "glPrintf accepts a positive length equal to capacity");
    check(!express_gpu_gl_printf_output_length_valid(0, 64),
        "glPrintf rejects an empty output length");
    check(!express_gpu_gl_printf_output_length_valid(-1, 64),
        "glPrintf rejects a negative length before host allocation");
    check(!express_gpu_gl_printf_output_length_valid(INT32_MIN, SIZE_MAX),
        "glPrintf rejects INT32_MIN before unsigned conversion");
    check(!express_gpu_gl_printf_output_length_valid(65, 64),
        "glPrintf rejects a length larger than guest output capacity");
    check(!express_gpu_gl_printf_output_length_valid(1, 0),
        "glPrintf rejects a nonzero length with an empty guest allocation");

    if (failures != 0) {
        fprintf(stderr, "%d/%d glPrintf payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded glPrintf payload contract: %d checks passed\n", checks);
    return 0;
}

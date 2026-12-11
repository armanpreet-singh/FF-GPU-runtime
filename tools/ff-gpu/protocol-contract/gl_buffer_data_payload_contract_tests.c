#include "express-gpu/express_gpu_gl_buffer_data_payload.h"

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

static void write_record(unsigned char *payload, uint32_t target,
    int64_t size, uint32_t usage)
{
    memcpy(payload, &target, sizeof(target));
    memcpy(payload + sizeof(target), &size, sizeof(size));
    memcpy(payload + sizeof(target) + sizeof(size), &usage, sizeof(usage));
}

int main(void)
{
    const size_t required_bytes = EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    const uint32_t expected_target = UINT32_C(0x89ABCDEF);
    const int64_t expected_size = INT64_C(0x123456789ABC);
    const uint32_t expected_usage = UINT32_C(0xA5C35A3C);
    uint32_t decoded_target = 0;
    int64_t decoded_size = 0;
    uint32_t decoded_usage = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, expected_target, expected_size, expected_usage);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 16u,
        "BufferData wire header is exactly 16 bytes");
    check(express_gpu_gl_buffer_data_payload_layout(unaligned, required_bytes,
              &decoded_target, &decoded_size, &decoded_usage),
        "BufferData decodes an unaligned exact-size header");
    check(decoded_target == expected_target,
        "BufferData preserves target field order and value");
    check(decoded_size == expected_size,
        "BufferData preserves the signed 64-bit size");
    check(decoded_usage == expected_usage,
        "BufferData preserves usage field value");

    decoded_target = 0;
    decoded_size = 0;
    decoded_usage = 0;
    check(express_gpu_gl_buffer_data_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_size,
              &decoded_usage),
        "BufferData ignores bytes after its fixed header");
    check(decoded_target == expected_target && decoded_size == expected_size &&
              decoded_usage == expected_usage,
        "BufferData trailing bytes do not alter decoded fields");

    write_record(unaligned, UINT32_C(0x10203040), INT64_MIN,
        UINT32_C(0xFFFFFFFF));
    check(express_gpu_gl_buffer_data_payload_layout(unaligned, required_bytes,
              &decoded_target, &decoded_size, &decoded_usage),
        "BufferData accepts INT64_MIN");
    check(decoded_target == UINT32_C(0x10203040) && decoded_size == INT64_MIN &&
              decoded_usage == UINT32_C(0xFFFFFFFF),
        "BufferData preserves lower signed size boundary and usage bits");

    write_record(unaligned, UINT32_C(0x50607080), INT64_MAX,
        UINT32_C(0x01020304));
    check(express_gpu_gl_buffer_data_payload_layout(unaligned, required_bytes,
              &decoded_target, &decoded_size, &decoded_usage),
        "BufferData accepts INT64_MAX");
    check(decoded_size == INT64_MAX &&
              decoded_usage == UINT32_C(0x01020304),
        "BufferData preserves upper signed size boundary");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_size = INT64_C(123);
    decoded_usage = UINT32_C(0xFFFFFFFF);
    check(!express_gpu_gl_buffer_data_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_size,
              &decoded_usage),
        "BufferData rejects a truncated header");
    check(decoded_target == 0 && decoded_size == 0 && decoded_usage == 0,
        "BufferData clears outputs after truncation");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_size = INT64_C(123);
    decoded_usage = UINT32_C(0xFFFFFFFF);
    check(!express_gpu_gl_buffer_data_payload_layout(NULL, required_bytes,
              &decoded_target, &decoded_size, &decoded_usage),
        "BufferData rejects null input");
    check(decoded_target == 0 && decoded_size == 0 && decoded_usage == 0,
        "BufferData clears outputs after null input");

    check(!express_gpu_gl_buffer_data_payload_layout(unaligned, required_bytes,
              NULL, &decoded_size, &decoded_usage),
        "BufferData rejects a missing target output");
    check(!express_gpu_gl_buffer_data_payload_layout(unaligned, required_bytes,
              &decoded_target, NULL, &decoded_usage),
        "BufferData rejects a missing size output");
    check(!express_gpu_gl_buffer_data_payload_layout(unaligned, required_bytes,
              &decoded_target, &decoded_size, NULL),
        "BufferData rejects a missing usage output");

    if (failures != 0) {
        fprintf(stderr, "%d/%d BufferData payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded BufferData payload contract: %d checks passed\n", checks);
    return 0;
}

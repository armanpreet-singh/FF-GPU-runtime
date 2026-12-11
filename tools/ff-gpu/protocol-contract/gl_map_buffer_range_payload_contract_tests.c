#include "express-gpu/express_gpu_gl_map_buffer_range_payload.h"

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
    int64_t offset, int64_t length, uint32_t access)
{
    memcpy(payload, &target, sizeof(target));
    memcpy(payload + sizeof(target), &offset, sizeof(offset));
    memcpy(payload + sizeof(target) + sizeof(offset), &length,
        sizeof(length));
    memcpy(payload + sizeof(target) + sizeof(offset) + sizeof(length),
        &access, sizeof(access));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    const uint32_t expected_target = UINT32_C(0x89ABCDEF);
    const int64_t expected_offset = -INT64_C(1234567890123);
    const int64_t expected_length = INT64_C(987654321098);
    const uint32_t expected_access = UINT32_C(0xA5C35A3C);
    uint32_t decoded_target = 0;
    int64_t decoded_offset = 0;
    int64_t decoded_length = 0;
    uint32_t decoded_access = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, expected_target, expected_offset,
        expected_length, expected_access);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 24u,
        "MapBufferRange write wire header is exactly 24 bytes");
    check(express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset,
              &decoded_length, &decoded_access),
        "MapBufferRange write decodes an unaligned exact-size header");
    check(decoded_target == expected_target,
        "MapBufferRange write preserves target value and order");
    check(decoded_offset == expected_offset,
        "MapBufferRange write preserves signed offset");
    check(decoded_length == expected_length,
        "MapBufferRange write preserves signed length");
    check(decoded_access == expected_access,
        "MapBufferRange write preserves access bitfield");

    decoded_target = 0;
    decoded_offset = 0;
    decoded_length = 0;
    decoded_access = 0;
    check(express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_offset,
              &decoded_length, &decoded_access),
        "MapBufferRange write ignores bytes after its fixed header");
    check(decoded_target == expected_target &&
              decoded_offset == expected_offset &&
              decoded_length == expected_length &&
              decoded_access == expected_access,
        "MapBufferRange write trailing bytes do not alter decoded fields");

    write_record(unaligned, UINT32_C(0x10203040), INT64_MIN, INT64_MAX,
        UINT32_C(0xFFFFFFFF));
    check(express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset,
              &decoded_length, &decoded_access),
        "MapBufferRange write accepts signed 64-bit boundary values");
    check(decoded_target == UINT32_C(0x10203040) &&
              decoded_offset == INT64_MIN && decoded_length == INT64_MAX &&
              decoded_access == UINT32_C(0xFFFFFFFF),
        "MapBufferRange write preserves boundary values and all access bits");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_offset = INT64_C(123);
    decoded_length = INT64_C(456);
    decoded_access = UINT32_C(0xFFFFFFFF);
    check(!express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_offset,
              &decoded_length, &decoded_access),
        "MapBufferRange write rejects a truncated header");
    check(decoded_target == 0 && decoded_offset == 0 &&
              decoded_length == 0 && decoded_access == 0,
        "MapBufferRange write clears outputs after truncation");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_offset = INT64_C(123);
    decoded_length = INT64_C(456);
    decoded_access = UINT32_C(0xFFFFFFFF);
    check(!express_gpu_gl_map_buffer_range_payload_layout(NULL,
              required_bytes, &decoded_target, &decoded_offset,
              &decoded_length, &decoded_access),
        "MapBufferRange write rejects null input");
    check(decoded_target == 0 && decoded_offset == 0 &&
              decoded_length == 0 && decoded_access == 0,
        "MapBufferRange write clears outputs after null input");

    check(!express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              required_bytes, NULL, &decoded_offset, &decoded_length,
              &decoded_access),
        "MapBufferRange write rejects a missing target output");
    check(!express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              required_bytes, &decoded_target, NULL, &decoded_length,
              &decoded_access),
        "MapBufferRange write rejects a missing offset output");
    check(!express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset, NULL,
              &decoded_access),
        "MapBufferRange write rejects a missing length output");
    check(!express_gpu_gl_map_buffer_range_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset,
              &decoded_length, NULL),
        "MapBufferRange write rejects a missing access output");

    if (failures != 0) {
        fprintf(stderr, "%d/%d MapBufferRange write payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded MapBufferRange write payload contract: %d checks passed\n",
        checks);
    return 0;
}

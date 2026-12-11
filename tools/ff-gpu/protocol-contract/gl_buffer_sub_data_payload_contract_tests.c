#include "express-gpu/express_gpu_gl_buffer_sub_data_payload.h"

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
    int64_t offset, int64_t size)
{
    memcpy(payload, &target, sizeof(target));
    memcpy(payload + sizeof(target), &offset, sizeof(offset));
    memcpy(payload + sizeof(target) + sizeof(offset), &size, sizeof(size));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    const uint32_t expected_target = UINT32_C(0x8F45ABCD);
    const int64_t expected_offset = INT64_C(-1234567890123);
    const int64_t expected_size = INT64_C(9876543210123);
    uint32_t decoded_target = 0;
    int64_t decoded_offset = 0;
    int64_t decoded_size = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, expected_target, expected_offset, expected_size);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 20u,
        "BufferSubData wire header is exactly 20 bytes");
    check(express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset, &decoded_size),
        "BufferSubData decodes an unaligned exact-size header");
    check(decoded_target == expected_target,
        "BufferSubData preserves target field value");
    check(decoded_offset == expected_offset,
        "BufferSubData preserves signed 64-bit offset");
    check(decoded_size == expected_size,
        "BufferSubData preserves signed 64-bit size");

    decoded_target = 0;
    decoded_offset = 0;
    decoded_size = 0;
    check(express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_offset,
              &decoded_size),
        "BufferSubData ignores bytes after its fixed header");
    check(decoded_target == expected_target &&
              decoded_offset == expected_offset &&
              decoded_size == expected_size,
        "BufferSubData trailing bytes do not alter decoded fields");

    write_record(unaligned, UINT32_C(0x10203040), INT64_MIN, INT64_MAX);
    check(express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset, &decoded_size),
        "BufferSubData accepts signed 64-bit boundary values");
    check(decoded_target == UINT32_C(0x10203040) &&
              decoded_offset == INT64_MIN && decoded_size == INT64_MAX,
        "BufferSubData preserves INT64_MIN offset and INT64_MAX size");

    write_record(unaligned, UINT32_C(0x50607080), INT64_MAX, INT64_MIN);
    check(express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset, &decoded_size),
        "BufferSubData accepts reversed signed 64-bit boundaries");
    check(decoded_offset == INT64_MAX && decoded_size == INT64_MIN,
        "BufferSubData preserves INT64_MAX offset and INT64_MIN size");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_offset = INT64_C(123);
    decoded_size = INT64_C(456);
    check(!express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_offset,
              &decoded_size),
        "BufferSubData rejects a truncated header");
    check(decoded_target == 0 && decoded_offset == 0 && decoded_size == 0,
        "BufferSubData clears outputs after truncation");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_offset = INT64_C(123);
    decoded_size = INT64_C(456);
    check(!express_gpu_gl_buffer_sub_data_payload_layout(NULL, required_bytes,
              &decoded_target, &decoded_offset, &decoded_size),
        "BufferSubData rejects null input");
    check(decoded_target == 0 && decoded_offset == 0 && decoded_size == 0,
        "BufferSubData clears outputs after null input");

    check(!express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              required_bytes, NULL, &decoded_offset, &decoded_size),
        "BufferSubData rejects a missing target output");
    check(!express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              required_bytes, &decoded_target, NULL, &decoded_size),
        "BufferSubData rejects a missing offset output");
    check(!express_gpu_gl_buffer_sub_data_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset, NULL),
        "BufferSubData rejects a missing size output");

    if (failures != 0) {
        fprintf(stderr, "%d/%d BufferSubData payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded BufferSubData payload contract: %d checks passed\n", checks);
    return 0;
}

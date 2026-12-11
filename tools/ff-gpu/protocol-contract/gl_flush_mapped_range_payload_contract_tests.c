#include "express-gpu/express_gpu_gl_flush_mapped_range_payload.h"

#include <inttypes.h>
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
    int64_t offset, int64_t length)
{
    memcpy(payload, &target, sizeof(target));
    memcpy(payload + sizeof(target), &offset, sizeof(offset));
    memcpy(payload + sizeof(target) + sizeof(offset), &length,
        sizeof(length));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x89ABCDEF);
    int64_t offset = -INT64_C(1234567890123);
    int64_t length = INT64_C(987654321098);
    uint32_t decoded_target = 0;
    int64_t decoded_offset = 0;
    int64_t decoded_length = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, target, offset, length);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 20u,
        "FlushMappedBufferRange wire header is exactly 20 bytes");
    check(express_gpu_gl_flush_mapped_range_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset,
              &decoded_length),
          "FlushMappedBufferRange decodes an unaligned exact-size header");
    check(decoded_target == target,
        "FlushMappedBufferRange preserves target field order and value");
    check(decoded_offset == offset,
        "FlushMappedBufferRange preserves signed offset");
    check(decoded_length == length,
        "FlushMappedBufferRange preserves signed length");

    decoded_target = 0;
    decoded_offset = 0;
    decoded_length = 0;
    check(express_gpu_gl_flush_mapped_range_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_offset,
              &decoded_length),
          "FlushMappedBufferRange ignores bytes after its fixed header");
    check(decoded_target == target && decoded_offset == offset &&
              decoded_length == length,
          "FlushMappedBufferRange tail bytes do not alter decoded fields");

    write_record(unaligned, UINT32_C(0x10203040), INT64_MIN, INT64_MAX);
    check(express_gpu_gl_flush_mapped_range_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset,
              &decoded_length),
          "FlushMappedBufferRange accepts signed 64-bit boundary values");
    check(decoded_target == UINT32_C(0x10203040) &&
              decoded_offset == INT64_MIN && decoded_length == INT64_MAX,
          "FlushMappedBufferRange preserves signed 64-bit boundary values");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_offset = INT64_C(123);
    decoded_length = INT64_C(456);
    check(!express_gpu_gl_flush_mapped_range_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_offset,
              &decoded_length),
          "FlushMappedBufferRange rejects a truncated header");
    check(decoded_target == 0 && decoded_offset == 0 && decoded_length == 0,
          "FlushMappedBufferRange clears outputs after truncation");

    decoded_target = UINT32_C(0xFFFFFFFF);
    decoded_offset = INT64_C(123);
    decoded_length = INT64_C(456);
    check(!express_gpu_gl_flush_mapped_range_payload_layout(NULL,
              required_bytes, &decoded_target, &decoded_offset,
              &decoded_length),
          "FlushMappedBufferRange rejects null input");
    check(decoded_target == 0 && decoded_offset == 0 && decoded_length == 0,
          "FlushMappedBufferRange clears outputs after null input");

    check(!express_gpu_gl_flush_mapped_range_payload_layout(unaligned,
              required_bytes, NULL, &decoded_offset, &decoded_length),
          "FlushMappedBufferRange rejects a missing target output");
    check(!express_gpu_gl_flush_mapped_range_payload_layout(unaligned,
              required_bytes, &decoded_target, NULL, &decoded_length),
          "FlushMappedBufferRange rejects a missing offset output");
    check(!express_gpu_gl_flush_mapped_range_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_offset, NULL),
          "FlushMappedBufferRange rejects a missing length output");

    if (failures != 0) {
        fprintf(stderr, "%d/%d FlushMappedBufferRange payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded FlushMappedBufferRange payload contract: %d checks passed\n",
        checks);
    return 0;
}

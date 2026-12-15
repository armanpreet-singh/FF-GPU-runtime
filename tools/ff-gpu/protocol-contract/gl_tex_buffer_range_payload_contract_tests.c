#include "express-gpu/express_gpu_gl_tex_buffer_range_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint32_t out_target;
static uint32_t out_internalformat;
static uint32_t out_buffer;
static int64_t out_offset;
static int64_t out_size;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\\n", message);
    }
}

static void reset_outputs(void)
{
    out_target = UINT32_MAX;
    out_internalformat = UINT32_MAX;
    out_buffer = UINT32_MAX;
    out_offset = INT64_MIN;
    out_size = INT64_MAX;
}

static int outputs_cleared(void)
{
    return out_target == 0 && out_internalformat == 0 && out_buffer == 0 &&
        out_offset == 0 && out_size == 0;
}

static void write_record(unsigned char *payload, uint32_t target,
    uint32_t internalformat, uint32_t buffer, int64_t offset, int64_t size)
{
    memcpy(payload, &target, sizeof(target));
    memcpy(payload + 4u, &internalformat, sizeof(internalformat));
    memcpy(payload + 8u, &buffer, sizeof(buffer));
    memcpy(payload + 12u, &offset, sizeof(offset));
    memcpy(payload + 20u, &size, sizeof(size));
}

static int decode_missing_output(const void *payload, size_t payload_bytes,
    int missing)
{
    switch (missing) {
    case 0:
        return express_gpu_gl_tex_buffer_range_payload_decode(payload,
            payload_bytes, NULL, &out_internalformat, &out_buffer,
            &out_offset, &out_size);
    case 1:
        return express_gpu_gl_tex_buffer_range_payload_decode(payload,
            payload_bytes, &out_target, NULL, &out_buffer,
            &out_offset, &out_size);
    case 2:
        return express_gpu_gl_tex_buffer_range_payload_decode(payload,
            payload_bytes, &out_target, &out_internalformat, NULL,
            &out_offset, &out_size);
    case 3:
        return express_gpu_gl_tex_buffer_range_payload_decode(payload,
            payload_bytes, &out_target, &out_internalformat, &out_buffer,
            NULL, &out_size);
    case 4:
        return express_gpu_gl_tex_buffer_range_payload_decode(payload,
            payload_bytes, &out_target, &out_internalformat, &out_buffer,
            &out_offset, NULL);
    default:
        return 0;
    }
}

static int supplied_outputs_cleared(int missing)
{
    if (missing != 0 && out_target != 0) return 0;
    if (missing != 1 && out_internalformat != 0) return 0;
    if (missing != 2 && out_buffer != 0) return 0;
    if (missing != 3 && out_offset != 0) return 0;
    if (missing != 4 && out_size != 0) return 0;
    return 1;
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x8C2A);
    uint32_t internalformat = UINT32_C(0x8058);
    uint32_t buffer = UINT32_C(0xF1234567);
    int64_t offset = INT64_C(0x0102030405060708);
    int64_t size = INT64_C(0x1112131415161718);
    int missing;

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, target, internalformat, buffer, offset, size);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 28u,
        "glTexBufferRange header is exactly twenty-eight bytes");
    reset_outputs();
    check(express_gpu_gl_tex_buffer_range_payload_decode(unaligned,
              required_bytes, &out_target, &out_internalformat, &out_buffer,
              &out_offset, &out_size),
        "glTexBufferRange decodes an unaligned exact-size header");
    check(out_target == target && out_internalformat == internalformat &&
              out_buffer == buffer && out_offset == offset && out_size == size,
        "glTexBufferRange preserves packed field order and values");

    reset_outputs();
    check(express_gpu_gl_tex_buffer_range_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_target, &out_internalformat,
              &out_buffer, &out_offset, &out_size),
        "glTexBufferRange ignores descriptor bytes after its fixed header");
    check(out_target == target && out_internalformat == internalformat &&
              out_buffer == buffer && out_offset == offset && out_size == size,
        "descriptor tail bytes do not alter decoded fields");

    target = UINT32_MAX;
    internalformat = 0;
    buffer = UINT32_C(0x80000000);
    write_record(unaligned, target, internalformat, buffer, offset, size);
    reset_outputs();
    check(express_gpu_gl_tex_buffer_range_payload_decode(unaligned,
              required_bytes, &out_target, &out_internalformat, &out_buffer,
              &out_offset, &out_size),
        "glTexBufferRange accepts unsigned 32-bit boundary patterns");
    check(out_target == UINT32_MAX && out_internalformat == 0 &&
              out_buffer == UINT32_C(0x80000000),
        "glTexBufferRange preserves unsigned field bit patterns");

    offset = -1;
    size = -2;
    write_record(unaligned, target, internalformat, buffer, offset, size);
    reset_outputs();
    check(express_gpu_gl_tex_buffer_range_payload_decode(unaligned,
              required_bytes, &out_target, &out_internalformat, &out_buffer,
              &out_offset, &out_size),
        "glTexBufferRange accepts negative signed range values");
    check(out_offset == -1 && out_size == -2,
        "glTexBufferRange preserves negative values for GL validation");

    offset = 0;
    size = 0;
    write_record(unaligned, target, internalformat, buffer, offset, size);
    reset_outputs();
    check(express_gpu_gl_tex_buffer_range_payload_decode(unaligned,
              required_bytes, &out_target, &out_internalformat, &out_buffer,
              &out_offset, &out_size),
        "glTexBufferRange accepts zero range values");
    check(out_offset == 0 && out_size == 0,
        "glTexBufferRange preserves zero range values");

    offset = INT64_MIN;
    size = INT64_MAX;
    write_record(unaligned, target, internalformat, buffer, offset, size);
    reset_outputs();
    check(express_gpu_gl_tex_buffer_range_payload_decode(unaligned,
              required_bytes, &out_target, &out_internalformat, &out_buffer,
              &out_offset, &out_size),
        "glTexBufferRange accepts signed 64-bit boundary bit patterns");
    check(out_offset == INT64_MIN && out_size == INT64_MAX,
        "glTexBufferRange preserves INT64_MIN and INT64_MAX");

    reset_outputs();
    check(!express_gpu_gl_tex_buffer_range_payload_decode(unaligned,
              required_bytes - 1u, &out_target, &out_internalformat,
              &out_buffer, &out_offset, &out_size),
        "glTexBufferRange rejects a one-byte truncated header");
    check(outputs_cleared(),
        "glTexBufferRange clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_gl_tex_buffer_range_payload_decode(unaligned, 12u,
              &out_target, &out_internalformat, &out_buffer, &out_offset,
              &out_size),
        "glTexBufferRange rejects a header truncated before range fields");
    check(outputs_cleared(),
        "glTexBufferRange clears outputs after short-prefix rejection");

    reset_outputs();
    check(!express_gpu_gl_tex_buffer_range_payload_decode(NULL, required_bytes,
              &out_target, &out_internalformat, &out_buffer, &out_offset,
              &out_size),
        "glTexBufferRange rejects null input");
    check(outputs_cleared(),
        "glTexBufferRange clears outputs after null input");

    for (missing = 0; missing < 5; ++missing) {
        char message[112];
        reset_outputs();
        (void)snprintf(message, sizeof(message),
            "glTexBufferRange rejects missing output %d", missing);
        check(!decode_missing_output(unaligned, required_bytes, missing),
            message);
        check(supplied_outputs_cleared(missing),
            "glTexBufferRange clears every supplied output on failure");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d glTexBufferRange contract checks failed\\n",
            failures, checks);
        return 1;
    }

    printf("bounded glTexBufferRange payload contract: %d checks passed\\n",
        checks);
    return 0;
}

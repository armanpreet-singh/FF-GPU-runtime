#include "express-gpu/express_gpu_gl_tex_buffer_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint32_t out_target;
static uint32_t out_internalformat;
static uint32_t out_buffer;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void reset_outputs(void)
{
    out_target = UINT32_MAX;
    out_internalformat = UINT32_MAX;
    out_buffer = UINT32_MAX;
}

static int outputs_cleared(void)
{
    return out_target == 0 && out_internalformat == 0 && out_buffer == 0;
}

static void write_record(unsigned char *payload, uint32_t target,
    uint32_t internalformat, uint32_t buffer)
{
    memcpy(payload, &target, sizeof(target));
    memcpy(payload + sizeof(target), &internalformat, sizeof(internalformat));
    memcpy(payload + sizeof(target) + sizeof(internalformat), &buffer,
        sizeof(buffer));
}

static int decode_missing_output(const void *payload, size_t payload_bytes,
    int missing)
{
    switch (missing) {
    case 0:
        return express_gpu_gl_tex_buffer_payload_decode(payload, payload_bytes,
            NULL, &out_internalformat, &out_buffer);
    case 1:
        return express_gpu_gl_tex_buffer_payload_decode(payload, payload_bytes,
            &out_target, NULL, &out_buffer);
    case 2:
        return express_gpu_gl_tex_buffer_payload_decode(payload, payload_bytes,
            &out_target, &out_internalformat, NULL);
    default:
        return 0;
    }
}

static int supplied_outputs_cleared(int missing)
{
    if (missing != 0 && out_target != 0) return 0;
    if (missing != 1 && out_internalformat != 0) return 0;
    if (missing != 2 && out_buffer != 0) return 0;
    return 1;
}

int main(void)
{
    const size_t required_bytes = EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x8C2A);
    uint32_t internalformat = UINT32_C(0x8058);
    uint32_t buffer = UINT32_C(0xF1234567);
    int missing;

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, target, internalformat, buffer);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 12u,
        "glTexBuffer header is exactly twelve bytes");
    reset_outputs();
    check(express_gpu_gl_tex_buffer_payload_decode(unaligned, required_bytes,
              &out_target, &out_internalformat, &out_buffer),
        "glTexBuffer decodes an unaligned exact-size header");
    check(out_target == target && out_internalformat == internalformat &&
              out_buffer == buffer,
        "glTexBuffer preserves target/internalformat/buffer field order");

    reset_outputs();
    check(express_gpu_gl_tex_buffer_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_target, &out_internalformat,
              &out_buffer),
        "glTexBuffer ignores descriptor bytes after its fixed header");
    check(out_target == target && out_internalformat == internalformat &&
              out_buffer == buffer,
        "descriptor tail bytes do not alter decoded fields");

    target = UINT32_MAX;
    internalformat = 0;
    buffer = UINT32_C(0x80000000);
    write_record(unaligned, target, internalformat, buffer);
    reset_outputs();
    check(express_gpu_gl_tex_buffer_payload_decode(unaligned, required_bytes,
              &out_target, &out_internalformat, &out_buffer),
        "glTexBuffer accepts unsigned boundary bit patterns");
    check(out_target == UINT32_MAX && out_internalformat == 0 &&
              out_buffer == UINT32_C(0x80000000),
        "glTexBuffer preserves all 32-bit values");

    reset_outputs();
    check(!express_gpu_gl_tex_buffer_payload_decode(unaligned,
              required_bytes - 1u, &out_target, &out_internalformat,
              &out_buffer),
        "glTexBuffer rejects a truncated header");
    check(outputs_cleared(), "glTexBuffer clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_gl_tex_buffer_payload_decode(NULL, required_bytes,
              &out_target, &out_internalformat, &out_buffer),
        "glTexBuffer rejects null input");
    check(outputs_cleared(), "glTexBuffer clears outputs after null input");

    for (missing = 0; missing < 3; ++missing) {
        char message[96];
        reset_outputs();
        (void)snprintf(message, sizeof(message),
            "glTexBuffer rejects missing output %d", missing);
        check(!decode_missing_output(unaligned, required_bytes, missing),
            message);
        check(supplied_outputs_cleared(missing),
            "glTexBuffer clears every supplied output on failure");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d glTexBuffer contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded glTexBuffer payload contract: %d checks passed\n", checks);
    return 0;
}

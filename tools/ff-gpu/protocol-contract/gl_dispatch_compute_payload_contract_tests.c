#include "express-gpu/express_gpu_gl_dispatch_compute_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;

static uint32_t out_x;
static uint32_t out_y;
static uint32_t out_z;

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
    out_x = UINT32_MAX;
    out_y = UINT32_MAX;
    out_z = UINT32_MAX;
}

static int outputs_cleared(void)
{
    return out_x == 0 && out_y == 0 && out_z == 0;
}

static void write_record(unsigned char *payload, uint32_t x, uint32_t y,
    uint32_t z)
{
    memcpy(payload, &x, sizeof(x));
    memcpy(payload + sizeof(x), &y, sizeof(y));
    memcpy(payload + sizeof(x) + sizeof(y), &z, sizeof(z));
}

static int decode_missing_output(const void *payload, size_t payload_bytes,
    int missing)
{
    switch (missing) {
    case 0:
        return express_gpu_gl_dispatch_compute_payload_decode(payload,
            payload_bytes, NULL, &out_y, &out_z);
    case 1:
        return express_gpu_gl_dispatch_compute_payload_decode(payload,
            payload_bytes, &out_x, NULL, &out_z);
    case 2:
        return express_gpu_gl_dispatch_compute_payload_decode(payload,
            payload_bytes, &out_x, &out_y, NULL);
    default:
        return 0;
    }
}

static int supplied_outputs_cleared(int missing)
{
    if (missing != 0 && out_x != 0) return 0;
    if (missing != 1 && out_y != 0) return 0;
    if (missing != 2 && out_z != 0) return 0;
    return 1;
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t x = UINT32_C(0x80000001);
    uint32_t y = UINT32_C(0x7FFFFFFF);
    uint32_t z = UINT32_C(0xF1234567);
    int missing;

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, x, y, z);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 12u,
        "glDispatchCompute header is exactly twelve bytes");
    reset_outputs();
    check(express_gpu_gl_dispatch_compute_payload_decode(unaligned,
              required_bytes, &out_x, &out_y, &out_z),
        "glDispatchCompute decodes an unaligned exact-size header");
    check(out_x == x && out_y == y && out_z == z,
        "glDispatchCompute preserves X/Y/Z field order and bit patterns");

    reset_outputs();
    check(express_gpu_gl_dispatch_compute_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_x, &out_y, &out_z),
        "glDispatchCompute ignores descriptor bytes beyond the header");
    check(out_x == x && out_y == y && out_z == z,
        "descriptor tail bytes do not change decoded workgroup counts");

    x = 0;
    y = UINT32_MAX;
    z = UINT32_C(0x80000000);
    write_record(unaligned, x, y, z);
    reset_outputs();
    check(express_gpu_gl_dispatch_compute_payload_decode(unaligned,
              required_bytes, &out_x, &out_y, &out_z),
        "glDispatchCompute accepts zero and unsigned boundary counts");
    check(out_x == 0 && out_y == UINT32_MAX &&
              out_z == UINT32_C(0x80000000),
        "glDispatchCompute preserves zero and high-bit count values");

    reset_outputs();
    check(!express_gpu_gl_dispatch_compute_payload_decode(unaligned,
              required_bytes - 1u, &out_x, &out_y, &out_z),
        "glDispatchCompute rejects a truncated header");
    check(outputs_cleared(),
        "glDispatchCompute clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_gl_dispatch_compute_payload_decode(NULL,
              required_bytes, &out_x, &out_y, &out_z),
        "glDispatchCompute rejects null input");
    check(outputs_cleared(),
        "glDispatchCompute clears outputs after null input");

    for (missing = 0; missing < 3; ++missing) {
        char message[96];
        reset_outputs();
        (void)snprintf(message, sizeof(message),
            "glDispatchCompute rejects missing output %d", missing);
        check(!decode_missing_output(unaligned, required_bytes, missing),
            message);
        check(supplied_outputs_cleared(missing),
            "glDispatchCompute clears each supplied output on failure");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d glDispatchCompute contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded glDispatchCompute payload contract: %d checks passed\n",
        checks);
    return 0;
}

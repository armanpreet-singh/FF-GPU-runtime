#include "express-gpu/express_gpu_gl_dispatch_compute_indirect_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static int64_t out_offset;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void reset_output(void)
{
    out_offset = INT64_MAX;
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    int64_t input_offset = INT64_C(0x0102030405060708);

    check(required_bytes == 8u,
        "glDispatchComputeIndirect header is exactly eight bytes");

    memset(storage, 0xCC, sizeof(storage));
    memcpy(unaligned, &input_offset, sizeof(input_offset));
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_output();
    check(express_gpu_gl_dispatch_compute_indirect_payload_decode(unaligned,
              required_bytes, &out_offset),
        "glDispatchComputeIndirect decodes an unaligned exact-size header");
    check(out_offset == input_offset,
        "glDispatchComputeIndirect preserves the signed byte offset");

    reset_output();
    check(express_gpu_gl_dispatch_compute_indirect_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_offset),
        "glDispatchComputeIndirect ignores descriptor tail capacity");
    check(out_offset == input_offset,
        "descriptor tail bytes do not change the decoded offset");

    input_offset = -INT64_C(0x123456789);
    memcpy(unaligned, &input_offset, sizeof(input_offset));
    reset_output();
    check(express_gpu_gl_dispatch_compute_indirect_payload_decode(unaligned,
              required_bytes, &out_offset),
        "glDispatchComputeIndirect accepts a negative signed offset");
    check(out_offset == input_offset,
        "negative indirect offset is preserved for OpenGL validation");

    input_offset = INT64_MIN;
    memcpy(unaligned, &input_offset, sizeof(input_offset));
    reset_output();
    check(express_gpu_gl_dispatch_compute_indirect_payload_decode(unaligned,
              required_bytes, &out_offset),
        "glDispatchComputeIndirect accepts INT64_MIN bit pattern");
    check(out_offset == INT64_MIN,
        "glDispatchComputeIndirect preserves the signed lower boundary");

    input_offset = INT64_MAX;
    memcpy(unaligned, &input_offset, sizeof(input_offset));
    reset_output();
    check(express_gpu_gl_dispatch_compute_indirect_payload_decode(unaligned,
              required_bytes, &out_offset),
        "glDispatchComputeIndirect accepts INT64_MAX");
    check(out_offset == INT64_MAX,
        "glDispatchComputeIndirect preserves the signed upper boundary");

    reset_output();
    check(!express_gpu_gl_dispatch_compute_indirect_payload_decode(unaligned,
              required_bytes - 1u, &out_offset),
        "glDispatchComputeIndirect rejects a truncated header");
    check(out_offset == 0,
        "glDispatchComputeIndirect clears output after truncation");

    reset_output();
    check(!express_gpu_gl_dispatch_compute_indirect_payload_decode(NULL,
              required_bytes, &out_offset),
        "glDispatchComputeIndirect rejects null input");
    check(out_offset == 0,
        "glDispatchComputeIndirect clears output after null input");

    reset_output();
    check(!express_gpu_gl_dispatch_compute_indirect_payload_decode(unaligned,
              required_bytes, NULL),
        "glDispatchComputeIndirect rejects a missing output pointer");

    if (failures != 0) {
        fprintf(stderr,
            "%d/%d glDispatchComputeIndirect contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded glDispatchComputeIndirect payload contract: %d checks passed\n",
        checks);
    return 0;
}

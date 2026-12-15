#include "express-gpu/express_gpu_egl_queue_buffer_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_gbuffer_id;
static int32_t out_is_composer;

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
    out_gbuffer_id = UINT64_MAX;
    out_is_composer = INT32_MIN;
}

static int outputs_cleared(void)
{
    return out_gbuffer_id == 0 && out_is_composer == 0;
}

static void write_record(unsigned char *payload, uint64_t gbuffer_id,
    int32_t is_composer)
{
    memcpy(payload, &gbuffer_id, sizeof(gbuffer_id));
    memcpy(payload + 8u, &is_composer, sizeof(is_composer));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t gbuffer_id = UINT64_C(0x0102030405060708);
    int32_t is_composer = INT32_C(0x12345678);

    check(required_bytes == 12u,
        "eglQueueBuffer record is exactly twelve bytes");

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, gbuffer_id, is_composer);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_queue_buffer_payload_decode(unaligned,
              required_bytes, &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer decodes an unaligned exact-size record");
    check(out_gbuffer_id == gbuffer_id && out_is_composer == is_composer,
        "eglQueueBuffer preserves the packed field order and values");

    reset_outputs();
    check(express_gpu_egl_queue_buffer_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer ignores descriptor bytes after its fixed record");
    check(out_gbuffer_id == gbuffer_id && out_is_composer == is_composer,
        "descriptor tail bytes do not alter decoded values");

    gbuffer_id = UINT64_MAX;
    is_composer = INT32_MIN;
    write_record(unaligned, gbuffer_id, is_composer);
    reset_outputs();
    check(express_gpu_egl_queue_buffer_payload_decode(unaligned,
              required_bytes, &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer accepts 64-bit and signed 32-bit boundary patterns");
    check(out_gbuffer_id == UINT64_MAX && out_is_composer == INT32_MIN,
        "eglQueueBuffer preserves UINT64_MAX and INT32_MIN");

    gbuffer_id = 0;
    is_composer = INT32_MAX;
    write_record(unaligned, gbuffer_id, is_composer);
    reset_outputs();
    check(express_gpu_egl_queue_buffer_payload_decode(unaligned,
              required_bytes, &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer accepts zero ID and INT32_MAX composer flag");
    check(out_gbuffer_id == 0 && out_is_composer == INT32_MAX,
        "eglQueueBuffer preserves zero and INT32_MAX");

    gbuffer_id = UINT64_C(0x8000000000000000);
    is_composer = -1;
    write_record(unaligned, gbuffer_id, is_composer);
    reset_outputs();
    check(express_gpu_egl_queue_buffer_payload_decode(unaligned,
              required_bytes, &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer accepts high-bit ID and negative composer flag");
    check(out_gbuffer_id == gbuffer_id && out_is_composer == -1,
        "eglQueueBuffer preserves high-bit and negative values");

    reset_outputs();
    check(!express_gpu_egl_queue_buffer_payload_decode(unaligned,
              required_bytes - 1u, &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer rejects a one-byte truncated record");
    check(outputs_cleared(),
        "eglQueueBuffer clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_egl_queue_buffer_payload_decode(unaligned, 8u,
              &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer rejects a record truncated before composer flag");
    check(outputs_cleared(),
        "eglQueueBuffer clears outputs after short-prefix rejection");

    reset_outputs();
    check(!express_gpu_egl_queue_buffer_payload_decode(NULL, required_bytes,
              &out_gbuffer_id, &out_is_composer),
        "eglQueueBuffer rejects null input");
    check(outputs_cleared(),
        "eglQueueBuffer clears outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_queue_buffer_payload_decode(unaligned,
              required_bytes, NULL, &out_is_composer),
        "eglQueueBuffer rejects a missing graphic-buffer output");
    check(out_is_composer == 0,
        "eglQueueBuffer clears the supplied composer output on failure");

    reset_outputs();
    check(!express_gpu_egl_queue_buffer_payload_decode(unaligned,
              required_bytes, &out_gbuffer_id, NULL),
        "eglQueueBuffer rejects a missing composer output");
    check(out_gbuffer_id == 0,
        "eglQueueBuffer clears the supplied graphic-buffer output on failure");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglQueueBuffer contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglQueueBuffer payload contract: %d checks passed\n",
        checks);
    return 0;
}

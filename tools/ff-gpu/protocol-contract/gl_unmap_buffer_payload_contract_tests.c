#include "express-gpu/express_gpu_gl_unmap_buffer_payload.h"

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
    unsigned char storage[EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    const uint32_t expected_target = UINT32_C(0x89ABCDEF);
    uint32_t decoded_target = 0;

    memset(storage, 0xA5, sizeof(storage));
    memcpy(unaligned, &expected_target, sizeof(expected_target));

    check(EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES == 4u,
        "UnmapBuffer wire header is exactly four bytes");
    check(express_gpu_gl_unmap_buffer_payload_layout(unaligned,
              EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES, &decoded_target),
        "UnmapBuffer decodes an unaligned exact-size header");
    check(decoded_target == expected_target,
        "UnmapBuffer preserves the target field value");

    decoded_target = 0;
    check(express_gpu_gl_unmap_buffer_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target),
        "UnmapBuffer ignores bytes after its fixed header");
    check(decoded_target == expected_target,
        "UnmapBuffer trailing bytes do not alter the target");

    decoded_target = UINT32_C(0xFFFFFFFF);
    check(!express_gpu_gl_unmap_buffer_payload_layout(unaligned,
              EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES - 1u,
              &decoded_target),
        "UnmapBuffer rejects a truncated header");
    check(decoded_target == 0,
        "UnmapBuffer clears output after truncation");

    decoded_target = UINT32_C(0xFFFFFFFF);
    check(!express_gpu_gl_unmap_buffer_payload_layout(NULL,
              EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES, &decoded_target),
        "UnmapBuffer rejects null input");
    check(decoded_target == 0,
        "UnmapBuffer clears output after null input");

    check(!express_gpu_gl_unmap_buffer_payload_layout(unaligned,
              EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES, NULL),
        "UnmapBuffer rejects a missing output pointer");

    if (failures != 0) {
        fprintf(stderr, "%d/%d UnmapBuffer payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded UnmapBuffer payload contract: %d checks passed\n", checks);
    return 0;
}

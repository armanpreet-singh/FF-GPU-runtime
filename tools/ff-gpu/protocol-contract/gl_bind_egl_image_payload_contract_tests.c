#include "express-gpu/express_gpu_gl_bind_egl_image_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;

static uint32_t out_target;
static uint64_t out_image;
static uint32_t out_texture;
static uint32_t out_share_texture;
static uint64_t out_share_context;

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
    out_image = UINT64_MAX;
    out_texture = UINT32_MAX;
    out_share_texture = UINT32_MAX;
    out_share_context = UINT64_MAX;
}

static int outputs_cleared(void)
{
    return out_target == 0 && out_image == 0 && out_texture == 0 &&
        out_share_texture == 0 && out_share_context == 0;
}

static void write_record(unsigned char *payload, uint32_t target,
    uint64_t image, uint32_t texture, uint32_t share_texture,
    uint64_t share_context)
{
    size_t offset = 0;

#define WRITE_FIELD(value) do { \
    memcpy(payload + offset, &(value), sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    WRITE_FIELD(target);
    WRITE_FIELD(image);
    WRITE_FIELD(texture);
    WRITE_FIELD(share_texture);
    WRITE_FIELD(share_context);
#undef WRITE_FIELD
}

static int decode_with_missing_output(const void *payload,
    size_t payload_bytes, int missing)
{
    switch (missing) {
    case 0:
        return express_gpu_gl_bind_egl_image_payload_layout(payload,
            payload_bytes, NULL, &out_image, &out_texture,
            &out_share_texture, &out_share_context);
    case 1:
        return express_gpu_gl_bind_egl_image_payload_layout(payload,
            payload_bytes, &out_target, NULL, &out_texture,
            &out_share_texture, &out_share_context);
    case 2:
        return express_gpu_gl_bind_egl_image_payload_layout(payload,
            payload_bytes, &out_target, &out_image, NULL,
            &out_share_texture, &out_share_context);
    case 3:
        return express_gpu_gl_bind_egl_image_payload_layout(payload,
            payload_bytes, &out_target, &out_image, &out_texture,
            NULL, &out_share_context);
    case 4:
        return express_gpu_gl_bind_egl_image_payload_layout(payload,
            payload_bytes, &out_target, &out_image, &out_texture,
            &out_share_texture, NULL);
    default:
        return 0;
    }
}

static int outputs_cleared_except(int missing)
{
    if (missing != 0 && out_target != 0) return 0;
    if (missing != 1 && out_image != 0) return 0;
    if (missing != 2 && out_texture != 0) return 0;
    if (missing != 3 && out_share_texture != 0) return 0;
    if (missing != 4 && out_share_context != 0) return 0;
    return 1;
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x0DE1);
    uint64_t image = UINT64_C(0xFEDCBA9876543210);
    uint32_t texture = UINT32_C(0x80000001);
    uint32_t share_texture = UINT32_MAX;
    uint64_t share_context = UINT64_C(0x0123456789ABCDEF);
    int missing;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, target, image, texture, share_texture,
        share_context);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 28u,
        "glBindEGLImage wire header is exactly 28 bytes");
    reset_outputs();
    check(express_gpu_gl_bind_egl_image_payload_layout(unaligned,
              required_bytes, &out_target, &out_image, &out_texture,
              &out_share_texture, &out_share_context),
        "glBindEGLImage decodes an unaligned exact-size header");
    check(out_target == target && out_image == image &&
              out_texture == texture && out_share_texture == share_texture &&
              out_share_context == share_context,
        "glBindEGLImage preserves all five fields and their order");

    reset_outputs();
    check(express_gpu_gl_bind_egl_image_payload_layout(unaligned,
              sizeof(storage) - 1u, &out_target, &out_image, &out_texture,
              &out_share_texture, &out_share_context),
        "glBindEGLImage ignores bytes beyond the fixed header");
    check(out_target == target && out_image == image &&
              out_texture == texture && out_share_texture == share_texture &&
              out_share_context == share_context,
        "glBindEGLImage descriptor-tail bytes do not alter decoded fields");

    target = UINT32_MAX;
    image = UINT64_MAX;
    texture = UINT32_C(0x80000000);
    share_texture = 0;
    share_context = UINT64_C(0x8000000000000001);
    write_record(unaligned, target, image, texture, share_texture,
        share_context);
    reset_outputs();
    check(express_gpu_gl_bind_egl_image_payload_layout(unaligned,
              required_bytes, &out_target, &out_image, &out_texture,
              &out_share_texture, &out_share_context),
        "glBindEGLImage accepts high-bit and maximum field values");
    check(out_target == UINT32_MAX && out_image == UINT64_MAX &&
              out_texture == UINT32_C(0x80000000) &&
              out_share_texture == 0 &&
              out_share_context == UINT64_C(0x8000000000000001),
        "glBindEGLImage preserves 32-bit and 64-bit unsigned bit patterns");

    reset_outputs();
    check(!express_gpu_gl_bind_egl_image_payload_layout(unaligned,
              required_bytes - 1u, &out_target, &out_image, &out_texture,
              &out_share_texture, &out_share_context),
        "glBindEGLImage rejects a truncated header");
    check(outputs_cleared(),
        "glBindEGLImage clears all outputs after truncation");

    reset_outputs();
    check(!express_gpu_gl_bind_egl_image_payload_layout(NULL,
              required_bytes, &out_target, &out_image, &out_texture,
              &out_share_texture, &out_share_context),
        "glBindEGLImage rejects null input");
    check(outputs_cleared(),
        "glBindEGLImage clears all outputs after null input");

    for (missing = 0; missing < 5; ++missing) {
        char message[96];
        reset_outputs();
        (void)snprintf(message, sizeof(message),
            "glBindEGLImage rejects missing output %d", missing);
        check(!decode_with_missing_output(unaligned, required_bytes, missing),
            message);
        check(outputs_cleared_except(missing),
            "glBindEGLImage clears every supplied output");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d glBindEGLImage payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded glBindEGLImage payload contract: %d checks passed\n", checks);
    return 0;
}

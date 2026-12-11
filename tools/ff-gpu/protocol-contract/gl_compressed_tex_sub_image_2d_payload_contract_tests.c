#include "express-gpu/express_gpu_gl_compressed_tex_sub_image_2d_payload.h"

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
    int32_t level, int32_t xoffset, int32_t yoffset, int32_t width,
    int32_t height, uint32_t format, int32_t image_size)
{
    size_t offset = 0;

    memcpy(payload + offset, &target, sizeof(target));
    offset += sizeof(target);
    memcpy(payload + offset, &level, sizeof(level));
    offset += sizeof(level);
    memcpy(payload + offset, &xoffset, sizeof(xoffset));
    offset += sizeof(xoffset);
    memcpy(payload + offset, &yoffset, sizeof(yoffset));
    offset += sizeof(yoffset);
    memcpy(payload + offset, &width, sizeof(width));
    offset += sizeof(width);
    memcpy(payload + offset, &height, sizeof(height));
    offset += sizeof(height);
    memcpy(payload + offset, &format, sizeof(format));
    offset += sizeof(format);
    memcpy(payload + offset, &image_size, sizeof(image_size));
}

#define RESET_OUTPUTS() do { \
    decoded_target = UINT32_MAX; \
    decoded_level = 1; \
    decoded_xoffset = 2; \
    decoded_yoffset = 3; \
    decoded_width = 4; \
    decoded_height = 5; \
    decoded_format = UINT32_MAX; \
    decoded_image_size = 6; \
} while (0)

#define CHECK_ALL_CLEARED() ( \
    decoded_target == 0 && decoded_level == 0 && decoded_xoffset == 0 && \
    decoded_yoffset == 0 && decoded_width == 0 && decoded_height == 0 && \
    decoded_format == 0 && decoded_image_size == 0)

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x8D64);
    int32_t level = -3;
    int32_t xoffset = -17;
    int32_t yoffset = 29;
    int32_t width = 4096;
    int32_t height = 2048;
    uint32_t format = UINT32_C(0x8C00);
    int32_t image_size = 1234567;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    int32_t decoded_xoffset = 0;
    int32_t decoded_yoffset = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    uint32_t decoded_format = 0;
    int32_t decoded_image_size = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, target, level, xoffset, yoffset, width, height,
        format, image_size);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 32u,
        "CompressedTexSubImage2D wire header is exactly 32 bytes");
    check(express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level, &decoded_xoffset,
              &decoded_yoffset, &decoded_width, &decoded_height,
              &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D decodes an unaligned exact-size header");
    check(decoded_target == target && decoded_level == level &&
              decoded_xoffset == xoffset && decoded_yoffset == yoffset,
        "CompressedTexSubImage2D preserves target, level and offset ordering");
    check(decoded_width == width && decoded_height == height &&
              decoded_format == format && decoded_image_size == image_size,
        "CompressedTexSubImage2D preserves dimensions, format and image size");

    RESET_OUTPUTS();
    check(express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_level,
              &decoded_xoffset, &decoded_yoffset, &decoded_width,
              &decoded_height, &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D ignores bytes after its fixed header");
    check(decoded_target == target && decoded_level == level &&
              decoded_xoffset == xoffset && decoded_yoffset == yoffset &&
              decoded_width == width && decoded_height == height &&
              decoded_format == format && decoded_image_size == image_size,
        "CompressedTexSubImage2D tail bytes do not alter decoded fields");

    write_record(unaligned, UINT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN,
        INT32_MAX, INT32_MIN, UINT32_C(0x80000001), INT32_MAX);
    check(express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level, &decoded_xoffset,
              &decoded_yoffset, &decoded_width, &decoded_height,
              &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D accepts signed 32-bit boundary values");
    check(decoded_target == UINT32_MAX && decoded_level == INT32_MIN &&
              decoded_xoffset == INT32_MAX && decoded_yoffset == INT32_MIN &&
              decoded_width == INT32_MAX && decoded_height == INT32_MIN &&
              decoded_format == UINT32_C(0x80000001) &&
              decoded_image_size == INT32_MAX,
        "CompressedTexSubImage2D preserves all signed values and enum bits");

    RESET_OUTPUTS();
    check(!express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_level,
              &decoded_xoffset, &decoded_yoffset, &decoded_width,
              &decoded_height, &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D rejects a truncated header");
    check(CHECK_ALL_CLEARED(),
        "CompressedTexSubImage2D clears all outputs after truncation");

    RESET_OUTPUTS();
    check(!express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(NULL,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_xoffset, &decoded_yoffset, &decoded_width,
              &decoded_height, &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D rejects null input");
    check(CHECK_ALL_CLEARED(),
        "CompressedTexSubImage2D clears all outputs after null input");

#define CHECK_MISSING_OUTPUT(call, description, cleared) do { \
    RESET_OUTPUTS(); \
    check(!(call), description); \
    check((cleared), "CompressedTexSubImage2D clears every supplied output"); \
} while (0)

    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, NULL, &decoded_level, &decoded_xoffset,
            &decoded_yoffset, &decoded_width, &decoded_height,
            &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D rejects missing target output",
        decoded_level == 0 && decoded_xoffset == 0 && decoded_yoffset == 0 &&
            decoded_width == 0 && decoded_height == 0 &&
            decoded_format == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, &decoded_target, NULL, &decoded_xoffset,
            &decoded_yoffset, &decoded_width, &decoded_height,
            &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D rejects missing level output",
        decoded_target == 0 && decoded_xoffset == 0 && decoded_yoffset == 0 &&
            decoded_width == 0 && decoded_height == 0 &&
            decoded_format == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level, NULL,
            &decoded_yoffset, &decoded_width, &decoded_height,
            &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D rejects missing xoffset output",
        decoded_target == 0 && decoded_level == 0 && decoded_yoffset == 0 &&
            decoded_width == 0 && decoded_height == 0 &&
            decoded_format == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level,
            &decoded_xoffset, NULL, &decoded_width, &decoded_height,
            &decoded_format, &decoded_image_size),
        "CompressedTexSubImage2D rejects missing yoffset output",
        decoded_target == 0 && decoded_level == 0 && decoded_xoffset == 0 &&
            decoded_width == 0 && decoded_height == 0 &&
            decoded_format == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level, &decoded_xoffset,
            &decoded_yoffset, NULL, &decoded_height, &decoded_format,
            &decoded_image_size),
        "CompressedTexSubImage2D rejects missing width output",
        decoded_target == 0 && decoded_level == 0 && decoded_xoffset == 0 &&
            decoded_yoffset == 0 && decoded_height == 0 &&
            decoded_format == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level, &decoded_xoffset,
            &decoded_yoffset, &decoded_width, NULL, &decoded_format,
            &decoded_image_size),
        "CompressedTexSubImage2D rejects missing height output",
        decoded_target == 0 && decoded_level == 0 && decoded_xoffset == 0 &&
            decoded_yoffset == 0 && decoded_width == 0 &&
            decoded_format == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level, &decoded_xoffset,
            &decoded_yoffset, &decoded_width, &decoded_height, NULL,
            &decoded_image_size),
        "CompressedTexSubImage2D rejects missing format output",
        decoded_target == 0 && decoded_level == 0 && decoded_xoffset == 0 &&
            decoded_yoffset == 0 && decoded_width == 0 && decoded_height == 0 &&
            decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level, &decoded_xoffset,
            &decoded_yoffset, &decoded_width, &decoded_height,
            &decoded_format, NULL),
        "CompressedTexSubImage2D rejects missing image-size output",
        decoded_target == 0 && decoded_level == 0 && decoded_xoffset == 0 &&
            decoded_yoffset == 0 && decoded_width == 0 && decoded_height == 0 &&
            decoded_format == 0);

#undef CHECK_MISSING_OUTPUT
#undef CHECK_ALL_CLEARED
#undef RESET_OUTPUTS

    if (failures != 0) {
        fprintf(stderr, "%d/%d CompressedTexSubImage2D payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded CompressedTexSubImage2D payload contract: %d checks passed\n",
        checks);
    return 0;
}

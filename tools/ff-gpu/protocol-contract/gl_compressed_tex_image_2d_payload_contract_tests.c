#include "express-gpu/express_gpu_gl_compressed_tex_image_2d_payload.h"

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
    int32_t level, uint32_t internalformat, int32_t width, int32_t height,
    int32_t border, int32_t image_size)
{
    size_t offset = 0;

    memcpy(payload + offset, &target, sizeof(target));
    offset += sizeof(target);
    memcpy(payload + offset, &level, sizeof(level));
    offset += sizeof(level);
    memcpy(payload + offset, &internalformat, sizeof(internalformat));
    offset += sizeof(internalformat);
    memcpy(payload + offset, &width, sizeof(width));
    offset += sizeof(width);
    memcpy(payload + offset, &height, sizeof(height));
    offset += sizeof(height);
    memcpy(payload + offset, &border, sizeof(border));
    offset += sizeof(border);
    memcpy(payload + offset, &image_size, sizeof(image_size));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_2D_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_2D_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x8D64);
    int32_t level = -3;
    uint32_t internalformat = UINT32_C(0x8C00);
    int32_t width = 4096;
    int32_t height = 2048;
    int32_t border = 0;
    int32_t image_size = 1234567;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    uint32_t decoded_internalformat = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    int32_t decoded_border = 0;
    int32_t decoded_image_size = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, target, level, internalformat, width, height,
        border, image_size);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 28u,
        "CompressedTexImage2D wire header is exactly 28 bytes");
    check(express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_border, &decoded_image_size),
        "CompressedTexImage2D decodes an unaligned exact-size header");
    check(decoded_target == target && decoded_level == level,
        "CompressedTexImage2D preserves target and signed level order");
    check(decoded_internalformat == internalformat &&
              decoded_width == width && decoded_height == height,
        "CompressedTexImage2D preserves format and dimensions");
    check(decoded_border == border && decoded_image_size == image_size,
        "CompressedTexImage2D preserves border and image-size fields");

    decoded_target = 0;
    decoded_level = 0;
    decoded_internalformat = 0;
    decoded_width = 0;
    decoded_height = 0;
    decoded_border = 0;
    decoded_image_size = 0;
    check(express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_border, &decoded_image_size),
        "CompressedTexImage2D ignores bytes after its fixed header");
    check(decoded_target == target && decoded_level == level &&
              decoded_internalformat == internalformat &&
              decoded_width == width && decoded_height == height &&
              decoded_border == border && decoded_image_size == image_size,
        "CompressedTexImage2D tail bytes do not alter decoded fields");

    write_record(unaligned, UINT32_C(0xFFFFFFFF), INT32_MIN,
        UINT32_C(0x80000001), INT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN);
    check(express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_border, &decoded_image_size),
        "CompressedTexImage2D accepts signed 32-bit boundary values");
    check(decoded_target == UINT32_C(0xFFFFFFFF) &&
              decoded_level == INT32_MIN &&
              decoded_internalformat == UINT32_C(0x80000001) &&
              decoded_width == INT32_MAX && decoded_height == INT32_MIN &&
              decoded_border == INT32_MAX && decoded_image_size == INT32_MIN,
        "CompressedTexImage2D preserves all 32-bit field patterns");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_border, &decoded_image_size),
        "CompressedTexImage2D rejects a truncated header");
    check(decoded_target == 0 && decoded_level == 0 &&
              decoded_internalformat == 0 && decoded_width == 0 &&
              decoded_height == 0 && decoded_border == 0 &&
              decoded_image_size == 0,
        "CompressedTexImage2D clears all outputs after truncation");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(NULL,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_border, &decoded_image_size),
        "CompressedTexImage2D rejects null input");
    check(decoded_target == 0 && decoded_level == 0 &&
              decoded_internalformat == 0 && decoded_width == 0 &&
              decoded_height == 0 && decoded_border == 0 &&
              decoded_image_size == 0,
        "CompressedTexImage2D clears all outputs after null input");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, NULL, &decoded_level, &decoded_internalformat,
              &decoded_width, &decoded_height, &decoded_border,
              &decoded_image_size),
        "CompressedTexImage2D rejects missing target output");
    check(decoded_level == 0 && decoded_internalformat == 0 &&
              decoded_width == 0 && decoded_height == 0 &&
              decoded_border == 0 && decoded_image_size == 0,
        "CompressedTexImage2D clears supplied outputs when target is missing");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, NULL, &decoded_internalformat,
              &decoded_width, &decoded_height, &decoded_border,
              &decoded_image_size),
        "CompressedTexImage2D rejects missing level output");
    check(decoded_target == 0 && decoded_internalformat == 0 &&
              decoded_width == 0 && decoded_height == 0 &&
              decoded_border == 0 && decoded_image_size == 0,
        "CompressedTexImage2D clears supplied outputs when level is missing");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level, NULL,
              &decoded_width, &decoded_height, &decoded_border,
              &decoded_image_size),
        "CompressedTexImage2D rejects missing internalformat output");
    check(decoded_target == 0 && decoded_level == 0 &&
              decoded_width == 0 && decoded_height == 0 &&
              decoded_border == 0 && decoded_image_size == 0,
        "CompressedTexImage2D clears supplied outputs when internalformat is missing");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, NULL, &decoded_height, &decoded_border,
              &decoded_image_size),
        "CompressedTexImage2D rejects missing width output");
    check(decoded_target == 0 && decoded_level == 0 &&
              decoded_internalformat == 0 && decoded_height == 0 &&
              decoded_border == 0 && decoded_image_size == 0,
        "CompressedTexImage2D clears supplied outputs when width is missing");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, NULL, &decoded_border,
              &decoded_image_size),
        "CompressedTexImage2D rejects missing height output");
    check(decoded_target == 0 && decoded_level == 0 &&
              decoded_internalformat == 0 && decoded_width == 0 &&
              decoded_border == 0 && decoded_image_size == 0,
        "CompressedTexImage2D clears supplied outputs when height is missing");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height, NULL,
              &decoded_image_size),
        "CompressedTexImage2D rejects missing border output");
    check(decoded_target == 0 && decoded_level == 0 &&
              decoded_internalformat == 0 && decoded_width == 0 &&
              decoded_height == 0 && decoded_image_size == 0,
        "CompressedTexImage2D clears supplied outputs when border is missing");

    decoded_target = UINT32_MAX;
    decoded_level = 1;
    decoded_internalformat = UINT32_MAX;
    decoded_width = 2;
    decoded_height = 3;
    decoded_border = 4;
    decoded_image_size = 5;
    check(!express_gpu_gl_compressed_tex_image_2d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_border, NULL),
        "CompressedTexImage2D rejects missing image-size output");
    check(decoded_target == 0 && decoded_level == 0 &&
              decoded_internalformat == 0 && decoded_width == 0 &&
              decoded_height == 0 && decoded_border == 0,
        "CompressedTexImage2D clears supplied outputs when image-size is missing");

    if (failures != 0) {
        fprintf(stderr, "%d/%d CompressedTexImage2D payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded CompressedTexImage2D payload contract: %d checks passed\n",
        checks);
    return 0;
}

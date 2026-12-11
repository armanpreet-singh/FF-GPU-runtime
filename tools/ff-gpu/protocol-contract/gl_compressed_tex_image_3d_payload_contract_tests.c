#include "express-gpu/express_gpu_gl_compressed_tex_image_3d_payload.h"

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
    int32_t depth, int32_t border, int32_t image_size)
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
    memcpy(payload + offset, &depth, sizeof(depth));
    offset += sizeof(depth);
    memcpy(payload + offset, &border, sizeof(border));
    offset += sizeof(border);
    memcpy(payload + offset, &image_size, sizeof(image_size));
}

#define RESET_OUTPUTS() do { \
    decoded_target = UINT32_MAX; \
    decoded_level = 1; \
    decoded_internalformat = UINT32_MAX; \
    decoded_width = 2; \
    decoded_height = 3; \
    decoded_depth = 4; \
    decoded_border = 5; \
    decoded_image_size = 6; \
} while (0)

#define CHECK_ALL_CLEARED() ( \
    decoded_target == 0 && decoded_level == 0 && \
    decoded_internalformat == 0 && decoded_width == 0 && \
    decoded_height == 0 && decoded_depth == 0 && decoded_border == 0 && \
    decoded_image_size == 0)

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x806F);
    int32_t level = -3;
    uint32_t internalformat = UINT32_C(0x83F1);
    int32_t width = 1024;
    int32_t height = 512;
    int32_t depth = 64;
    int32_t border = 0;
    int32_t image_size = 1234567;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    uint32_t decoded_internalformat = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    int32_t decoded_depth = 0;
    int32_t decoded_border = 0;
    int32_t decoded_image_size = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, target, level, internalformat, width, height,
        depth, border, image_size);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 32u,
        "CompressedTexImage3D wire header is exactly 32 bytes");
    check(express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_image_size),
        "CompressedTexImage3D decodes an unaligned exact-size header");
    check(decoded_target == target && decoded_level == level &&
              decoded_internalformat == internalformat,
        "CompressedTexImage3D preserves target, level and internal-format ordering");
    check(decoded_width == width && decoded_height == height &&
              decoded_depth == depth && decoded_border == border &&
              decoded_image_size == image_size,
        "CompressedTexImage3D preserves dimensions, border and image size");

    RESET_OUTPUTS();
    check(express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_image_size),
        "CompressedTexImage3D ignores bytes after its fixed header");
    check(decoded_target == target && decoded_level == level &&
              decoded_internalformat == internalformat &&
              decoded_width == width && decoded_height == height &&
              decoded_depth == depth && decoded_border == border &&
              decoded_image_size == image_size,
        "CompressedTexImage3D tail bytes do not alter decoded fields");

    write_record(unaligned, UINT32_MAX, INT32_MIN, UINT32_C(0x80000001),
        INT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN, INT32_MAX);
    check(express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_image_size),
        "CompressedTexImage3D accepts signed 32-bit boundary values");
    check(decoded_target == UINT32_MAX && decoded_level == INT32_MIN &&
              decoded_internalformat == UINT32_C(0x80000001) &&
              decoded_width == INT32_MAX && decoded_height == INT32_MIN &&
              decoded_depth == INT32_MAX && decoded_border == INT32_MIN &&
              decoded_image_size == INT32_MAX,
        "CompressedTexImage3D preserves signed values and enum bit patterns");

    RESET_OUTPUTS();
    check(!express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_image_size),
        "CompressedTexImage3D rejects a truncated header");
    check(CHECK_ALL_CLEARED(),
        "CompressedTexImage3D clears all outputs after truncation");

    RESET_OUTPUTS();
    check(!express_gpu_gl_compressed_tex_image_3d_payload_layout(NULL,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_image_size),
        "CompressedTexImage3D rejects null input");
    check(CHECK_ALL_CLEARED(),
        "CompressedTexImage3D clears all outputs after null input");

#define CHECK_MISSING_OUTPUT(call, description, cleared) do { \
    RESET_OUTPUTS(); \
    check(!(call), description); \
    check((cleared), "CompressedTexImage3D clears every supplied output"); \
} while (0)

    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, NULL, &decoded_level, &decoded_internalformat,
            &decoded_width, &decoded_height, &decoded_depth, &decoded_border,
            &decoded_image_size),
        "CompressedTexImage3D rejects missing target output",
        decoded_level == 0 && decoded_internalformat == 0 &&
            decoded_width == 0 && decoded_height == 0 && decoded_depth == 0 &&
            decoded_border == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, &decoded_target, NULL, &decoded_internalformat,
            &decoded_width, &decoded_height, &decoded_depth, &decoded_border,
            &decoded_image_size),
        "CompressedTexImage3D rejects missing level output",
        decoded_target == 0 && decoded_internalformat == 0 &&
            decoded_width == 0 && decoded_height == 0 && decoded_depth == 0 &&
            decoded_border == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level, NULL,
            &decoded_width, &decoded_height, &decoded_depth, &decoded_border,
            &decoded_image_size),
        "CompressedTexImage3D rejects missing internal-format output",
        decoded_target == 0 && decoded_level == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_border == 0 &&
            decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level,
            &decoded_internalformat, NULL, &decoded_height, &decoded_depth,
            &decoded_border, &decoded_image_size),
        "CompressedTexImage3D rejects missing width output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_height == 0 &&
            decoded_depth == 0 && decoded_border == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level,
            &decoded_internalformat, &decoded_width, NULL, &decoded_depth,
            &decoded_border, &decoded_image_size),
        "CompressedTexImage3D rejects missing height output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_depth == 0 && decoded_border == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level,
            &decoded_internalformat, &decoded_width, &decoded_height, NULL,
            &decoded_border, &decoded_image_size),
        "CompressedTexImage3D rejects missing depth output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_border == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level,
            &decoded_internalformat, &decoded_width, &decoded_height,
            &decoded_depth, NULL, &decoded_image_size),
        "CompressedTexImage3D rejects missing border output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_image_size == 0);
    CHECK_MISSING_OUTPUT(
        express_gpu_gl_compressed_tex_image_3d_payload_layout(unaligned,
            required_bytes, &decoded_target, &decoded_level,
            &decoded_internalformat, &decoded_width, &decoded_height,
            &decoded_depth, &decoded_border, NULL),
        "CompressedTexImage3D rejects missing image-size output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_border == 0);

#undef CHECK_MISSING_OUTPUT
#undef CHECK_ALL_CLEARED
#undef RESET_OUTPUTS

    if (failures != 0) {
        fprintf(stderr, "%d/%d CompressedTexImage3D payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded CompressedTexImage3D payload contract: %d checks passed\n",
        checks);
    return 0;
}

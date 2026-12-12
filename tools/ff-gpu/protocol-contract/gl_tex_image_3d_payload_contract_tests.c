#include "express-gpu/express_gpu_gl_tex_image_3d_payload.h"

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
    int32_t level, int32_t internalformat, int32_t width, int32_t height,
    int32_t depth, int32_t border, uint32_t format, uint32_t type,
    int32_t buf_len)
{
    size_t offset = 0;

#define WRITE_FIELD(value) do { \
    memcpy(payload + offset, &(value), sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    WRITE_FIELD(target);
    WRITE_FIELD(level);
    WRITE_FIELD(internalformat);
    WRITE_FIELD(width);
    WRITE_FIELD(height);
    WRITE_FIELD(depth);
    WRITE_FIELD(border);
    WRITE_FIELD(format);
    WRITE_FIELD(type);
    WRITE_FIELD(buf_len);
#undef WRITE_FIELD
}

#define RESET_OUTPUTS() do { \
    decoded_target = UINT32_MAX; \
    decoded_level = 1; \
    decoded_internalformat = 2; \
    decoded_width = 3; \
    decoded_height = 4; \
    decoded_depth = 5; \
    decoded_border = 6; \
    decoded_format = UINT32_MAX; \
    decoded_type = UINT32_MAX; \
    decoded_buf_len = 7; \
} while (0)

#define ALL_OUTPUTS_CLEARED() ( \
    decoded_target == 0 && decoded_level == 0 && \
    decoded_internalformat == 0 && decoded_width == 0 && \
    decoded_height == 0 && decoded_depth == 0 && decoded_border == 0 && \
    decoded_format == 0 && decoded_type == 0 && decoded_buf_len == 0)

int main(void)
{
    const size_t required_bytes = EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x806F);
    int32_t level = -3;
    int32_t internalformat = -4;
    int32_t width = 1024;
    int32_t height = 512;
    int32_t depth = 64;
    int32_t border = -1;
    uint32_t format = UINT32_C(0x80E1);
    uint32_t type = UINT32_C(0x1401);
    int32_t buf_len = INT32_MAX;
    uint32_t decoded_target = 0;
    int32_t decoded_level = 0;
    int32_t decoded_internalformat = 0;
    int32_t decoded_width = 0;
    int32_t decoded_height = 0;
    int32_t decoded_depth = 0;
    int32_t decoded_border = 0;
    uint32_t decoded_format = 0;
    uint32_t decoded_type = 0;
    int32_t decoded_buf_len = 0;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, target, level, internalformat, width, height,
        depth, border, format, type, buf_len);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 40u,
        "TexImage3D wire header is exactly 40 bytes");
    check(express_gpu_gl_tex_image_3d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_format,
              &decoded_type, &decoded_buf_len),
        "TexImage3D decodes an unaligned exact-size header");
    check(decoded_target == target && decoded_level == level &&
              decoded_internalformat == internalformat &&
              decoded_width == width && decoded_height == height &&
              decoded_depth == depth && decoded_border == border,
        "TexImage3D preserves target, signed values and field ordering");
    check(decoded_format == format && decoded_type == type &&
              decoded_buf_len == buf_len,
        "TexImage3D preserves format, type and buffer length");

    RESET_OUTPUTS();
    check(express_gpu_gl_tex_image_3d_payload_layout(unaligned,
              sizeof(storage) - 1u, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_format,
              &decoded_type, &decoded_buf_len),
        "TexImage3D ignores bytes beyond its fixed header");
    check(decoded_target == target && decoded_level == level &&
              decoded_internalformat == internalformat &&
              decoded_width == width && decoded_height == height &&
              decoded_depth == depth && decoded_border == border &&
              decoded_format == format && decoded_type == type &&
              decoded_buf_len == buf_len,
        "TexImage3D descriptor-tail bytes do not alter decoded fields");

    write_record(unaligned, UINT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN,
        INT32_MAX, INT32_MIN, INT32_MAX, UINT32_C(0x80000001),
        UINT32_MAX, INT32_MIN);
    check(express_gpu_gl_tex_image_3d_payload_layout(unaligned,
              required_bytes, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_format,
              &decoded_type, &decoded_buf_len),
        "TexImage3D accepts signed 32-bit boundary values");
    check(decoded_target == UINT32_MAX && decoded_level == INT32_MIN &&
              decoded_internalformat == INT32_MAX &&
              decoded_width == INT32_MIN && decoded_height == INT32_MAX &&
              decoded_depth == INT32_MIN && decoded_border == INT32_MAX &&
              decoded_format == UINT32_C(0x80000001) &&
              decoded_type == UINT32_MAX && decoded_buf_len == INT32_MIN,
        "TexImage3D preserves signed boundaries and enum bit patterns");

    RESET_OUTPUTS();
    check(!express_gpu_gl_tex_image_3d_payload_layout(unaligned,
              required_bytes - 1u, &decoded_target, &decoded_level,
              &decoded_internalformat, &decoded_width, &decoded_height,
              &decoded_depth, &decoded_border, &decoded_format,
              &decoded_type, &decoded_buf_len),
        "TexImage3D rejects a truncated header");
    check(ALL_OUTPUTS_CLEARED(),
        "TexImage3D clears all outputs after truncation");

    RESET_OUTPUTS();
    check(!express_gpu_gl_tex_image_3d_payload_layout(NULL, required_bytes,
              &decoded_target, &decoded_level, &decoded_internalformat,
              &decoded_width, &decoded_height, &decoded_depth,
              &decoded_border, &decoded_format, &decoded_type,
              &decoded_buf_len),
        "TexImage3D rejects null input");
    check(ALL_OUTPUTS_CLEARED(),
        "TexImage3D clears all outputs after null input");

#define CHECK_MISSING_OUTPUT(description, cleared, ...) do { \
    RESET_OUTPUTS(); \
    check(!express_gpu_gl_tex_image_3d_payload_layout(unaligned, \
        required_bytes, __VA_ARGS__), description); \
    check((cleared), "TexImage3D clears every supplied output"); \
} while (0)

    CHECK_MISSING_OUTPUT("TexImage3D rejects missing target output",
        decoded_level == 0 && decoded_internalformat == 0 &&
            decoded_width == 0 && decoded_height == 0 && decoded_depth == 0 &&
            decoded_border == 0 && decoded_format == 0 && decoded_type == 0 &&
            decoded_buf_len == 0,
        NULL, &decoded_level, &decoded_internalformat, &decoded_width,
        &decoded_height, &decoded_depth, &decoded_border, &decoded_format,
        &decoded_type, &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing level output",
        decoded_target == 0 && decoded_internalformat == 0 &&
            decoded_width == 0 && decoded_height == 0 && decoded_depth == 0 &&
            decoded_border == 0 && decoded_format == 0 && decoded_type == 0 &&
            decoded_buf_len == 0,
        &decoded_target, NULL, &decoded_internalformat, &decoded_width,
        &decoded_height, &decoded_depth, &decoded_border, &decoded_format,
        &decoded_type, &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing internalformat output",
        decoded_target == 0 && decoded_level == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_border == 0 &&
            decoded_format == 0 && decoded_type == 0 && decoded_buf_len == 0,
        &decoded_target, &decoded_level, NULL, &decoded_width, &decoded_height,
        &decoded_depth, &decoded_border, &decoded_format, &decoded_type,
        &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing width output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_height == 0 &&
            decoded_depth == 0 && decoded_border == 0 && decoded_format == 0 &&
            decoded_type == 0 && decoded_buf_len == 0,
        &decoded_target, &decoded_level, &decoded_internalformat, NULL,
        &decoded_height, &decoded_depth, &decoded_border, &decoded_format,
        &decoded_type, &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing height output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_depth == 0 && decoded_border == 0 && decoded_format == 0 &&
            decoded_type == 0 && decoded_buf_len == 0,
        &decoded_target, &decoded_level, &decoded_internalformat, &decoded_width,
        NULL, &decoded_depth, &decoded_border, &decoded_format, &decoded_type,
        &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing depth output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_border == 0 && decoded_format == 0 &&
            decoded_type == 0 && decoded_buf_len == 0,
        &decoded_target, &decoded_level, &decoded_internalformat, &decoded_width,
        &decoded_height, NULL, &decoded_border, &decoded_format, &decoded_type,
        &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing border output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_format == 0 &&
            decoded_type == 0 && decoded_buf_len == 0,
        &decoded_target, &decoded_level, &decoded_internalformat, &decoded_width,
        &decoded_height, &decoded_depth, NULL, &decoded_format, &decoded_type,
        &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing format output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_border == 0 &&
            decoded_type == 0 && decoded_buf_len == 0,
        &decoded_target, &decoded_level, &decoded_internalformat, &decoded_width,
        &decoded_height, &decoded_depth, &decoded_border, NULL, &decoded_type,
        &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing type output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_border == 0 &&
            decoded_format == 0 && decoded_buf_len == 0,
        &decoded_target, &decoded_level, &decoded_internalformat, &decoded_width,
        &decoded_height, &decoded_depth, &decoded_border, &decoded_format, NULL,
        &decoded_buf_len);
    CHECK_MISSING_OUTPUT("TexImage3D rejects missing buf_len output",
        decoded_target == 0 && decoded_level == 0 &&
            decoded_internalformat == 0 && decoded_width == 0 &&
            decoded_height == 0 && decoded_depth == 0 && decoded_border == 0 &&
            decoded_format == 0 && decoded_type == 0,
        &decoded_target, &decoded_level, &decoded_internalformat, &decoded_width,
        &decoded_height, &decoded_depth, &decoded_border, &decoded_format,
        &decoded_type, NULL);

#undef CHECK_MISSING_OUTPUT
#undef ALL_OUTPUTS_CLEARED
#undef RESET_OUTPUTS

    if (failures != 0) {
        fprintf(stderr, "%d/%d TexImage3D payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded TexImage3D payload contract: %d checks passed\n", checks);
    return 0;
}

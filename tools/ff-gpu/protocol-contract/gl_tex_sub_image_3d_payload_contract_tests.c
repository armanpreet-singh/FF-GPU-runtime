#include "express-gpu/express_gpu_gl_tex_sub_image_3d_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;

static uint32_t out_target;
static int32_t out_level;
static int32_t out_xoffset;
static int32_t out_yoffset;
static int32_t out_zoffset;
static int32_t out_width;
static int32_t out_height;
static int32_t out_depth;
static uint32_t out_format;
static uint32_t out_type;
static int32_t out_buf_len;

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
    out_level = 1;
    out_xoffset = 2;
    out_yoffset = 3;
    out_zoffset = 4;
    out_width = 5;
    out_height = 6;
    out_depth = 7;
    out_format = UINT32_MAX;
    out_type = UINT32_MAX;
    out_buf_len = 8;
}

static int outputs_cleared(void)
{
    return out_target == 0 && out_level == 0 && out_xoffset == 0 &&
        out_yoffset == 0 && out_zoffset == 0 && out_width == 0 &&
        out_height == 0 && out_depth == 0 && out_format == 0 &&
        out_type == 0 && out_buf_len == 0;
}

static void write_record(unsigned char *payload, uint32_t target,
    int32_t level, int32_t xoffset, int32_t yoffset, int32_t zoffset,
    int32_t width, int32_t height, int32_t depth, uint32_t format,
    uint32_t type, int32_t buf_len)
{
    size_t offset = 0;

#define WRITE_FIELD(value) do { \
    memcpy(payload + offset, &(value), sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    WRITE_FIELD(target);
    WRITE_FIELD(level);
    WRITE_FIELD(xoffset);
    WRITE_FIELD(yoffset);
    WRITE_FIELD(zoffset);
    WRITE_FIELD(width);
    WRITE_FIELD(height);
    WRITE_FIELD(depth);
    WRITE_FIELD(format);
    WRITE_FIELD(type);
    WRITE_FIELD(buf_len);
#undef WRITE_FIELD
}

static int decode_with_missing_output(const void *payload,
    size_t payload_bytes, int missing)
{
    switch (missing) {
    case 0:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, NULL, &out_level, &out_xoffset, &out_yoffset,
            &out_zoffset, &out_width, &out_height, &out_depth,
            &out_format, &out_type, &out_buf_len);
    case 1:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, NULL, &out_xoffset, &out_yoffset,
            &out_zoffset, &out_width, &out_height, &out_depth,
            &out_format, &out_type, &out_buf_len);
    case 2:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, NULL, &out_yoffset,
            &out_zoffset, &out_width, &out_height, &out_depth,
            &out_format, &out_type, &out_buf_len);
    case 3:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, NULL,
            &out_zoffset, &out_width, &out_height, &out_depth,
            &out_format, &out_type, &out_buf_len);
    case 4:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, &out_yoffset,
            NULL, &out_width, &out_height, &out_depth,
            &out_format, &out_type, &out_buf_len);
    case 5:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, &out_yoffset,
            &out_zoffset, NULL, &out_height, &out_depth,
            &out_format, &out_type, &out_buf_len);
    case 6:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, &out_yoffset,
            &out_zoffset, &out_width, NULL, &out_depth,
            &out_format, &out_type, &out_buf_len);
    case 7:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, &out_yoffset,
            &out_zoffset, &out_width, &out_height, NULL,
            &out_format, &out_type, &out_buf_len);
    case 8:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, &out_yoffset,
            &out_zoffset, &out_width, &out_height, &out_depth,
            NULL, &out_type, &out_buf_len);
    case 9:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, &out_yoffset,
            &out_zoffset, &out_width, &out_height, &out_depth,
            &out_format, NULL, &out_buf_len);
    case 10:
        return express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
            payload_bytes, &out_target, &out_level, &out_xoffset, &out_yoffset,
            &out_zoffset, &out_width, &out_height, &out_depth,
            &out_format, &out_type, NULL);
    default:
        return 0;
    }
}

static int outputs_cleared_except(int missing)
{
    const int32_t values[] = {
        out_level, out_xoffset, out_yoffset, out_zoffset,
        out_width, out_height, out_depth, out_buf_len
    };
    const int value_indexes[] = {1, 2, 3, 4, 5, 6, 7, 10};
    size_t i;

    if (missing != 0 && out_target != 0) return 0;
    if (missing != 8 && out_format != 0) return 0;
    if (missing != 9 && out_type != 0) return 0;
    for (i = 0; i < sizeof(value_indexes) / sizeof(value_indexes[0]); ++i) {
        if (missing != value_indexes[i] && values[i] != 0) return 0;
    }
    return 1;
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t target = UINT32_C(0x806F);
    int32_t level = -3;
    int32_t xoffset = -4;
    int32_t yoffset = 5;
    int32_t zoffset = -6;
    int32_t width = 1024;
    int32_t height = 512;
    int32_t depth = 64;
    uint32_t format = UINT32_C(0x80E1);
    uint32_t type = UINT32_C(0x1401);
    int32_t buf_len = INT32_MAX;
    int missing;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, target, level, xoffset, yoffset, zoffset,
        width, height, depth, format, type, buf_len);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 44u,
        "TexSubImage3D wire header is exactly 44 bytes");
    reset_outputs();
    check(express_gpu_gl_tex_sub_image_3d_payload_layout(unaligned,
              required_bytes, &out_target, &out_level, &out_xoffset,
              &out_yoffset, &out_zoffset, &out_width, &out_height,
              &out_depth, &out_format, &out_type, &out_buf_len),
        "TexSubImage3D decodes an unaligned exact-size header");
    check(out_target == target && out_level == level &&
              out_xoffset == xoffset && out_yoffset == yoffset &&
              out_zoffset == zoffset && out_width == width &&
              out_height == height && out_depth == depth,
        "TexSubImage3D preserves target, offsets, dimensions and field order");
    check(out_format == format && out_type == type && out_buf_len == buf_len,
        "TexSubImage3D preserves format, type and buffer length");

    reset_outputs();
    check(express_gpu_gl_tex_sub_image_3d_payload_layout(unaligned,
              sizeof(storage) - 1u, &out_target, &out_level, &out_xoffset,
              &out_yoffset, &out_zoffset, &out_width, &out_height,
              &out_depth, &out_format, &out_type, &out_buf_len),
        "TexSubImage3D ignores bytes beyond its fixed header");
    check(out_target == target && out_level == level &&
              out_xoffset == xoffset && out_yoffset == yoffset &&
              out_zoffset == zoffset && out_width == width &&
              out_height == height && out_depth == depth &&
              out_format == format && out_type == type &&
              out_buf_len == buf_len,
        "TexSubImage3D descriptor-tail bytes do not change decoded fields");

    write_record(unaligned, UINT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN,
        INT32_MAX, INT32_MIN, INT32_MAX, INT32_MIN,
        UINT32_C(0x80000001), UINT32_MAX, INT32_MIN);
    reset_outputs();
    check(express_gpu_gl_tex_sub_image_3d_payload_layout(unaligned,
              required_bytes, &out_target, &out_level, &out_xoffset,
              &out_yoffset, &out_zoffset, &out_width, &out_height,
              &out_depth, &out_format, &out_type, &out_buf_len),
        "TexSubImage3D accepts signed 32-bit boundary values");
    check(out_target == UINT32_MAX && out_level == INT32_MIN &&
              out_xoffset == INT32_MAX && out_yoffset == INT32_MIN &&
              out_zoffset == INT32_MAX && out_width == INT32_MIN &&
              out_height == INT32_MAX && out_depth == INT32_MIN &&
              out_format == UINT32_C(0x80000001) &&
              out_type == UINT32_MAX && out_buf_len == INT32_MIN,
        "TexSubImage3D preserves signed bounds and enum bit patterns");

    reset_outputs();
    check(!express_gpu_gl_tex_sub_image_3d_payload_layout(unaligned,
              required_bytes - 1u, &out_target, &out_level, &out_xoffset,
              &out_yoffset, &out_zoffset, &out_width, &out_height,
              &out_depth, &out_format, &out_type, &out_buf_len),
        "TexSubImage3D rejects a truncated header");
    check(outputs_cleared(),
        "TexSubImage3D clears all outputs after truncation");

    reset_outputs();
    check(!express_gpu_gl_tex_sub_image_3d_payload_layout(NULL,
              required_bytes, &out_target, &out_level, &out_xoffset,
              &out_yoffset, &out_zoffset, &out_width, &out_height,
              &out_depth, &out_format, &out_type, &out_buf_len),
        "TexSubImage3D rejects null input");
    check(outputs_cleared(),
        "TexSubImage3D clears all outputs after null input");

    for (missing = 0; missing < 11; ++missing) {
        char message[96];
        reset_outputs();
        (void)snprintf(message, sizeof(message),
            "TexSubImage3D rejects missing output %d", missing);
        check(!decode_with_missing_output(unaligned, required_bytes, missing),
            message);
        check(outputs_cleared_except(missing),
            "TexSubImage3D clears all supplied outputs when one is missing");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d TexSubImage3D payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded TexSubImage3D payload contract: %d checks passed\n", checks);
    return 0;
}

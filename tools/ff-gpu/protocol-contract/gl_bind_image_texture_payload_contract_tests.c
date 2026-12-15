#include "express-gpu/express_gpu_gl_bind_image_texture_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;

static uint32_t out_unit;
static uint32_t out_texture;
static int32_t out_level;
static uint8_t out_layered;
static int32_t out_layer;
static uint32_t out_access;
static uint32_t out_format;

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
    out_unit = UINT32_MAX;
    out_texture = UINT32_MAX;
    out_level = INT32_MAX;
    out_layered = UINT8_MAX;
    out_layer = INT32_MAX;
    out_access = UINT32_MAX;
    out_format = UINT32_MAX;
}

static int outputs_cleared(void)
{
    return out_unit == 0 && out_texture == 0 && out_level == 0 &&
        out_layered == 0 && out_layer == 0 && out_access == 0 &&
        out_format == 0;
}

static void write_record(unsigned char *payload, uint32_t unit,
    uint32_t texture, int32_t level, uint8_t layered, int32_t layer,
    uint32_t access, uint32_t format)
{
    size_t offset = 0;

#define WRITE_FIELD(value) do { \
    memcpy(payload + offset, &(value), sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    WRITE_FIELD(unit);
    WRITE_FIELD(texture);
    WRITE_FIELD(level);
    WRITE_FIELD(layered);
    WRITE_FIELD(layer);
    WRITE_FIELD(access);
    WRITE_FIELD(format);
#undef WRITE_FIELD
}

static int decode_missing_output(const void *payload,
    size_t payload_bytes, int missing)
{
    switch (missing) {
    case 0:
        return express_gpu_gl_bind_image_texture_payload_decode(payload,
            payload_bytes, NULL, &out_texture, &out_level, &out_layered,
            &out_layer, &out_access, &out_format);
    case 1:
        return express_gpu_gl_bind_image_texture_payload_decode(payload,
            payload_bytes, &out_unit, NULL, &out_level, &out_layered,
            &out_layer, &out_access, &out_format);
    case 2:
        return express_gpu_gl_bind_image_texture_payload_decode(payload,
            payload_bytes, &out_unit, &out_texture, NULL, &out_layered,
            &out_layer, &out_access, &out_format);
    case 3:
        return express_gpu_gl_bind_image_texture_payload_decode(payload,
            payload_bytes, &out_unit, &out_texture, &out_level, NULL,
            &out_layer, &out_access, &out_format);
    case 4:
        return express_gpu_gl_bind_image_texture_payload_decode(payload,
            payload_bytes, &out_unit, &out_texture, &out_level, &out_layered,
            NULL, &out_access, &out_format);
    case 5:
        return express_gpu_gl_bind_image_texture_payload_decode(payload,
            payload_bytes, &out_unit, &out_texture, &out_level, &out_layered,
            &out_layer, NULL, &out_format);
    case 6:
        return express_gpu_gl_bind_image_texture_payload_decode(payload,
            payload_bytes, &out_unit, &out_texture, &out_level, &out_layered,
            &out_layer, &out_access, NULL);
    default:
        return 0;
    }
}

static int supplied_outputs_cleared(int missing)
{
    if (missing != 0 && out_unit != 0) return 0;
    if (missing != 1 && out_texture != 0) return 0;
    if (missing != 2 && out_level != 0) return 0;
    if (missing != 3 && out_layered != 0) return 0;
    if (missing != 4 && out_layer != 0) return 0;
    if (missing != 5 && out_access != 0) return 0;
    if (missing != 6 && out_format != 0) return 0;
    return 1;
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint32_t unit = UINT32_C(0x80000001);
    uint32_t texture = UINT32_C(0xF1234567);
    int32_t level = -17;
    uint8_t layered = UINT8_C(0xA5);
    int32_t layer = INT32_MIN + 19;
    uint32_t access = UINT32_C(0x88B9);
    uint32_t format = UINT32_C(0x8058);
    int missing;

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, unit, texture, level, layered, layer, access,
        format);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    check(required_bytes == 25u,
        "glBindImageTexture guest header is exactly 25 packed bytes");
    reset_outputs();
    check(express_gpu_gl_bind_image_texture_payload_decode(unaligned,
              required_bytes, &out_unit, &out_texture, &out_level,
              &out_layered, &out_layer, &out_access, &out_format),
        "glBindImageTexture decodes an unaligned exact-size header");
    check(out_unit == unit && out_texture == texture &&
              out_level == level && out_layered == layered &&
              out_layer == layer && out_access == access &&
              out_format == format,
        "glBindImageTexture preserves all fields and packed order");

    reset_outputs();
    check(express_gpu_gl_bind_image_texture_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_unit, &out_texture, &out_level,
              &out_layered, &out_layer, &out_access, &out_format),
        "glBindImageTexture ignores descriptor bytes beyond the header");
    check(out_unit == unit && out_texture == texture &&
              out_level == level && out_layered == layered &&
              out_layer == layer && out_access == access &&
              out_format == format,
        "descriptor tail bytes do not change decoded fields");

    unit = UINT32_MAX;
    texture = 0;
    level = INT32_MAX;
    layered = 0;
    layer = INT32_MIN;
    access = UINT32_MAX;
    format = UINT32_C(0x80000000);
    write_record(unaligned, unit, texture, level, layered, layer, access,
        format);
    reset_outputs();
    check(express_gpu_gl_bind_image_texture_payload_decode(unaligned,
              required_bytes, &out_unit, &out_texture, &out_level,
              &out_layered, &out_layer, &out_access, &out_format),
        "glBindImageTexture accepts high-bit and boundary field values");
    check(out_unit == UINT32_MAX && out_texture == 0 &&
              out_level == INT32_MAX && out_layered == 0 &&
              out_layer == INT32_MIN && out_access == UINT32_MAX &&
              out_format == UINT32_C(0x80000000),
        "glBindImageTexture preserves signed and unsigned bit patterns");

    reset_outputs();
    check(!express_gpu_gl_bind_image_texture_payload_decode(unaligned,
              required_bytes - 1u, &out_unit, &out_texture, &out_level,
              &out_layered, &out_layer, &out_access, &out_format),
        "glBindImageTexture rejects a truncated header");
    check(outputs_cleared(),
        "glBindImageTexture clears all outputs after truncation");

    reset_outputs();
    check(!express_gpu_gl_bind_image_texture_payload_decode(NULL,
              required_bytes, &out_unit, &out_texture, &out_level,
              &out_layered, &out_layer, &out_access, &out_format),
        "glBindImageTexture rejects null input");
    check(outputs_cleared(),
        "glBindImageTexture clears all outputs after null input");

    for (missing = 0; missing < 7; ++missing) {
        char message[96];
        reset_outputs();
        (void)snprintf(message, sizeof(message),
            "glBindImageTexture rejects missing output %d", missing);
        check(!decode_missing_output(unaligned, required_bytes, missing),
            message);
        check(supplied_outputs_cleared(missing),
            "glBindImageTexture clears each supplied output on failure");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d glBindImageTexture contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded glBindImageTexture payload contract: %d checks passed\n",
        checks);
    return 0;
}

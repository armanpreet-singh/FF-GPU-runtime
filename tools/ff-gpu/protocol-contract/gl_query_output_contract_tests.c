#include "express-gpu/express_gpu_gl_query_output.h"
#include "express-gpu/express_gpu_gl_uniform_payload.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static int checks, failures;
static void check(int condition, const char *message) {
    ++checks;
    if (!condition) { ++failures; fprintf(stderr, "FAIL: %s\n", message); }
}
int main(void) {
    size_t required = 99;
    const size_t binary_prefix = sizeof(int32_t) + sizeof(uint32_t);
    const size_t length_prefix = sizeof(int32_t);

    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t first = UINT32_C(0x12345678);
        const uint32_t second = UINT32_C(0x9ABCDEF0);
        uint32_t decoded_first = 99;
        uint32_t decoded_second = 99;

        memcpy(payload, &first, sizeof(first));
        memcpy(payload + sizeof(first), &second, sizeof(second));
        payload[8] = 0xA1;
        payload[9] = 0xB2;
        payload[10] = 0xC3;
        payload[11] = 0xD4;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  &decoded_first, &decoded_second),
              "two-GLuint header accepts exact unaligned input");
        check(decoded_first == first && decoded_second == second,
              "two-GLuint header preserves order and full values");
        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, sizeof(payload),
                  &decoded_first, &decoded_second),
              "two-GLuint header ignores descriptor tail capacity");

        decoded_first = 99;
        decoded_second = 99;
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t) - 1,
                  &decoded_first, &decoded_second),
              "two-GLuint header rejects truncated input");
        check(decoded_first == 0 && decoded_second == 0,
              "two-GLuint header clears outputs on truncation");
        check(!express_gpu_gl_two_uint_header_decode(
                  NULL, 2 * sizeof(uint32_t),
                  &decoded_first, &decoded_second),
              "two-GLuint header rejects null payload");
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  NULL, &decoded_second),
              "two-GLuint header rejects missing first output");
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  &decoded_first, NULL),
              "two-GLuint header rejects missing second output");
    }

    /* glDepthRangefOES carries two unprefixed 32-bit GLclampf values. */
    {
        const size_t payload_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[3 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_near_bits = UINT32_C(0xBF123456);
        const uint32_t expected_far_bits = UINT32_C(0x3F654321);
        uint32_t decoded_near_bits = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_far_bits = UINT32_C(0xFFFFFFFF);
        uint32_t near_round_trip_bits = 0;
        uint32_t far_round_trip_bits = 0;
        float near_value = 0.0f;
        float far_value = 0.0f;

        memcpy(payload, &expected_near_bits, sizeof(expected_near_bits));
        memcpy(payload + sizeof(expected_near_bits), &expected_far_bits,
            sizeof(expected_far_bits));
        payload[payload_bytes] = UINT8_C(0xA1);
        payload[payload_bytes + 1] = UINT8_C(0xB2);
        payload[payload_bytes + 2] = UINT8_C(0xC3);
        payload[payload_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(sizeof(float) == sizeof(uint32_t),
              "glDepthRangefOES host float matches the 32-bit wire width");
        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, payload_bytes, &decoded_near_bits,
                  &decoded_far_bits),
              "glDepthRangefOES accepts exact unaligned near/far input");
        memcpy(&near_value, &decoded_near_bits, sizeof(near_value));
        memcpy(&far_value, &decoded_far_bits, sizeof(far_value));
        memcpy(&near_round_trip_bits, &near_value, sizeof(near_round_trip_bits));
        memcpy(&far_round_trip_bits, &far_value, sizeof(far_round_trip_bits));
        check(decoded_near_bits == expected_near_bits &&
                  decoded_far_bits == expected_far_bits &&
                  near_round_trip_bits == expected_near_bits &&
                  far_round_trip_bits == expected_far_bits,
              "glDepthRangefOES preserves near/far order and exact floating-point bits");
        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, sizeof(payload), &decoded_near_bits,
                  &decoded_far_bits) &&
                  decoded_near_bits == expected_near_bits &&
                  decoded_far_bits == expected_far_bits,
              "glDepthRangefOES ignores unused descriptor tail capacity");

        decoded_near_bits = UINT32_C(0xFFFFFFFF);
        decoded_far_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, payload_bytes - 1, &decoded_near_bits,
                  &decoded_far_bits),
              "glDepthRangefOES rejects truncated near/far input");
        check(decoded_near_bits == 0 && decoded_far_bits == 0,
              "glDepthRangefOES clears both outputs after truncation");

        decoded_near_bits = UINT32_C(0xFFFFFFFF);
        decoded_far_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(
                  NULL, payload_bytes, &decoded_near_bits,
                  &decoded_far_bits),
              "glDepthRangefOES rejects null near/far input");
        check(decoded_near_bits == 0 && decoded_far_bits == 0,
              "glDepthRangefOES clears both outputs after null input");
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, payload_bytes, NULL, &decoded_far_bits),
              "glDepthRangefOES rejects a missing near output pointer");
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, payload_bytes, &decoded_near_bits, NULL),
              "glDepthRangefOES rejects a missing far output pointer");
    }

    /* glRenderbufferStorageMultisampleEXT packs five 32-bit fields. */
    {
        const size_t payload_bytes = 5 * sizeof(uint32_t);
        uint8_t payload[6 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x8D41);
        const int32_t expected_samples = INT32_MIN + INT32_C(17);
        const uint32_t expected_internalformat = UINT32_C(0x8058);
        const int32_t expected_width = INT32_MAX - INT32_C(29);
        const int32_t expected_height = -INT32_C(513);
        uint32_t decoded_target = UINT32_C(0xFFFFFFFF);
        int32_t decoded_samples = INT32_C(123);
        uint32_t decoded_internalformat = UINT32_C(0xFFFFFFFF);
        int32_t decoded_width = INT32_C(456);
        int32_t decoded_height = INT32_C(789);

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_samples,
            sizeof(expected_samples));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_internalformat,
            sizeof(expected_internalformat));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_width,
            sizeof(expected_width));
        memcpy(payload + 4 * sizeof(uint32_t), &expected_height,
            sizeof(expected_height));
        memset(payload + payload_bytes, 0xD7, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, payload_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height),
              "glRenderbufferStorageMultisampleEXT accepts exact unaligned 20-byte input");
        check(decoded_target == expected_target &&
                  decoded_samples == expected_samples &&
                  decoded_internalformat == expected_internalformat &&
                  decoded_width == expected_width &&
                  decoded_height == expected_height,
              "glRenderbufferStorageMultisampleEXT preserves target/samples/format/width/height order and signed values");

        check(express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, sizeof(payload), &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height) &&
                  decoded_target == expected_target &&
                  decoded_samples == expected_samples &&
                  decoded_internalformat == expected_internalformat &&
                  decoded_width == expected_width &&
                  decoded_height == expected_height,
              "glRenderbufferStorageMultisampleEXT ignores unused descriptor tail capacity");

        decoded_target = UINT32_C(0xFFFFFFFF);
        decoded_samples = INT32_C(123);
        decoded_internalformat = UINT32_C(0xFFFFFFFF);
        decoded_width = INT32_C(456);
        decoded_height = INT32_C(789);
        check(!express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, payload_bytes - 1, &decoded_target,
                  &decoded_samples, &decoded_internalformat,
                  &decoded_width, &decoded_height),
              "glRenderbufferStorageMultisampleEXT rejects a truncated record");
        check(decoded_target == 0 && decoded_samples == 0 &&
                  decoded_internalformat == 0 && decoded_width == 0 &&
                  decoded_height == 0,
              "glRenderbufferStorageMultisampleEXT clears all outputs after truncation");

        decoded_target = UINT32_C(0xFFFFFFFF);
        decoded_samples = INT32_C(123);
        decoded_internalformat = UINT32_C(0xFFFFFFFF);
        decoded_width = INT32_C(456);
        decoded_height = INT32_C(789);
        check(!express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  NULL, payload_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height),
              "glRenderbufferStorageMultisampleEXT rejects a null payload");
        check(decoded_target == 0 && decoded_samples == 0 &&
                  decoded_internalformat == 0 && decoded_width == 0 &&
                  decoded_height == 0,
              "glRenderbufferStorageMultisampleEXT clears all outputs after null input");

        check(!express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, payload_bytes, NULL, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height),
              "glRenderbufferStorageMultisampleEXT rejects a missing target output");
        check(!express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, payload_bytes, &decoded_target, NULL,
                  &decoded_internalformat, &decoded_width, &decoded_height),
              "glRenderbufferStorageMultisampleEXT rejects a missing samples output");
        check(!express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, payload_bytes, &decoded_target, &decoded_samples,
                  NULL, &decoded_width, &decoded_height),
              "glRenderbufferStorageMultisampleEXT rejects a missing format output");
        check(!express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, payload_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, NULL, &decoded_height),
              "glRenderbufferStorageMultisampleEXT rejects a missing width output");
        check(!express_gpu_gl_renderbuffer_storage_multisample_header_decode(
                  unaligned, payload_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, NULL),
              "glRenderbufferStorageMultisampleEXT rejects a missing height output");
    }

    /* glOrthofOES carries six unprefixed 32-bit GLfloat values. */
    {
        const size_t value_count = 6;
        const size_t payload_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[7 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_bits[6] = {
            UINT32_C(0x3F800000), UINT32_C(0x40000000),
            UINT32_C(0x40400000), UINT32_C(0x40800000),
            UINT32_C(0xBF000000), UINT32_C(0x3E800000)
        };
        uint32_t round_trip_bits[6] = {0};
        float decoded_values[6] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_bits, sizeof(expected_bits));
        memset(payload + payload_bytes, 0x5A, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(sizeof(float) == sizeof(uint32_t),
              "glOrthofOES host float matches the 32-bit wire width");
        check(express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(float), value_count, &required_bytes) &&
                  required_bytes == payload_bytes,
              "glOrthofOES accepts exact unaligned six-float input");
        memcpy(decoded_values, unaligned, payload_bytes);
        memcpy(round_trip_bits, decoded_values, payload_bytes);
        check(memcmp(round_trip_bits, expected_bits, sizeof(expected_bits)) == 0,
              "glOrthofOES preserves left/right/bottom/top/near/far order and exact float bits");
        check(express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), sizeof(float), value_count, &required_bytes) &&
                  required_bytes == payload_bytes,
              "glOrthofOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes - 1, sizeof(float), value_count, &required_bytes),
              "glOrthofOES rejects a truncated six-float payload");
        check(required_bytes == 0,
              "glOrthofOES clears required bytes after truncation");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(NULL,
                  payload_bytes, sizeof(float), value_count, &required_bytes),
              "glOrthofOES rejects a null payload");
        check(required_bytes == 0,
              "glOrthofOES clears required bytes after null input");

        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(uint64_t), value_count, &required_bytes),
              "glOrthofOES rejects a non-wire element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(float), 0, &required_bytes),
              "glOrthofOES rejects an empty float vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), sizeof(float), SIZE_MAX, &required_bytes),
              "glOrthofOES rejects an overflowing float-vector count");
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(float), value_count, NULL),
              "glOrthofOES rejects a missing required-size output");
    }

    /* glFrustumfOES carries six unprefixed 32-bit GLfloat values. */
    {
        const size_t value_count = 6;
        const size_t payload_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[7 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_bits[6] = {
            UINT32_C(0xBF800000), UINT32_C(0x40200000),
            UINT32_C(0xC0500000), UINT32_C(0x40980000),
            UINT32_C(0x3E000000), UINT32_C(0xBF000000)
        };
        uint32_t round_trip_bits[6] = {0};
        float decoded_values[6] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_bits, sizeof(expected_bits));
        memset(payload + payload_bytes, 0xA5, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(sizeof(float) == sizeof(uint32_t),
              "glFrustumfOES host float matches the 32-bit wire width");
        check(express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(float), value_count, &required_bytes) &&
                  required_bytes == payload_bytes,
              "glFrustumfOES accepts exact unaligned six-float input");
        memcpy(decoded_values, unaligned, payload_bytes);
        memcpy(round_trip_bits, decoded_values, payload_bytes);
        check(memcmp(round_trip_bits, expected_bits, sizeof(expected_bits)) == 0,
              "glFrustumfOES preserves left/right/bottom/top/near/far order and exact float bits");
        check(express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), sizeof(float), value_count, &required_bytes) &&
                  required_bytes == payload_bytes,
              "glFrustumfOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes - 1, sizeof(float), value_count, &required_bytes),
              "glFrustumfOES rejects a truncated six-float payload");
        check(required_bytes == 0,
              "glFrustumfOES clears required bytes after truncation");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(NULL,
                  payload_bytes, sizeof(float), value_count, &required_bytes),
              "glFrustumfOES rejects a null payload");
        check(required_bytes == 0,
              "glFrustumfOES clears required bytes after null input");

        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(uint64_t), value_count, &required_bytes),
              "glFrustumfOES rejects a non-wire element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(float), 0, &required_bytes),
              "glFrustumfOES rejects an empty float vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), sizeof(float), SIZE_MAX, &required_bytes),
              "glFrustumfOES rejects an overflowing float-vector count");
        check(!express_gpu_gl_fixed_vector_payload_layout(unaligned,
                  payload_bytes, sizeof(float), value_count, NULL),
              "glFrustumfOES rejects a missing required-size output");
    }

    /* glClearDepthfOES carries one unprefixed 32-bit GLclampf value. */
    {
        const size_t payload_bytes = sizeof(uint32_t);
        uint8_t payload[2 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_depth_bits = UINT32_C(0x3F123456);
        uint32_t decoded_depth_bits = UINT32_C(0xFFFFFFFF);
        uint32_t round_trip_bits = 0;
        float decoded_depth = 0.0f;

        memcpy(payload, &expected_depth_bits, sizeof(expected_depth_bits));
        payload[payload_bytes] = UINT8_C(0xA1);
        payload[payload_bytes + 1] = UINT8_C(0xB2);
        payload[payload_bytes + 2] = UINT8_C(0xC3);
        payload[payload_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(sizeof(float) == sizeof(uint32_t),
              "glClearDepthfOES host float matches the 32-bit wire width");
        check(express_gpu_gl_uint_header_decode(
                  unaligned, payload_bytes, &decoded_depth_bits),
              "glClearDepthfOES accepts exact unaligned scalar input");
        memcpy(&decoded_depth, &decoded_depth_bits, sizeof(decoded_depth));
        memcpy(&round_trip_bits, &decoded_depth, sizeof(round_trip_bits));
        check(decoded_depth_bits == expected_depth_bits &&
                  round_trip_bits == expected_depth_bits,
              "glClearDepthfOES preserves the exact floating-point bit pattern");
        check(express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(payload), &decoded_depth_bits) &&
                  decoded_depth_bits == expected_depth_bits,
              "glClearDepthfOES ignores unused descriptor tail capacity");

        decoded_depth_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_uint_header_decode(
                  unaligned, payload_bytes - 1, &decoded_depth_bits),
              "glClearDepthfOES rejects truncated scalar input");
        check(decoded_depth_bits == 0,
              "glClearDepthfOES clears decoded bits after truncation");

        decoded_depth_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_uint_header_decode(
                  NULL, payload_bytes, &decoded_depth_bits),
              "glClearDepthfOES rejects null scalar input");
        check(decoded_depth_bits == 0,
              "glClearDepthfOES clears decoded bits after null input");
        check(!express_gpu_gl_uint_header_decode(
                  unaligned, payload_bytes, NULL),
              "glClearDepthfOES rejects a missing output pointer");
    }

    /* glMultiTexCoord4xOES packs GLenum texture followed by four GLfixed values. */
    {
        const size_t value_count = 4;
        const size_t payload_bytes = sizeof(uint32_t) +
            value_count * sizeof(uint32_t);
        uint8_t payload[sizeof(uint32_t) + 5 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_texture = UINT32_C(0x84C0); /* GL_TEXTURE0 */
        const int32_t expected_coords[4] = {
            INT32_MIN + INT32_C(0x2468), INT32_MAX - INT32_C(0x3579),
            INT32_C(-65536), INT32_C(32768)
        };
        uint32_t decoded_texture = 0;
        int32_t decoded_coords[4] = {0};
        size_t values_offset = 99;
        size_t required_bytes = 99;

        memcpy(payload, &expected_texture, sizeof(expected_texture));
        memcpy(payload + sizeof(expected_texture), expected_coords,
            sizeof(expected_coords));
        payload[payload_bytes] = UINT8_C(0xA1);
        payload[payload_bytes + 1] = UINT8_C(0xB2);
        payload[payload_bytes + 2] = UINT8_C(0xC3);
        payload[payload_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  payload_bytes, value_count, &decoded_texture,
                  &values_offset, &required_bytes),
              "glMultiTexCoord4xOES accepts exact unaligned texture/coordinate input");
        memcpy(decoded_coords, unaligned + values_offset,
            sizeof(decoded_coords));
        check(decoded_texture == expected_texture &&
                  values_offset == sizeof(uint32_t) &&
                  required_bytes == payload_bytes &&
                  memcmp(decoded_coords, expected_coords,
                      sizeof(expected_coords)) == 0,
              "glMultiTexCoord4xOES preserves texture and s/t/r/q order with signed GLfixed bits");
        check(express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), value_count, &decoded_texture,
                  &values_offset, &required_bytes) &&
                  decoded_texture == expected_texture &&
                  required_bytes == payload_bytes,
              "glMultiTexCoord4xOES ignores unused descriptor tail capacity");

        decoded_texture = UINT32_C(0xFFFFFFFF);
        values_offset = 99;
        required_bytes = 99;
        check(!express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  payload_bytes - 1, value_count, &decoded_texture,
                  &values_offset, &required_bytes),
              "glMultiTexCoord4xOES rejects truncated coordinate vector");
        check(decoded_texture == 0 && values_offset == 0 &&
                  required_bytes == 0,
              "glMultiTexCoord4xOES clears decoded layout outputs on truncation");

        decoded_texture = UINT32_C(0xFFFFFFFF);
        values_offset = 99;
        required_bytes = 99;
        check(!express_gpu_gl_enum_fixed_vector_payload_layout(NULL,
                  payload_bytes, value_count, &decoded_texture,
                  &values_offset, &required_bytes),
              "glMultiTexCoord4xOES rejects null payload");
        check(decoded_texture == 0 && values_offset == 0 &&
                  required_bytes == 0,
              "glMultiTexCoord4xOES clears decoded layout outputs on null payload");

        check(!express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  payload_bytes, 0, &decoded_texture, &values_offset,
                  &required_bytes),
              "glMultiTexCoord4xOES rejects empty coordinate vector");
        check(!express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), SIZE_MAX, &decoded_texture, &values_offset,
                  &required_bytes),
              "glMultiTexCoord4xOES rejects overflowing coordinate count");
    }

    /* glAlphaFuncxOES packs GLenum func followed by signed GLfixed ref. */
    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[13] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_func = UINT32_C(0x0204); /* GL_GREATER */
        const int32_t expected_ref = INT32_MIN + INT32_C(0x12345);
        uint32_t expected_ref_bits = 0;
        uint32_t decoded_func = 0;
        uint32_t decoded_ref_bits = 0;
        int32_t decoded_ref = 0;

        memcpy(&expected_ref_bits, &expected_ref, sizeof(expected_ref_bits));
        memcpy(payload, &expected_func, sizeof(expected_func));
        memcpy(payload + sizeof(expected_func), &expected_ref_bits,
            sizeof(expected_ref_bits));
        payload[8] = UINT8_C(0xA5);
        payload[9] = UINT8_C(0xB6);
        payload[10] = UINT8_C(0xC7);
        payload[11] = UINT8_C(0xD8);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  &decoded_func, &decoded_ref_bits),
              "glAlphaFuncxOES accepts unaligned 8-byte input");
        memcpy(&decoded_ref, &decoded_ref_bits, sizeof(decoded_ref));
        check(decoded_func == expected_func && decoded_ref == expected_ref,
              "glAlphaFuncxOES preserves func/ref order and signed GLfixed bits");
        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, sizeof(payload),
                  &decoded_func, &decoded_ref_bits) &&
                  decoded_func == expected_func &&
                  decoded_ref_bits == expected_ref_bits,
              "glAlphaFuncxOES ignores unused descriptor tail capacity");
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t) - 1,
                  &decoded_func, &decoded_ref_bits),
              "glAlphaFuncxOES rejects truncated fixed header");
        check(!express_gpu_gl_two_uint_header_decode(
                  NULL, 2 * sizeof(uint32_t),
                  &decoded_func, &decoded_ref_bits),
              "glAlphaFuncxOES rejects null fixed header");
    }

    /* glSampleCoveragexOES stores GLclampx plus GLboolean in an 8-byte record. */
    {
        const size_t payload_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[13] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_value = INT32_MIN + INT32_C(0x2468A);
        const uint8_t expected_invert = UINT8_C(0xA5);
        int32_t decoded_value = 99;
        uint8_t decoded_invert = UINT8_C(0xFF);

        memcpy(payload, &expected_value, sizeof(expected_value));
        payload[4] = expected_invert;
        payload[5] = UINT8_C(0xB6);
        payload[6] = UINT8_C(0xC7);
        payload[7] = UINT8_C(0xD8);
        payload[8] = UINT8_C(0xE1);
        payload[9] = UINT8_C(0xF2);
        payload[10] = UINT8_C(0xA3);
        payload[11] = UINT8_C(0xB4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_boolean_header_decode(unaligned,
                  payload_bytes, &decoded_value, &decoded_invert),
              "glSampleCoveragexOES accepts exact unaligned 8-byte input");
        check(decoded_value == expected_value &&
                  decoded_invert == expected_invert,
              "glSampleCoveragexOES preserves signed value and the boolean byte at offset four");
        check(express_gpu_gl_fixed_boolean_header_decode(unaligned,
                  sizeof(payload), &decoded_value, &decoded_invert) &&
                  decoded_value == expected_value &&
                  decoded_invert == expected_invert,
              "glSampleCoveragexOES ignores both padded-slot and descriptor-tail bytes");

        decoded_value = 99;
        decoded_invert = UINT8_C(0xFF);
        check(!express_gpu_gl_fixed_boolean_header_decode(unaligned,
                  payload_bytes - 1, &decoded_value, &decoded_invert),
              "glSampleCoveragexOES rejects a truncated 8-byte record");
        check(decoded_value == 0 && decoded_invert == 0,
              "glSampleCoveragexOES clears outputs after truncation");

        decoded_value = 99;
        decoded_invert = UINT8_C(0xFF);
        check(!express_gpu_gl_fixed_boolean_header_decode(NULL,
                  payload_bytes, &decoded_value, &decoded_invert),
              "glSampleCoveragexOES rejects null input");
        check(decoded_value == 0 && decoded_invert == 0,
              "glSampleCoveragexOES clears outputs after null input");

        check(!express_gpu_gl_fixed_boolean_header_decode(unaligned,
                  payload_bytes, NULL, &decoded_invert),
              "glSampleCoveragexOES rejects a missing fixed-value output");
        check(!express_gpu_gl_fixed_boolean_header_decode(unaligned,
                  payload_bytes, &decoded_value, NULL),
              "glSampleCoveragexOES rejects a missing invert output");
    }

    /* glPointParameterxOES packs GLenum pname followed by one signed GLfixed value. */
    {
        const size_t payload_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[13] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pname = UINT32_C(0x8126); /* GL_POINT_SIZE_MIN */
        const int32_t expected_param = INT32_MIN + INT32_C(0x13579);
        uint32_t decoded_pname = 0;
        size_t values_offset = 99;
        size_t required_bytes = 99;
        int32_t decoded_param = 0;

        memcpy(payload, &expected_pname, sizeof(expected_pname));
        memcpy(payload + sizeof(expected_pname), &expected_param,
            sizeof(expected_param));
        payload[8] = UINT8_C(0xA1);
        payload[9] = UINT8_C(0xB2);
        payload[10] = UINT8_C(0xC3);
        payload[11] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  payload_bytes, 1, &decoded_pname, &values_offset,
                  &required_bytes),
              "glPointParameterxOES accepts exact unaligned 8-byte input");
        memcpy(&decoded_param, unaligned + values_offset,
            sizeof(decoded_param));
        check(decoded_pname == expected_pname &&
                  decoded_param == expected_param &&
                  values_offset == sizeof(uint32_t) &&
                  required_bytes == payload_bytes,
              "glPointParameterxOES preserves pname/param order and signed GLfixed bits");
        check(express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), 1, &decoded_pname, &values_offset,
                  &required_bytes) &&
                  decoded_pname == expected_pname &&
                  required_bytes == payload_bytes,
              "glPointParameterxOES ignores unused descriptor tail capacity");

        decoded_pname = UINT32_C(0xFFFFFFFF);
        values_offset = 99;
        required_bytes = 99;
        check(!express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  payload_bytes - 1, 1, &decoded_pname, &values_offset,
                  &required_bytes),
              "glPointParameterxOES rejects truncated fixed-point payload");
        check(decoded_pname == 0 && values_offset == 0 && required_bytes == 0,
              "glPointParameterxOES clears layout outputs after truncation");

        decoded_pname = UINT32_C(0xFFFFFFFF);
        values_offset = 99;
        required_bytes = 99;
        check(!express_gpu_gl_enum_fixed_vector_payload_layout(NULL,
                  payload_bytes, 1, &decoded_pname, &values_offset,
                  &required_bytes),
              "glPointParameterxOES rejects null input");
        check(decoded_pname == 0 && values_offset == 0 && required_bytes == 0,
              "glPointParameterxOES clears layout outputs after null input");

        check(!express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  payload_bytes, 0, &decoded_pname, &values_offset,
                  &required_bytes),
              "glPointParameterxOES rejects an empty fixed-point vector");
        check(!express_gpu_gl_enum_fixed_vector_payload_layout(unaligned,
                  sizeof(payload), SIZE_MAX, &decoded_pname, &values_offset,
                  &required_bytes),
              "glPointParameterxOES rejects overflowing fixed-point value counts");
    }

    /* glLightModelxOES packs GLenum pname followed by signed GLfixed param. */
    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[13] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pname = UINT32_C(0x0B51); /* GL_LIGHT_MODEL_LOCAL_VIEWER */
        const int32_t expected_param = INT32_MIN + INT32_C(0x13579);
        uint32_t expected_param_bits = 0;
        uint32_t decoded_pname = 0;
        uint32_t decoded_param_bits = 0;
        int32_t decoded_param = 0;

        memcpy(&expected_param_bits, &expected_param, sizeof(expected_param_bits));
        memcpy(payload, &expected_pname, sizeof(expected_pname));
        memcpy(payload + sizeof(expected_pname), &expected_param_bits,
            sizeof(expected_param_bits));
        payload[8] = UINT8_C(0x91);
        payload[9] = UINT8_C(0x82);
        payload[10] = UINT8_C(0x73);
        payload[11] = UINT8_C(0x64);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  &decoded_pname, &decoded_param_bits),
              "glLightModelxOES accepts unaligned 8-byte input");
        memcpy(&decoded_param, &decoded_param_bits, sizeof(decoded_param));
        check(decoded_pname == expected_pname &&
                  decoded_param == expected_param,
              "glLightModelxOES preserves pname/param order and signed GLfixed bits");
        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, sizeof(payload),
                  &decoded_pname, &decoded_param_bits) &&
                  decoded_pname == expected_pname &&
                  decoded_param_bits == expected_param_bits,
              "glLightModelxOES ignores unused descriptor tail capacity");

        decoded_pname = UINT32_C(0xFFFFFFFF);
        decoded_param_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t) - 1,
                  &decoded_pname, &decoded_param_bits),
              "glLightModelxOES rejects truncated fixed header");
        check(decoded_pname == 0 && decoded_param_bits == 0,
              "glLightModelxOES clears decoded outputs after truncation");

        decoded_pname = UINT32_C(0xFFFFFFFF);
        decoded_param_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(
                  NULL, 2 * sizeof(uint32_t),
                  &decoded_pname, &decoded_param_bits),
              "glLightModelxOES rejects null fixed header");
    }

    /* glLightxOES packs GLenum light, GLenum pname and signed GLfixed param. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_storage[17] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_light = UINT32_C(0x4001); /* GL_LIGHT1 */
        const uint32_t expected_pname = UINT32_C(0x1200); /* GL_AMBIENT */
        const int32_t expected_param = INT32_MIN + INT32_C(0x2468);
        uint32_t expected_param_bits = 0;
        uint32_t decoded_light = 0;
        uint32_t decoded_pname = 0;
        uint32_t decoded_param_bits = 0;
        int32_t decoded_param = 0;

        memcpy(&expected_param_bits, &expected_param, sizeof(expected_param_bits));
        memcpy(payload, &expected_light, sizeof(expected_light));
        memcpy(payload + sizeof(expected_light), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_param_bits,
            sizeof(expected_param_bits));
        payload[12] = UINT8_C(0xA1);
        payload[13] = UINT8_C(0xB2);
        payload[14] = UINT8_C(0xC3);
        payload[15] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_light, &decoded_pname, &decoded_param_bits),
              "glLightxOES accepts exact unaligned 12-byte input");
        memcpy(&decoded_param, &decoded_param_bits, sizeof(decoded_param));
        check(decoded_light == expected_light &&
                  decoded_pname == expected_pname &&
                  decoded_param == expected_param,
              "glLightxOES preserves light/pname order and signed GLfixed bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned, sizeof(payload),
                  &decoded_light, &decoded_pname, &decoded_param_bits) &&
                  decoded_light == expected_light &&
                  decoded_pname == expected_pname &&
                  decoded_param_bits == expected_param_bits,
              "glLightxOES ignores unused descriptor tail capacity");

        decoded_light = decoded_pname = decoded_param_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_light, &decoded_pname,
                  &decoded_param_bits),
              "glLightxOES rejects truncated fixed-point payload");
        check(decoded_light == 0 && decoded_pname == 0 &&
                  decoded_param_bits == 0,
              "glLightxOES clears decoded fields after truncation");

        decoded_light = decoded_pname = decoded_param_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_light, &decoded_pname, &decoded_param_bits),
              "glLightxOES rejects null payload");
    }

    /* glMaterialxOES packs GLenum face, GLenum pname and signed GLfixed param. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_storage[17] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_face = UINT32_C(0x0408); /* GL_FRONT_AND_BACK */
        const uint32_t expected_pname = UINT32_C(0x1200); /* GL_AMBIENT */
        const int32_t expected_param = INT32_MIN + INT32_C(0x3579);
        uint32_t decoded_face = 0;
        uint32_t decoded_pname = 0;
        uint32_t expected_param_bits = 0;
        uint32_t decoded_param_bits = 0;
        int32_t decoded_param = 0;

        memcpy(&expected_param_bits, &expected_param, sizeof(expected_param_bits));
        memcpy(payload, &expected_face, sizeof(expected_face));
        memcpy(payload + sizeof(expected_face), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_param_bits,
            sizeof(expected_param_bits));
        payload[12] = UINT8_C(0xD1);
        payload[13] = UINT8_C(0xC2);
        payload[14] = UINT8_C(0xB3);
        payload[15] = UINT8_C(0xA4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_face, &decoded_pname, &decoded_param_bits),
              "glMaterialxOES accepts exact unaligned 12-byte input");
        memcpy(&decoded_param, &decoded_param_bits, sizeof(decoded_param));
        check(decoded_face == expected_face &&
                  decoded_pname == expected_pname &&
                  decoded_param == expected_param,
              "glMaterialxOES preserves face/pname order and signed GLfixed bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned, sizeof(payload),
                  &decoded_face, &decoded_pname, &decoded_param_bits) &&
                  decoded_face == expected_face &&
                  decoded_pname == expected_pname &&
                  decoded_param_bits == expected_param_bits,
              "glMaterialxOES ignores unused descriptor tail capacity");

        decoded_face = decoded_pname = decoded_param_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_face, &decoded_pname,
                  &decoded_param_bits),
              "glMaterialxOES rejects truncated fixed-point payload");
        check(decoded_face == 0 && decoded_pname == 0 &&
                  decoded_param_bits == 0,
              "glMaterialxOES clears decoded fields after truncation");

        decoded_face = decoded_pname = decoded_param_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_face, &decoded_pname, &decoded_param_bits),
              "glMaterialxOES rejects null payload");
    }

    /* glFogxOES packs GLenum pname followed by signed GLfixed param. */
    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[13] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pname = UINT32_C(0x0B62); /* GL_FOG_DENSITY */
        const int32_t expected_param = INT32_MIN + INT32_C(0x23456);
        uint32_t expected_param_bits = 0;
        uint32_t decoded_pname = 0;
        uint32_t decoded_param_bits = 0;
        int32_t decoded_param = 0;

        memcpy(&expected_param_bits, &expected_param, sizeof(expected_param_bits));
        memcpy(payload, &expected_pname, sizeof(expected_pname));
        memcpy(payload + sizeof(expected_pname), &expected_param_bits,
            sizeof(expected_param_bits));
        payload[8] = UINT8_C(0xA5);
        payload[9] = UINT8_C(0xB6);
        payload[10] = UINT8_C(0xC7);
        payload[11] = UINT8_C(0xD8);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  &decoded_pname, &decoded_param_bits),
              "glFogxOES accepts unaligned 8-byte input");
        memcpy(&decoded_param, &decoded_param_bits, sizeof(decoded_param));
        check(decoded_pname == expected_pname &&
                  decoded_param == expected_param,
              "glFogxOES preserves pname/param order and signed GLfixed bits");
        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, sizeof(payload),
                  &decoded_pname, &decoded_param_bits) &&
                  decoded_pname == expected_pname &&
                  decoded_param_bits == expected_param_bits,
              "glFogxOES ignores unused descriptor tail capacity");
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t) - 1,
                  &decoded_pname, &decoded_param_bits),
              "glFogxOES rejects truncated fixed header");
        check(!express_gpu_gl_two_uint_header_decode(
                  NULL, 2 * sizeof(uint32_t),
                  &decoded_pname, &decoded_param_bits),
              "glFogxOES rejects null fixed header");
    }

    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8E22);
        const uint32_t expected_feedback_id = UINT32_C(0xA1B2C3D4);
        uint32_t decoded_target = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_feedback_id = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_feedback_id,
               sizeof(expected_feedback_id));
        payload[8] = 0x11;
        payload[9] = 0x22;
        payload[10] = 0x33;
        payload[11] = 0x44;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  &decoded_target, &decoded_feedback_id),
              "glBindTransformFeedback accepts an exact unaligned 8-byte header");
        check(decoded_target == expected_target &&
                  decoded_feedback_id == expected_feedback_id,
              "glBindTransformFeedback preserves target and feedback-ID field order");
        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, sizeof(payload),
                  &decoded_target, &decoded_feedback_id),
              "glBindTransformFeedback ignores unused descriptor tail capacity");

        decoded_target = UINT32_C(0xFFFFFFFF);
        decoded_feedback_id = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t) - 1,
                  &decoded_target, &decoded_feedback_id),
              "glBindTransformFeedback rejects a truncated header");
        check(decoded_target == 0 && decoded_feedback_id == 0,
              "glBindTransformFeedback clears outputs after truncation");
    }

    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8892);
        const uint32_t expected_buffer = UINT32_C(0xA1B2C3D4);
        uint32_t decoded_target = 99;
        uint32_t decoded_buffer = 99;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_buffer,
               sizeof(expected_buffer));
        payload[8] = 0x11;
        payload[9] = 0x22;
        payload[10] = 0x33;
        payload[11] = 0x44;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t),
                  &decoded_target, &decoded_buffer),
              "glBindBuffer accepts its exact unaligned 8-byte header");
        check(decoded_target == expected_target &&
                  decoded_buffer == expected_buffer,
              "glBindBuffer preserves GLenum target and GLuint buffer order");

        check(express_gpu_gl_two_uint_header_decode(
                  unaligned, sizeof(payload),
                  &decoded_target, &decoded_buffer),
              "glBindBuffer ignores unused descriptor tail capacity");

        decoded_target = 99;
        decoded_buffer = 99;
        check(!express_gpu_gl_two_uint_header_decode(
                  unaligned, 2 * sizeof(uint32_t) - 1,
                  &decoded_target, &decoded_buffer),
              "glBindBuffer rejects a truncated fixed header");
        check(decoded_target == 0 && decoded_buffer == 0,
              "glBindBuffer clears decoded values after truncation");
    }

    {
        uint8_t payload[32] = {0};
        uint8_t unaligned_payload[33] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8A11);
        const uint32_t expected_index = UINT32_C(0x12345678);
        const uint32_t expected_buffer = UINT32_C(0x9ABCDEF0);
        const int64_t expected_offset = INT64_MIN + INT64_C(17);
        const int64_t expected_size = INT64_MAX - INT64_C(31);
        uint32_t decoded_target = 99;
        uint32_t decoded_index = 99;
        uint32_t decoded_buffer = 99;
        int64_t decoded_offset = 99;
        int64_t decoded_size = 99;
        const size_t header_bytes = 3 * sizeof(uint32_t) +
            2 * sizeof(int64_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &expected_target, sizeof(expected_target));
        cursor += sizeof(expected_target);
        memcpy(payload + cursor, &expected_index, sizeof(expected_index));
        cursor += sizeof(expected_index);
        memcpy(payload + cursor, &expected_buffer, sizeof(expected_buffer));
        cursor += sizeof(expected_buffer);
        memcpy(payload + cursor, &expected_offset, sizeof(expected_offset));
        cursor += sizeof(expected_offset);
        memcpy(payload + cursor, &expected_size, sizeof(expected_size));
        payload[28] = 0xA1;
        payload[29] = 0xB2;
        payload[30] = 0xC3;
        payload[31] = 0xD4;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_index,
                  &decoded_buffer, &decoded_offset, &decoded_size),
              "glBindBufferRange accepts exact unaligned 28-byte input");
        check(decoded_target == expected_target &&
                  decoded_index == expected_index &&
                  decoded_buffer == expected_buffer &&
                  decoded_offset == expected_offset &&
                  decoded_size == expected_size,
              "glBindBufferRange preserves field order and full signed 64-bit values");

        check(express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, sizeof(payload), &decoded_target, &decoded_index,
                  &decoded_buffer, &decoded_offset, &decoded_size),
              "glBindBufferRange ignores descriptor tail capacity");

        decoded_target = 99;
        decoded_index = 99;
        decoded_buffer = 99;
        decoded_offset = 99;
        decoded_size = 99;
        check(!express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, header_bytes - 1, &decoded_target, &decoded_index,
                  &decoded_buffer, &decoded_offset, &decoded_size),
              "glBindBufferRange rejects truncated fixed header");
        check(decoded_target == 0 && decoded_index == 0 &&
                  decoded_buffer == 0 && decoded_offset == 0 &&
                  decoded_size == 0,
              "glBindBufferRange clears outputs after truncation");

        check(!express_gpu_gl_bind_buffer_range_header_decode(
                  NULL, header_bytes, &decoded_target, &decoded_index,
                  &decoded_buffer, &decoded_offset, &decoded_size),
              "glBindBufferRange rejects null payload");
        check(!express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, header_bytes, NULL, &decoded_index,
                  &decoded_buffer, &decoded_offset, &decoded_size),
              "glBindBufferRange rejects missing target output");
        check(!express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, header_bytes, &decoded_target, NULL,
                  &decoded_buffer, &decoded_offset, &decoded_size),
              "glBindBufferRange rejects missing index output");
        check(!express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_index,
                  NULL, &decoded_offset, &decoded_size),
              "glBindBufferRange rejects missing buffer output");
        check(!express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_index,
                  &decoded_buffer, NULL, &decoded_size),
              "glBindBufferRange rejects missing offset output");
        check(!express_gpu_gl_bind_buffer_range_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_index,
                  &decoded_buffer, &decoded_offset, NULL),
              "glBindBufferRange rejects missing size output");
    }

    {
        uint8_t payload[24] = {0};
        uint8_t unaligned_payload[25] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t bindingindex = UINT32_C(0x12345678);
        const uint32_t buffer = UINT32_C(0x9ABCDEF0);
        const int64_t offset = INT64_C(-0x0102030405060708);
        const int32_t stride = -257;
        uint32_t decoded_bindingindex = 99;
        uint32_t decoded_buffer = 99;
        int64_t decoded_offset = 99;
        int32_t decoded_stride = 99;
        const size_t header_bytes = 2 * sizeof(uint32_t) +
            sizeof(int64_t) + sizeof(int32_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &bindingindex, sizeof(bindingindex));
        cursor += sizeof(bindingindex);
        memcpy(payload + cursor, &buffer, sizeof(buffer));
        cursor += sizeof(buffer);
        memcpy(payload + cursor, &offset, sizeof(offset));
        cursor += sizeof(offset);
        memcpy(payload + cursor, &stride, sizeof(stride));
        payload[20] = 0xA1;
        payload[21] = 0xB2;
        payload[22] = 0xC3;
        payload[23] = 0xD4;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_bind_vertex_buffer_header_decode(
                  unaligned, header_bytes, &decoded_bindingindex,
                  &decoded_buffer, &decoded_offset, &decoded_stride),
              "glBindVertexBuffer accepts its exact unaligned 20-byte header");
        check(decoded_bindingindex == bindingindex &&
                  decoded_buffer == buffer && decoded_offset == offset &&
                  decoded_stride == stride,
              "glBindVertexBuffer preserves field order, signed 64-bit offset and stride");

        check(express_gpu_gl_bind_vertex_buffer_header_decode(
                  unaligned, sizeof(payload), &decoded_bindingindex,
                  &decoded_buffer, &decoded_offset, &decoded_stride),
              "glBindVertexBuffer ignores unused descriptor tail capacity");

        decoded_bindingindex = 99;
        decoded_buffer = 99;
        decoded_offset = 99;
        decoded_stride = 99;
        check(!express_gpu_gl_bind_vertex_buffer_header_decode(
                  unaligned, header_bytes - 1, &decoded_bindingindex,
                  &decoded_buffer, &decoded_offset, &decoded_stride),
              "glBindVertexBuffer rejects a truncated fixed header");
        check(decoded_bindingindex == 0 && decoded_buffer == 0 &&
                  decoded_offset == 0 && decoded_stride == 0,
              "glBindVertexBuffer clears all outputs after truncation");

        check(!express_gpu_gl_bind_vertex_buffer_header_decode(
                  NULL, header_bytes, &decoded_bindingindex,
                  &decoded_buffer, &decoded_offset, &decoded_stride),
              "glBindVertexBuffer rejects a null payload");
        check(!express_gpu_gl_bind_vertex_buffer_header_decode(
                  unaligned, header_bytes, NULL, &decoded_buffer,
                  &decoded_offset, &decoded_stride),
              "glBindVertexBuffer rejects a missing binding-index output");
        check(!express_gpu_gl_bind_vertex_buffer_header_decode(
                  unaligned, header_bytes, &decoded_bindingindex, NULL,
                  &decoded_offset, &decoded_stride),
              "glBindVertexBuffer rejects a missing buffer output");
        check(!express_gpu_gl_bind_vertex_buffer_header_decode(
                  unaligned, header_bytes, &decoded_bindingindex,
                  &decoded_buffer, NULL, &decoded_stride),
              "glBindVertexBuffer rejects a missing offset output");
        check(!express_gpu_gl_bind_vertex_buffer_header_decode(
                  unaligned, header_bytes, &decoded_bindingindex,
                  &decoded_buffer, &decoded_offset, NULL),
              "glBindVertexBuffer rejects a missing stride output");
    }

    {
        uint8_t payload[8] = {0};
        uint8_t unaligned_payload[9] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_mode = UINT32_C(0x00000004);
        uint32_t decoded_mode = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_mode, sizeof(expected_mode));
        payload[4] = 0xA1;
        payload[5] = 0xB2;
        payload[6] = 0xC3;
        payload[7] = 0xD4;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(uint32_t), &decoded_mode),
              "glBeginTransformFeedback accepts its exact unaligned GLenum header");
        check(decoded_mode == expected_mode,
              "glBeginTransformFeedback preserves the primitive mode value");
        check(express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(payload), &decoded_mode),
              "glBeginTransformFeedback ignores descriptor tail capacity");

        decoded_mode = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(uint32_t) - 1, &decoded_mode),
              "glBeginTransformFeedback rejects a truncated GLenum header");
        check(decoded_mode == 0,
              "glBeginTransformFeedback clears its decoded mode after truncation");
    }


    /* glShadeModel uses the bounded single-32-bit GLenum payload contract. */
    {
        uint8_t payload[8] = {0};
        uint8_t unaligned_storage[9] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_mode = UINT32_C(0x00001D00); /* GL_FLAT */
        uint32_t decoded_mode = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_mode, sizeof(expected_mode));
        payload[4] = 0xA1;
        payload[5] = 0xB2;
        payload[6] = 0xC3;
        payload[7] = 0xD4;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(expected_mode), &decoded_mode),
              "glShadeModel accepts its exact unaligned GLenum payload");
        check(decoded_mode == expected_mode,
              "glShadeModel preserves the complete shading-mode enum");
        check(express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(payload), &decoded_mode),
              "glShadeModel ignores descriptor tail capacity");

        decoded_mode = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(expected_mode) - 1, &decoded_mode),
              "glShadeModel rejects a truncated GLenum payload");
        check(decoded_mode == 0,
              "glShadeModel clears the decoded enum after truncation");
        check(!express_gpu_gl_uint_header_decode(
                  NULL, sizeof(expected_mode), &decoded_mode),
              "glShadeModel rejects a null payload");
    }


    /* glTexEnvx uses the packed target/pname/signed-GLfixed 12-byte record. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_storage[17] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x2300); /* GL_TEXTURE_ENV */
        const uint32_t expected_pname = UINT32_C(0x2201);
        const int32_t expected_fixed = INT32_C(-65536);
        uint32_t decoded_target = 0;
        uint32_t decoded_pname = 0;
        uint32_t decoded_fixed_bits = 0;
        int32_t decoded_fixed = 0;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_fixed,
            sizeof(expected_fixed));
        payload[12] = UINT8_C(0xA1);
        payload[13] = UINT8_C(0xB2);
        payload[14] = UINT8_C(0xC3);
        payload[15] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_pname,
                  &decoded_fixed_bits),
              "glTexEnvx accepts exact unaligned 12-byte input");
        memcpy(&decoded_fixed, &decoded_fixed_bits, sizeof(decoded_fixed));
        check(decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  decoded_fixed == expected_fixed,
              "glTexEnvx preserves target/pname order and signed fixed-point bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_target, &decoded_pname,
                  &decoded_fixed_bits),
              "glTexEnvx ignores descriptor tail capacity");

        decoded_target = decoded_pname = decoded_fixed_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_pname,
                  &decoded_fixed_bits),
              "glTexEnvx rejects truncated fixed-point payload");
        check(decoded_target == 0 && decoded_pname == 0 &&
                  decoded_fixed_bits == 0,
              "glTexEnvx clears decoded fields after truncation");
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_target, &decoded_pname, &decoded_fixed_bits),
              "glTexEnvx rejects null payload");
    }

    /* glTexEnvxOES shares the packed target/pname/signed-GLfixed record. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_storage[17] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x2300); /* GL_TEXTURE_ENV */
        const uint32_t expected_pname = UINT32_C(0x2201);
        const int32_t expected_fixed = INT32_MIN + INT32_C(0x468A);
        uint32_t decoded_target = 0;
        uint32_t decoded_pname = 0;
        uint32_t decoded_fixed_bits = 0;
        int32_t decoded_fixed = 0;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_fixed,
            sizeof(expected_fixed));
        payload[12] = UINT8_C(0xE1);
        payload[13] = UINT8_C(0xD2);
        payload[14] = UINT8_C(0xC3);
        payload[15] = UINT8_C(0xB4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_target, &decoded_pname, &decoded_fixed_bits),
              "glTexEnvxOES accepts exact unaligned 12-byte input");
        memcpy(&decoded_fixed, &decoded_fixed_bits, sizeof(decoded_fixed));
        check(decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  decoded_fixed == expected_fixed,
              "glTexEnvxOES preserves target/pname order and signed GLfixed bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned, sizeof(payload),
                  &decoded_target, &decoded_pname, &decoded_fixed_bits) &&
                  decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  decoded_fixed_bits == (uint32_t)expected_fixed,
              "glTexEnvxOES ignores descriptor tail capacity");

        decoded_target = decoded_pname = decoded_fixed_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_pname,
                  &decoded_fixed_bits),
              "glTexEnvxOES rejects truncated fixed-point payload");
        check(decoded_target == 0 && decoded_pname == 0 &&
                  decoded_fixed_bits == 0,
              "glTexEnvxOES clears decoded fields after truncation");

        decoded_target = decoded_pname = decoded_fixed_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_target, &decoded_pname, &decoded_fixed_bits),
              "glTexEnvxOES rejects null payload");
        check(decoded_target == 0 && decoded_pname == 0 &&
                  decoded_fixed_bits == 0,
              "glTexEnvxOES clears decoded fields after null input");

        check(!express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  NULL, &decoded_pname, &decoded_fixed_bits),
              "glTexEnvxOES rejects missing output pointers");
    }

    /* glTexEnvf/glTexEnvi share the bounded target/pname/32-bit value header. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_storage[17] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x2300);
        const uint32_t expected_pname = UINT32_C(0x2201);
        const uint32_t expected_float_bits = UINT32_C(0x7FC12345);
        uint32_t decoded_target = 0;
        uint32_t decoded_pname = 0;
        uint32_t decoded_value_bits = 0;
        float decoded_float = 0.0f;
        uint32_t roundtrip_float_bits = 0;
        const int32_t expected_integer = INT32_C(-17);
        int32_t decoded_integer = 0;

        check(sizeof(float) == sizeof(uint32_t),
              "glTexEnvf host float matches the 32-bit wire width");

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_float_bits,
            sizeof(expected_float_bits));
        payload[12] = UINT8_C(0xA1);
        payload[13] = UINT8_C(0xB2);
        payload[14] = UINT8_C(0xC3);
        payload[15] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_pname,
                  &decoded_value_bits),
              "glTexEnvf accepts exact unaligned 12-byte input");
        memcpy(&decoded_float, &decoded_value_bits, sizeof(decoded_float));
        memcpy(&roundtrip_float_bits, &decoded_float,
            sizeof(roundtrip_float_bits));
        check(decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  roundtrip_float_bits == expected_float_bits,
              "glTexEnvf preserves target/pname order and exact float bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_target, &decoded_pname,
                  &decoded_value_bits),
              "glTexEnvf ignores descriptor tail capacity");

        memcpy(payload + 2 * sizeof(uint32_t), &expected_integer,
            sizeof(expected_integer));
        memcpy(unaligned, payload, sizeof(payload));
        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_pname,
                  &decoded_value_bits),
              "glTexEnvi accepts exact unaligned 12-byte input");
        memcpy(&decoded_integer, &decoded_value_bits, sizeof(decoded_integer));
        check(decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  decoded_integer == expected_integer,
              "glTexEnvi preserves target/pname order and signed integer value");

        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_pname,
                  &decoded_value_bits),
              "glTexEnvf/glTexEnvi reject truncated fixed-size payloads");
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_target, &decoded_pname, &decoded_value_bits),
              "glTexEnvf/glTexEnvi reject null payloads");
    }

    /* glTexGenxOES uses coord/pname/signed-GLfixed in a fixed 12-byte record. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_storage[17] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_coord = UINT32_C(0x2000); /* GL_S */
        const uint32_t expected_pname = UINT32_C(0x2500); /* GL_TEXTURE_GEN_MODE */
        const int32_t expected_fixed = INT32_C(-32768);
        uint32_t decoded_coord = 0;
        uint32_t decoded_pname = 0;
        uint32_t decoded_fixed_bits = 0;
        int32_t decoded_fixed = 0;

        memcpy(payload, &expected_coord, sizeof(expected_coord));
        memcpy(payload + sizeof(expected_coord), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_fixed,
            sizeof(expected_fixed));
        payload[12] = UINT8_C(0xA1);
        payload[13] = UINT8_C(0xB2);
        payload[14] = UINT8_C(0xC3);
        payload[15] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, &decoded_coord, &decoded_pname,
                  &decoded_fixed_bits),
              "glTexGenxOES accepts exact unaligned 12-byte input");
        memcpy(&decoded_fixed, &decoded_fixed_bits, sizeof(decoded_fixed));
        check(decoded_coord == expected_coord &&
                  decoded_pname == expected_pname &&
                  decoded_fixed == expected_fixed,
              "glTexGenxOES preserves coord/pname order and signed fixed-point bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_coord, &decoded_pname,
                  &decoded_fixed_bits),
              "glTexGenxOES ignores descriptor tail capacity");

        decoded_coord = decoded_pname = decoded_fixed_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_coord, &decoded_pname,
                  &decoded_fixed_bits),
              "glTexGenxOES rejects truncated fixed-point payload");
        check(decoded_coord == 0 && decoded_pname == 0 &&
                  decoded_fixed_bits == 0,
              "glTexGenxOES clears decoded fields after truncation");
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_coord, &decoded_pname, &decoded_fixed_bits),
              "glTexGenxOES rejects null payload");
    }

    /* glTexGenxvOES uses one mode value and four plane coefficients. */
    {
        size_t value_count = 0;

        check(express_gpu_gl_tex_gen_value_count(UINT32_C(0x2500),
                  &value_count) && value_count == 1,
              "glTexGenxvOES mode pname requires one fixed value");
        value_count = 0;
        check(express_gpu_gl_tex_gen_value_count(UINT32_C(0x2501),
                  &value_count) && value_count == 4,
              "glTexGenxvOES object-plane pname requires four fixed values");
        value_count = 0;
        check(express_gpu_gl_tex_gen_value_count(UINT32_C(0x2502),
                  &value_count) && value_count == 4,
              "glTexGenxvOES eye-plane pname requires four fixed values");
        value_count = 0;
        check(express_gpu_gl_tex_gen_value_count(UINT32_C(0xDEADBEEF),
                  &value_count) && value_count == 1,
              "glTexGenxvOES preserves the one-value invalid-pname fallback");
        check(!express_gpu_gl_tex_gen_value_count(UINT32_C(0x2501), NULL),
              "glTexGenxvOES pname-count helper rejects a missing output");
    }

    /* Validate and copy the complete fixed-point object-plane vector. */
    {
        uint8_t payload[25] = {0};
        uint8_t unaligned_storage[26] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_coord = UINT32_C(0x2000); /* GL_S */
        const uint32_t expected_pname = UINT32_C(0x2501); /* GL_OBJECT_PLANE */
        const int32_t expected_values[4] = {
            INT32_C(-65536), INT32_MIN + 17, INT32_MAX - 23, INT32_C(-7)
        };
        int32_t decoded_values[4] = {0, 0, 0, 0};
        uint32_t decoded_coord = 0;
        uint32_t decoded_pname = 0;
        size_t value_count = 0;
        size_t values_offset = 0;
        size_t required_bytes = 0;
        const size_t header_bytes = 2 * sizeof(uint32_t);
        const size_t vector_bytes = sizeof(expected_values);

        memcpy(payload, &expected_coord, sizeof(expected_coord));
        memcpy(payload + sizeof(expected_coord), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + header_bytes, expected_values, vector_bytes);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_tex_gen_value_count(expected_pname, &value_count) &&
                  value_count == 4,
              "glTexGenxvOES selects four values for object-plane pname");
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, header_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_coord, &decoded_pname, &values_offset,
                  &required_bytes),
              "glTexGenxvOES accepts complete unaligned object-plane payload");
        memcpy(decoded_values, unaligned + values_offset, vector_bytes);
        check(decoded_coord == expected_coord &&
                  decoded_pname == expected_pname &&
                  required_bytes == header_bytes + vector_bytes &&
                  memcmp(decoded_values, expected_values, vector_bytes) == 0,
              "glTexGenxvOES preserves coord/pname order and all signed fixed-point values");
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_coord, &decoded_pname, &values_offset,
                  &required_bytes),
              "glTexGenxvOES ignores descriptor tail after the full vector");

        required_bytes = 99;
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, header_bytes + vector_bytes - 1,
                  sizeof(uint32_t), value_count, &decoded_coord, &decoded_pname,
                  &values_offset, &required_bytes) && required_bytes == 0,
              "glTexGenxvOES rejects a truncated plane vector");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  NULL, header_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_coord, &decoded_pname, &values_offset,
                  &required_bytes) && required_bytes == 0,
              "glTexGenxvOES rejects a null vector payload");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_coord, &decoded_pname, &values_offset,
                  &required_bytes) && required_bytes == 0,
              "glTexGenxvOES rejects overflowing vector byte counts");
    }

    /* glTexEnvxvOES uses the packed target/pname/fixed-point vector record. */
    {
        const size_t header_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[24] = {0};
        uint8_t unaligned_storage[25] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x2300); /* GL_TEXTURE_ENV */
        const uint32_t expected_pname = UINT32_C(0x2201); /* GL_TEXTURE_ENV_COLOR */
        const int32_t expected_values[4] = {
            INT32_C(-65536), INT32_MIN + 29, INT32_MAX - 37, INT32_C(-11)
        };
        int32_t decoded_values[4] = {0, 0, 0, 0};
        uint32_t decoded_target = 0;
        uint32_t decoded_pname = 0;
        size_t values_offset = 0;
        size_t required_bytes = 0;
        const size_t value_count = 4;
        const size_t vector_bytes = sizeof(expected_values);

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + header_bytes, expected_values, vector_bytes);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_target, &decoded_pname, &values_offset,
                  &required_bytes),
              "glTexEnvxvOES accepts complete unaligned four-value payload");
        memcpy(decoded_values, unaligned + values_offset, vector_bytes);
        check(decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  required_bytes == sizeof(payload) &&
                  memcmp(decoded_values, expected_values, vector_bytes) == 0,
              "glTexEnvxvOES preserves target/pname order and signed fixed-point vector bits");
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload) + 1, sizeof(uint32_t), value_count,
                  &decoded_target, &decoded_pname, &values_offset,
                  &required_bytes),
              "glTexEnvxvOES ignores descriptor tail after the complete vector");

        required_bytes = 99;
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload) - 1, sizeof(uint32_t), value_count,
                  &decoded_target, &decoded_pname, &values_offset,
                  &required_bytes) && required_bytes == 0,
              "glTexEnvxvOES rejects a truncated four-value vector");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  NULL, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_target, &decoded_pname, &values_offset,
                  &required_bytes) && required_bytes == 0,
              "glTexEnvxvOES rejects a null vector payload");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_target, &decoded_pname, &values_offset,
                  &required_bytes) && required_bytes == 0,
              "glTexEnvxvOES rejects overflowing vector byte counts");
    }

    /* Scalar texture-environment pnames retain a one-value record. */
    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[13] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x2300);
        const uint32_t expected_pname = UINT32_C(0x2200); /* GL_TEXTURE_ENV_MODE */
        const int32_t expected_mode = INT32_C(0x2100); /* GL_MODULATE */
        uint32_t decoded_target = 0;
        uint32_t decoded_pname = 0;
        size_t values_offset = 0;
        size_t required_bytes = 0;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_mode,
            sizeof(expected_mode));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  &decoded_target, &decoded_pname, &values_offset,
                  &required_bytes) &&
                  decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  required_bytes == sizeof(payload),
              "glTexEnvxvOES scalar pname accepts exact 12-byte payload");
    }

    /* glBindProgramPipeline shares this bounded single-GLuint contract. */
    {
        uint8_t payload[8] = {0};
        uint8_t unaligned_payload[9] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected = UINT32_C(0xF1E2D3C4);
        uint32_t decoded = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected, sizeof(expected));
        payload[4] = 0xA1;
        payload[5] = 0xB2;
        payload[6] = 0xC3;
        payload[7] = 0xD4;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(uint32_t), &decoded),
              "glBindProgramPipeline single-GLuint header accepts exact unaligned input");
        check(decoded == expected,
              "glBindProgramPipeline header preserves the complete pipeline name");
        check(express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(payload), &decoded),
              "glBindProgramPipeline header ignores unused descriptor tail capacity");

        decoded = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(uint32_t) - 1, &decoded),
              "glBindProgramPipeline header rejects truncated pipeline name");
        check(decoded == 0,
              "glBindProgramPipeline header clears output on truncation");
        check(!express_gpu_gl_uint_header_decode(
                  NULL, sizeof(uint32_t), &decoded),
              "glBindProgramPipeline header rejects null payload");
        check(!express_gpu_gl_uint_header_decode(
                  unaligned, sizeof(uint32_t), NULL),
              "glBindProgramPipeline header rejects a missing output pointer");
    }

    check(express_gpu_gl_query_output_bytes(8, 12, 20, &required),
          "metadata plus requested string capacity is accepted");
    check(required == 20, "required size includes fixed header");
    check(express_gpu_gl_query_output_bytes(0, 12, 12, &required),
          "zero-length variable output is accepted when header fits");
    check(required == 12, "zero-length output still reserves metadata");
    check(!express_gpu_gl_query_output_bytes(8, 12, 19, &required),
          "short result descriptor is rejected");
    check(required == 0, "rejected descriptor clears required size");
    check(!express_gpu_gl_query_output_bytes(-1, 4, 16, &required),
          "negative GL buffer size is rejected");
    check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX, SIZE_MAX, &required),
          "fixed header plus variable result overflow is rejected");
    check(!express_gpu_gl_query_output_bytes(1, 4, 5, NULL),
          "missing result-size output pointer is rejected");

    check(express_gpu_gl_query_output_bytes(256, binary_prefix,
          binary_prefix + 256, &required),
          "program-binary capacity includes length and format metadata");
    check(required == binary_prefix + 256,
          "program-binary result size is exact");
    check(!express_gpu_gl_query_output_bytes(256, binary_prefix,
          binary_prefix + 255, &required),
          "truncated program-binary output is rejected");
    check(express_gpu_gl_query_output_bytes(256, binary_prefix,
          binary_prefix + 272, &required) &&
          required == binary_prefix + 256,
          "program-binary copy extent excludes unused descriptor tail");
    check(express_gpu_gl_query_output_bytes(0, binary_prefix,
          binary_prefix, &required) && required == binary_prefix,
          "zero-byte program binary still reserves length and format metadata");
    check(!express_gpu_gl_query_output_bytes(-1, binary_prefix,
          binary_prefix, &required) && required == 0,
          "program-binary output rejects negative bufSize");

    check(express_gpu_gl_query_output_bytes(64, length_prefix,
          length_prefix + 64, &required),
          "shader-source capacity includes length metadata");
    check(required == length_prefix + 64,
          "shader-source result size is exact");
    check(express_gpu_gl_query_output_bytes(0, length_prefix,
          length_prefix, &required) && required == length_prefix,
          "empty pipeline info log still reserves length metadata");
    check(!express_gpu_gl_query_output_bytes(0, length_prefix,
          length_prefix - 1, &required),
          "short pipeline log header is rejected");

    {
        size_t scalar_result_bytes = 99;
        check(express_gpu_gl_query_output_bytes(0, sizeof(uint32_t),
                  sizeof(uint32_t), &scalar_result_bytes) &&
                  scalar_result_bytes == sizeof(uint32_t),
              "GLuint program-resource index accepts exact scalar result capacity");
        check(express_gpu_gl_query_output_bytes(0, sizeof(uint32_t),
                  2 * sizeof(uint32_t), &scalar_result_bytes) &&
                  scalar_result_bytes == sizeof(uint32_t),
              "GLuint program-resource result excludes excess descriptor tail");
        check(!express_gpu_gl_query_output_bytes(0, sizeof(uint32_t),
                  sizeof(uint32_t) - 1, &scalar_result_bytes) &&
                  scalar_result_bytes == 0,
              "GLuint program-resource result rejects truncated descriptor");
        check(express_gpu_gl_query_output_bytes(0, sizeof(int32_t),
                  sizeof(int32_t), &scalar_result_bytes) &&
                  scalar_result_bytes == sizeof(int32_t),
              "GLint program-resource location accepts exact scalar result capacity");
        check(!express_gpu_gl_query_output_bytes(0, sizeof(int32_t),
                  sizeof(int32_t) - 1, &scalar_result_bytes) &&
                  scalar_result_bytes == 0,
              "GLint program-resource location rejects truncated descriptor");
    }

    {
        size_t active_name_bytes = 0;
        const size_t active_name_prefix =
            sizeof(int32_t) + sizeof(int32_t) + sizeof(uint32_t);

        check(express_gpu_gl_query_output_bytes(48, active_name_prefix,
                  active_name_prefix + 48, &active_name_bytes),
              "active attribute name accepts exact metadata and name capacity");
        check(active_name_bytes == active_name_prefix + 48,
              "active attribute result extent includes all fixed metadata");
        check(!express_gpu_gl_query_output_bytes(48, active_name_prefix,
                  active_name_prefix + 47, &active_name_bytes),
              "active uniform name rejects a one-byte-short result descriptor");
        check(active_name_bytes == 0,
              "truncated active uniform result clears required byte count");
        check(express_gpu_gl_query_output_bytes(48, active_name_prefix,
                  active_name_prefix + 64, &active_name_bytes) &&
                  active_name_bytes == active_name_prefix + 48,
              "active getter copy extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, active_name_prefix,
                  active_name_prefix, &active_name_bytes) &&
                  active_name_bytes == active_name_prefix,
              "zero-length active name still reserves length, size and type metadata");
        check(!express_gpu_gl_query_output_bytes(-1, active_name_prefix,
                  active_name_prefix, &active_name_bytes),
              "active getter rejects negative name capacity");
    }

    {
        size_t resource_name_bytes = 0;
        const size_t resource_name_prefix = sizeof(int32_t);

        check(express_gpu_gl_query_output_bytes(32, resource_name_prefix,
                  resource_name_prefix + 32, &resource_name_bytes),
              "program resource name accepts exact length metadata and name capacity");
        check(resource_name_bytes == resource_name_prefix + 32,
              "program resource name extent includes its fixed length prefix");
        check(!express_gpu_gl_query_output_bytes(32, resource_name_prefix,
                  resource_name_prefix + 31, &resource_name_bytes),
              "program resource name rejects a one-byte-short output descriptor");
        check(resource_name_bytes == 0,
              "truncated program resource name clears required byte count");
        check(express_gpu_gl_query_output_bytes(32, resource_name_prefix,
                  resource_name_prefix + 48, &resource_name_bytes) &&
                  resource_name_bytes == resource_name_prefix + 32,
              "program resource name copy extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, resource_name_prefix,
                  resource_name_prefix, &resource_name_bytes) &&
                  resource_name_bytes == resource_name_prefix,
              "zero-length program resource name still reserves length metadata");
        check(!express_gpu_gl_query_output_bytes(-1, resource_name_prefix,
                  resource_name_prefix, &resource_name_bytes),
              "program resource name rejects negative bufSize");
    }


    {
        size_t props_bytes = 99;
        size_t resourceiv_bytes = 99;
        const size_t value_size = sizeof(int32_t);
        const size_t length_prefix = sizeof(int32_t);

        check(express_gpu_gl_counted_array_bytes(3, sizeof(uint32_t),
                  3 * sizeof(uint32_t), &props_bytes) &&
                  props_bytes == 3 * sizeof(uint32_t),
              "program resource property list accepts exact GLenum array capacity");
        check(!express_gpu_gl_counted_array_bytes(3, sizeof(uint32_t),
                  3 * sizeof(uint32_t) - 1, &props_bytes) &&
                  props_bytes == 0,
              "program resource property list rejects a truncated input array");
        check(!express_gpu_gl_counted_array_bytes(-1, sizeof(uint32_t),
                  sizeof(uint32_t), &props_bytes) && props_bytes == 0,
              "program resource property list rejects negative propCount");

        check(express_gpu_gl_counted_array_bytes_with_prefix(4, value_size,
                  length_prefix, length_prefix + 4 * value_size,
                  &resourceiv_bytes) &&
                  resourceiv_bytes == length_prefix + 4 * value_size,
              "program resource values accept exact length-prefix and GLint capacity");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(4, value_size,
                  length_prefix, length_prefix + 4 * value_size - 1,
                  &resourceiv_bytes) && resourceiv_bytes == 0,
              "program resource values reject a one-byte-short output descriptor");
        check(express_gpu_gl_counted_array_bytes_with_prefix(4, value_size,
                  length_prefix, length_prefix + 4 * value_size + 24,
                  &resourceiv_bytes) &&
                  resourceiv_bytes == length_prefix + 4 * value_size,
              "program resource copy extent excludes unused output descriptor tail");
        check(express_gpu_gl_counted_array_bytes_with_prefix(0, value_size,
                  length_prefix, length_prefix, &resourceiv_bytes) &&
                  resourceiv_bytes == length_prefix,
              "zero-sized program resource result still reserves length metadata");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(-1, value_size,
                  length_prefix, length_prefix, &resourceiv_bytes) &&
                  resourceiv_bytes == 0,
              "program resource values reject negative bufSize");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(INT32_MAX,
                  SIZE_MAX, length_prefix, SIZE_MAX, &resourceiv_bytes) &&
                  resourceiv_bytes == 0,
              "program resource value count rejects multiplication overflow");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(1, 0,
                  length_prefix, length_prefix, &resourceiv_bytes) &&
                  resourceiv_bytes == 0,
              "program resource value count rejects zero element width");
    }


    {
        size_t attached_shader_bytes = 99;
        const size_t count_prefix = sizeof(int32_t);
        const size_t shader_id_size = sizeof(uint32_t);

        check(express_gpu_gl_counted_array_bytes_with_prefix(5,
                  shader_id_size, count_prefix,
                  count_prefix + 5 * shader_id_size,
                  &attached_shader_bytes) &&
                  attached_shader_bytes == count_prefix + 5 * shader_id_size,
              "attached shader result accepts exact count-prefix and GLuint capacity");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(5,
                  shader_id_size, count_prefix,
                  count_prefix + 5 * shader_id_size - 1,
                  &attached_shader_bytes) &&
                  attached_shader_bytes == 0,
              "attached shader result rejects a truncated output descriptor");
        check(express_gpu_gl_counted_array_bytes_with_prefix(5,
                  shader_id_size, count_prefix,
                  count_prefix + 5 * shader_id_size + 32,
                  &attached_shader_bytes) &&
                  attached_shader_bytes == count_prefix + 5 * shader_id_size,
              "attached shader copy extent excludes unused descriptor tail");
        check(express_gpu_gl_counted_array_bytes_with_prefix(0,
                  shader_id_size, count_prefix, count_prefix,
                  &attached_shader_bytes) &&
                  attached_shader_bytes == count_prefix,
              "zero-capacity attached shader result still reserves count metadata");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(-1,
                  shader_id_size, count_prefix, count_prefix,
                  &attached_shader_bytes) &&
                  attached_shader_bytes == 0,
              "attached shader result rejects negative maxCount");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(INT32_MAX,
                  SIZE_MAX, count_prefix, SIZE_MAX,
                  &attached_shader_bytes) &&
                  attached_shader_bytes == 0,
              "attached shader result rejects count multiplication overflow");
        check(!express_gpu_gl_counted_array_bytes_with_prefix(1, 0,
                  count_prefix, count_prefix, &attached_shader_bytes) &&
                  attached_shader_bytes == 0,
              "attached shader result rejects zero element width");
    }


    {
        size_t pipeline_log_bytes = 99;
        const size_t length_prefix = sizeof(int32_t);
        const int32_t log_capacity = 96;

        check(express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity,
                  &pipeline_log_bytes) &&
                  pipeline_log_bytes == length_prefix + (size_t)log_capacity,
              "program pipeline info log accepts exact length-prefix and string capacity");
        check(!express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity - 1,
                  &pipeline_log_bytes) &&
                  pipeline_log_bytes == 0,
              "program pipeline info log rejects a one-byte-short output descriptor");
        check(express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity + 32,
                  &pipeline_log_bytes) &&
                  pipeline_log_bytes == length_prefix + (size_t)log_capacity,
              "program pipeline info log extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, length_prefix,
                  length_prefix, &pipeline_log_bytes) &&
                  pipeline_log_bytes == length_prefix,
              "empty program pipeline info log still reserves length metadata");
        check(!express_gpu_gl_query_output_bytes(-1, length_prefix,
                  length_prefix, &pipeline_log_bytes) &&
                  pipeline_log_bytes == 0,
              "program pipeline info log rejects negative bufSize");
        check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX,
                  SIZE_MAX, &pipeline_log_bytes) &&
                  pipeline_log_bytes == 0,
              "program pipeline info log rejects result-size addition overflow");
    }


    {
        size_t program_log_bytes = 99;
        const size_t length_prefix = sizeof(int32_t);
        const int32_t log_capacity = 128;

        check(express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity,
                  &program_log_bytes) &&
                  program_log_bytes == length_prefix + (size_t)log_capacity,
              "program info log accepts exact length-prefix and log capacity");
        check(!express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity - 1,
                  &program_log_bytes) && program_log_bytes == 0,
              "program info log rejects truncated output descriptor");
        check(express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity + 32,
                  &program_log_bytes) &&
                  program_log_bytes == length_prefix + (size_t)log_capacity,
              "program info log copy extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, length_prefix,
                  length_prefix, &program_log_bytes) &&
                  program_log_bytes == length_prefix,
              "empty program info log still reserves length metadata");
        check(!express_gpu_gl_query_output_bytes(-1, length_prefix,
                  length_prefix, &program_log_bytes) && program_log_bytes == 0,
              "program info log rejects negative bufSize");
        check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX,
                  SIZE_MAX, &program_log_bytes) && program_log_bytes == 0,
              "program info log rejects output-size addition overflow");
    }

    {
        size_t shader_log_bytes = 99;
        const size_t length_prefix = sizeof(int32_t);
        const int32_t log_capacity = 64;

        check(express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity,
                  &shader_log_bytes) &&
                  shader_log_bytes == length_prefix + (size_t)log_capacity,
              "shader info log accepts exact length-prefix and log capacity");
        check(!express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity - 1,
                  &shader_log_bytes) && shader_log_bytes == 0,
              "shader info log rejects truncated output descriptor");
        check(express_gpu_gl_query_output_bytes(log_capacity, length_prefix,
                  length_prefix + (size_t)log_capacity + 16,
                  &shader_log_bytes) &&
                  shader_log_bytes == length_prefix + (size_t)log_capacity,
              "shader info log copy extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, length_prefix,
                  length_prefix, &shader_log_bytes) &&
                  shader_log_bytes == length_prefix,
              "empty shader info log still reserves length metadata");
        check(!express_gpu_gl_query_output_bytes(-1, length_prefix,
                  length_prefix, &shader_log_bytes) && shader_log_bytes == 0,
              "shader info log rejects negative bufSize");
        check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX,
                  SIZE_MAX, &shader_log_bytes) && shader_log_bytes == 0,
              "shader info log rejects output-size addition overflow");
    }


    {
        size_t shader_source_bytes = 99;
        const size_t source_prefix = sizeof(int32_t);
        const int32_t source_capacity = 72;

        check(express_gpu_gl_query_output_bytes(source_capacity,
                  source_prefix, source_prefix + (size_t)source_capacity,
                  &shader_source_bytes) &&
                  shader_source_bytes == source_prefix + (size_t)source_capacity,
              "shader source accepts exact length-prefix and source capacity");
        check(!express_gpu_gl_query_output_bytes(source_capacity,
                  source_prefix,
                  source_prefix + (size_t)source_capacity - 1,
                  &shader_source_bytes) && shader_source_bytes == 0,
              "shader source rejects a one-byte-short output descriptor");
        check(express_gpu_gl_query_output_bytes(source_capacity,
                  source_prefix,
                  source_prefix + (size_t)source_capacity + 24,
                  &shader_source_bytes) &&
                  shader_source_bytes == source_prefix + (size_t)source_capacity,
              "shader source copy extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, source_prefix,
                  source_prefix, &shader_source_bytes) &&
                  shader_source_bytes == source_prefix,
              "empty shader source still reserves its length prefix");
        check(!express_gpu_gl_query_output_bytes(-1, source_prefix,
                  source_prefix, &shader_source_bytes) &&
                  shader_source_bytes == 0,
              "shader source rejects negative bufSize");
        check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX,
                  SIZE_MAX, &shader_source_bytes) &&
                  shader_source_bytes == 0,
              "shader source rejects result-size addition overflow");
    }


    {
        size_t block_name_bytes = 99;
        const size_t name_prefix = sizeof(int32_t);
        const int32_t name_capacity = 56;

        check(express_gpu_gl_query_output_bytes(name_capacity, name_prefix,
                  name_prefix + (size_t)name_capacity, &block_name_bytes) &&
                  block_name_bytes == name_prefix + (size_t)name_capacity,
              "active uniform block name accepts exact length-prefix and name capacity");
        check(!express_gpu_gl_query_output_bytes(name_capacity, name_prefix,
                  name_prefix + (size_t)name_capacity - 1, &block_name_bytes) &&
                  block_name_bytes == 0,
              "active uniform block name rejects a one-byte-short descriptor");
        check(express_gpu_gl_query_output_bytes(name_capacity, name_prefix,
                  name_prefix + (size_t)name_capacity + 20, &block_name_bytes) &&
                  block_name_bytes == name_prefix + (size_t)name_capacity,
              "active uniform block name copy extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, name_prefix,
                  name_prefix, &block_name_bytes) &&
                  block_name_bytes == name_prefix,
              "empty active uniform block name still reserves length metadata");
        check(!express_gpu_gl_query_output_bytes(-1, name_prefix,
                  name_prefix, &block_name_bytes) && block_name_bytes == 0,
              "active uniform block name rejects negative bufSize");
        check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX,
                  SIZE_MAX, &block_name_bytes) && block_name_bytes == 0,
              "active uniform block name rejects result-size addition overflow");
    }


    {
        size_t varying_bytes = 99;
        const size_t varying_prefix =
            sizeof(int32_t) * 2 + sizeof(uint32_t);
        const int32_t name_capacity = 80;

        check(express_gpu_gl_query_output_bytes(name_capacity, varying_prefix,
                  varying_prefix + (size_t)name_capacity, &varying_bytes) &&
                  varying_bytes == varying_prefix + (size_t)name_capacity,
              "transform-feedback varying accepts exact length, size, type and name capacity");
        check(!express_gpu_gl_query_output_bytes(name_capacity, varying_prefix,
                  varying_prefix + (size_t)name_capacity - 1, &varying_bytes) &&
                  varying_bytes == 0,
              "transform-feedback varying rejects a one-byte-short descriptor");
        check(express_gpu_gl_query_output_bytes(name_capacity, varying_prefix,
                  varying_prefix + (size_t)name_capacity + 28, &varying_bytes) &&
                  varying_bytes == varying_prefix + (size_t)name_capacity,
              "transform-feedback varying copy extent excludes unused descriptor tail");
        check(express_gpu_gl_query_output_bytes(0, varying_prefix,
                  varying_prefix, &varying_bytes) &&
                  varying_bytes == varying_prefix,
              "empty transform-feedback varying name still reserves all metadata fields");
        check(!express_gpu_gl_query_output_bytes(-1, varying_prefix,
                  varying_prefix, &varying_bytes) && varying_bytes == 0,
              "transform-feedback varying rejects negative bufSize");
        check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX,
                  SIZE_MAX, &varying_bytes) && varying_bytes == 0,
              "transform-feedback varying rejects result-size addition overflow");
    }

    {
        size_t matrix_bytes = 99;

        check(express_gpu_gl_query_matrix_output_bytes(4, 132, &matrix_bytes) &&
                  matrix_bytes == 132,
              "glQueryMatrixxOES accepts its exact 132-byte result layout");
        check(!express_gpu_gl_query_matrix_output_bytes(4, 131, &matrix_bytes) &&
                  matrix_bytes == 0,
              "glQueryMatrixxOES rejects a truncated result descriptor");
        check(express_gpu_gl_query_matrix_output_bytes(4, 140, &matrix_bytes) &&
                  matrix_bytes == 132,
              "glQueryMatrixxOES copy-back excludes descriptor tail capacity");
        check(!express_gpu_gl_query_matrix_output_bytes(8, 264, &matrix_bytes) &&
                  matrix_bytes == 0,
              "glQueryMatrixxOES rejects unsupported component widths");

        check(express_gpu_gl_query_output_bytes((int32_t)sizeof(uint32_t),
                  0, sizeof(uint32_t), &matrix_bytes) &&
                  matrix_bytes == sizeof(uint32_t),
              "framebuffer-status scalar result uses exactly one GLenum");
        check(!express_gpu_gl_query_output_bytes((int32_t)sizeof(uint32_t),
                  0, sizeof(uint32_t) - 1, &matrix_bytes) &&
                  matrix_bytes == 0,
              "framebuffer-status scalar rejects truncated output capacity");
    }


    {
        size_t shader_precision_bytes = 99;

        check(express_gpu_gl_shader_precision_output_bytes(4, 12,
                  &shader_precision_bytes) && shader_precision_bytes == 12,
              "glGetShaderPrecisionFormat accepts its exact three-GLint result");
        check(!express_gpu_gl_shader_precision_output_bytes(4, 11,
                  &shader_precision_bytes) && shader_precision_bytes == 0,
              "glGetShaderPrecisionFormat rejects a truncated result descriptor");
        check(express_gpu_gl_shader_precision_output_bytes(4, 20,
                  &shader_precision_bytes) && shader_precision_bytes == 12,
              "glGetShaderPrecisionFormat copy extent excludes descriptor tail");
        check(!express_gpu_gl_shader_precision_output_bytes(8, 24,
                  &shader_precision_bytes) && shader_precision_bytes == 0,
              "glGetShaderPrecisionFormat rejects an unsupported element width");
        check(!express_gpu_gl_shader_precision_output_bytes(4, 12, NULL),
              "glGetShaderPrecisionFormat rejects a missing size output");
    }


    {
        size_t sync_header_bytes = 99;
        size_t sync_result_bytes = 99;
        const size_t sync_header_size =
            sizeof(uint64_t) + sizeof(uint32_t) + sizeof(uint64_t);

        check(express_gpu_gl_query_output_bytes(0, sync_header_size,
                  sync_header_size, &sync_header_bytes) &&
                  sync_header_bytes == sync_header_size,
              "glClientWaitSync accepts its exact 20-byte input header");
        check(!express_gpu_gl_query_output_bytes(0, sync_header_size,
                  sync_header_size - 1, &sync_header_bytes) &&
                  sync_header_bytes == 0,
              "glClientWaitSync rejects a truncated input header");
        check(express_gpu_gl_query_output_bytes(0, sync_header_size,
                  sync_header_size + 16, &sync_header_bytes) &&
                  sync_header_bytes == sync_header_size,
              "glClientWaitSync header decoder ignores descriptor tail bytes");

        check(express_gpu_gl_query_output_bytes((int32_t)sizeof(uint32_t),
                  0, sizeof(uint32_t), &sync_result_bytes) &&
                  sync_result_bytes == sizeof(uint32_t),
              "glClientWaitSync accepts its exact GLenum result capacity");
        check(!express_gpu_gl_query_output_bytes((int32_t)sizeof(uint32_t),
                  0, sizeof(uint32_t) - 1, &sync_result_bytes) &&
                  sync_result_bytes == 0,
              "glClientWaitSync rejects a truncated GLenum result descriptor");
        check(express_gpu_gl_query_output_bytes((int32_t)sizeof(uint32_t),
                  0, sizeof(uint32_t) + 16, &sync_result_bytes) &&
                  sync_result_bytes == sizeof(uint32_t),
              "glClientWaitSync copy extent excludes unused result descriptor tail");
    }


    {
        const size_t shader_binary_header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[32] = {0};
        uint8_t unaligned_payload[33] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        int32_t shader_count = 2;
        uint32_t binary_format = UINT32_C(0x8e21);
        int32_t binary_length = 5;
        uint32_t shader_ids[2] = { UINT32_C(0x10203040), UINT32_C(0x50607080) };
        const uint8_t binary_bytes[5] = { 0x11, 0x22, 0x33, 0x44, 0x55 };
        int32_t decoded_count = -1;
        uint32_t decoded_format = 0;
        int32_t decoded_length = -1;
        size_t shader_ids_offset = 99;
        size_t binary_offset = 99;
        size_t required_bytes = 99;
        size_t exact_bytes = shader_binary_header_bytes +
            sizeof(shader_ids) + sizeof(binary_bytes);

        memcpy(payload, &shader_count, sizeof(shader_count));
        memcpy(payload + sizeof(shader_count), &binary_format,
            sizeof(binary_format));
        memcpy(payload + sizeof(shader_count) + sizeof(binary_format),
            &binary_length, sizeof(binary_length));
        memcpy(payload + shader_binary_header_bytes, shader_ids,
            sizeof(shader_ids));
        memcpy(payload + shader_binary_header_bytes + sizeof(shader_ids),
            binary_bytes, sizeof(binary_bytes));
        memcpy(unaligned, payload, exact_bytes);

        check(express_gpu_gl_shader_binary_payload_layout(unaligned,
                  exact_bytes, &decoded_count, &decoded_format,
                  &decoded_length, &shader_ids_offset, &binary_offset,
                  &required_bytes),
              "glShaderBinary accepts exact unaligned variable payload");
        check(decoded_count == shader_count && decoded_format == binary_format &&
                  decoded_length == binary_length,
              "glShaderBinary decodes count, format and binary length");
        check(shader_ids_offset == shader_binary_header_bytes &&
                  binary_offset == shader_binary_header_bytes + sizeof(shader_ids),
              "glShaderBinary computes shader-ID and binary offsets");
        check(required_bytes == exact_bytes,
              "glShaderBinary computes the exact aggregate payload size");
        check(memcmp(unaligned + shader_ids_offset, shader_ids,
                  sizeof(shader_ids)) == 0 &&
                  memcmp(unaligned + binary_offset, binary_bytes,
                  sizeof(binary_bytes)) == 0,
              "glShaderBinary payload offsets preserve IDs and binary bytes");

        decoded_count = 7;
        decoded_format = 7;
        decoded_length = 7;
        shader_ids_offset = 7;
        binary_offset = 7;
        required_bytes = 7;
        check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                  exact_bytes - 1, &decoded_count, &decoded_format,
                  &decoded_length, &shader_ids_offset, &binary_offset,
                  &required_bytes),
              "glShaderBinary rejects a truncated binary payload");
        check(decoded_count == 0 && decoded_format == 0 &&
                  decoded_length == 0 && shader_ids_offset == 0 &&
                  binary_offset == 0 && required_bytes == 0,
              "glShaderBinary clears output fields after truncation");

        check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                  shader_binary_header_bytes - 1, &decoded_count,
                  &decoded_format, &decoded_length, &shader_ids_offset,
                  &binary_offset, &required_bytes),
              "glShaderBinary rejects a truncated fixed header");

        check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                  shader_binary_header_bytes + sizeof(shader_ids) - 1,
                  &decoded_count, &decoded_format, &decoded_length,
                  &shader_ids_offset, &binary_offset, &required_bytes),
              "glShaderBinary rejects a truncated shader-ID array");
        check(!express_gpu_gl_shader_binary_payload_layout(NULL,
                  exact_bytes, &decoded_count, &decoded_format,
                  &decoded_length, &shader_ids_offset, &binary_offset,
                  &required_bytes),
              "glShaderBinary rejects a null payload");

        {
            int32_t negative_count = -1;
            memcpy(unaligned, &negative_count, sizeof(negative_count));
            check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                      sizeof(unaligned_payload) - 1, &decoded_count,
                      &decoded_format, &decoded_length, &shader_ids_offset,
                      &binary_offset, &required_bytes),
                  "glShaderBinary rejects a negative shader count");
            memcpy(unaligned, &shader_count, sizeof(shader_count));
        }

        {
            int32_t negative_length = -1;
            memcpy(unaligned + sizeof(shader_count) + sizeof(binary_format),
                &negative_length, sizeof(negative_length));
            check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                      sizeof(unaligned_payload) - 1, &decoded_count,
                      &decoded_format, &decoded_length, &shader_ids_offset,
                      &binary_offset, &required_bytes),
                  "glShaderBinary rejects a negative binary length");
            memcpy(unaligned + sizeof(shader_count) + sizeof(binary_format),
                &binary_length, sizeof(binary_length));
        }

        check(express_gpu_gl_shader_binary_payload_layout(unaligned,
                  sizeof(unaligned_payload) - 1, &decoded_count,
                  &decoded_format, &decoded_length, &shader_ids_offset,
                  &binary_offset, &required_bytes) &&
                  required_bytes == exact_bytes,
              "glShaderBinary ignores unused descriptor tail bytes");

        {
            int32_t zero = 0;
            uint32_t zero_format = UINT32_C(0x8e21);
            memcpy(unaligned, &zero, sizeof(zero));
            memcpy(unaligned + sizeof(zero), &zero_format,
                sizeof(zero_format));
            memcpy(unaligned + sizeof(zero) + sizeof(zero_format),
                &zero, sizeof(zero));
            check(express_gpu_gl_shader_binary_payload_layout(unaligned,
                      shader_binary_header_bytes, &decoded_count,
                      &decoded_format, &decoded_length, &shader_ids_offset,
                      &binary_offset, &required_bytes) &&
                      decoded_count == 0 && decoded_length == 0 &&
                      shader_ids_offset == shader_binary_header_bytes &&
                      binary_offset == shader_binary_header_bytes &&
                      required_bytes == shader_binary_header_bytes,
                  "glShaderBinary accepts an empty zero-count payload");
        }

        check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                  exact_bytes, NULL, &decoded_format, &decoded_length,
                  &shader_ids_offset, &binary_offset, &required_bytes),
              "glShaderBinary rejects a missing decoded-field output");
#if SIZE_MAX == UINT32_MAX
        {
            int32_t maximum_count = INT32_MAX;
            int32_t count_before_binary_overflow =
                (int32_t)((SIZE_MAX - shader_binary_header_bytes) /
                    sizeof(uint32_t));
            int32_t short_binary_length = 4;

            memcpy(unaligned, &maximum_count, sizeof(maximum_count));
            check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                      SIZE_MAX, &decoded_count, &decoded_format,
                      &decoded_length, &shader_ids_offset, &binary_offset,
                      &required_bytes),
                  "glShaderBinary rejects shader-array multiplication overflow");

            memcpy(unaligned, &count_before_binary_overflow,
                sizeof(count_before_binary_overflow));
            memcpy(unaligned + sizeof(count_before_binary_overflow) +
                sizeof(binary_format), &short_binary_length,
                sizeof(short_binary_length));
            check(!express_gpu_gl_shader_binary_payload_layout(unaligned,
                      SIZE_MAX, &decoded_count, &decoded_format,
                      &decoded_length, &shader_ids_offset, &binary_offset,
                      &required_bytes),
                  "glShaderBinary rejects binary-size addition overflow");
        }
#endif
    }

    {
        size_t wait_sync_header_bytes = 99;
        uint64_t sync_handle = UINT64_C(0x1122334455667788);
        uint32_t flags = UINT32_C(0xa1b2c3d4);
        uint64_t timeout = UINT64_C(0x8877665544332211);
        unsigned char wait_sync_header[20] = {0};
        unsigned char wait_sync_header_with_tail[36] = {0};
        uint64_t decoded_handle = 0;
        uint32_t decoded_flags = 0;
        uint64_t decoded_timeout = 0;
        const size_t wait_sync_header_size =
            2 * sizeof(uint64_t) + sizeof(uint32_t);

        memcpy(wait_sync_header, &sync_handle, sizeof(sync_handle));
        memcpy(wait_sync_header + sizeof(sync_handle), &flags, sizeof(flags));
        memcpy(wait_sync_header + sizeof(sync_handle) + sizeof(flags),
            &timeout, sizeof(timeout));
        memcpy(wait_sync_header_with_tail, wait_sync_header,
            sizeof(wait_sync_header));
        check(wait_sync_header_size == sizeof(wait_sync_header),
              "glWaitSync wire header is exactly 20 bytes");
        check(express_gpu_gl_query_output_bytes(0, wait_sync_header_size,
                  sizeof(wait_sync_header), &wait_sync_header_bytes) &&
                  wait_sync_header_bytes == wait_sync_header_size,
              "glWaitSync accepts its exact 20-byte input header");
        check(!express_gpu_gl_query_output_bytes(0, wait_sync_header_size,
                  wait_sync_header_size - 1, &wait_sync_header_bytes) &&
                  wait_sync_header_bytes == 0,
              "glWaitSync rejects a truncated input header");
        check(express_gpu_gl_query_output_bytes(0, wait_sync_header_size,
                  wait_sync_header_size + 16, &wait_sync_header_bytes) &&
                  wait_sync_header_bytes == wait_sync_header_size,
              "glWaitSync bounded header extent excludes unused descriptor tail");

        check(express_gpu_gl_sync_wait_header_decode(wait_sync_header,
                  sizeof(wait_sync_header), &decoded_handle, &decoded_flags,
                  &decoded_timeout),
              "glWaitSync shared decoder accepts the complete header");
        check(decoded_handle == sync_handle,
              "glWaitSync decoder preserves the 64-bit sync handle");
        check(decoded_flags == flags,
              "glWaitSync decoder preserves the 32-bit flags field");
        check(decoded_timeout == timeout,
              "glWaitSync decoder preserves the 64-bit timeout field");

        decoded_handle = 1;
        decoded_flags = 1;
        decoded_timeout = 1;
        check(!express_gpu_gl_sync_wait_header_decode(wait_sync_header,
                  sizeof(wait_sync_header) - 1, &decoded_handle, &decoded_flags,
                  &decoded_timeout),
              "glWaitSync shared decoder rejects a truncated header");
        check(decoded_handle == 0 && decoded_flags == 0 && decoded_timeout == 0,
              "glWaitSync decoder clears outputs after a truncated header");
        check(express_gpu_gl_sync_wait_header_decode(wait_sync_header_with_tail,
                  sizeof(wait_sync_header_with_tail), &decoded_handle, &decoded_flags,
                  &decoded_timeout),
              "glWaitSync decoder accepts a descriptor with unused tail bytes");
        check(decoded_handle == sync_handle && decoded_flags == flags &&
                  decoded_timeout == timeout,
              "glWaitSync decoder reads only its fixed 20-byte prefix");
        check(!express_gpu_gl_sync_wait_header_decode(NULL,
                  sizeof(wait_sync_header), &decoded_handle, &decoded_flags,
                  &decoded_timeout),
              "glWaitSync decoder rejects a null payload");
        check(!express_gpu_gl_sync_wait_header_decode(wait_sync_header,
                  sizeof(wait_sync_header), NULL, &decoded_flags,
                  &decoded_timeout),
              "glWaitSync decoder rejects a missing output field");
        check(!express_gpu_gl_query_output_bytes(0, wait_sync_header_size,
                  wait_sync_header_size, NULL),
              "glWaitSync contract rejects a missing required-size output pointer");
    }

    {
        size_t begin_query_header_bytes = 99;
        const size_t begin_query_header_size = 2 * sizeof(uint32_t);

        check(express_gpu_gl_counted_array_bytes(1,
                  begin_query_header_size, begin_query_header_size,
                  &begin_query_header_bytes) &&
                  begin_query_header_bytes == begin_query_header_size,
              "glBeginQuery accepts its exact 8-byte target/id input header");
        check(!express_gpu_gl_counted_array_bytes(1,
                  begin_query_header_size, begin_query_header_size - 1,
                  &begin_query_header_bytes) &&
                  begin_query_header_bytes == 0,
              "glBeginQuery rejects a truncated input header");
        check(express_gpu_gl_counted_array_bytes(1,
                  begin_query_header_size, begin_query_header_size + 16,
                  &begin_query_header_bytes) &&
                  begin_query_header_bytes == begin_query_header_size,
              "glBeginQuery header extent excludes unused descriptor tail");
    }

    {
        size_t end_query_header_bytes = 99;
        const size_t end_query_header_size = sizeof(uint32_t);

        check(express_gpu_gl_counted_array_bytes(1,
                  end_query_header_size, end_query_header_size,
                  &end_query_header_bytes) &&
                  end_query_header_bytes == end_query_header_size,
              "glEndQuery accepts its exact 4-byte target input header");
        check(!express_gpu_gl_counted_array_bytes(1,
                  end_query_header_size, end_query_header_size - 1,
                  &end_query_header_bytes) &&
                  end_query_header_bytes == 0,
              "glEndQuery rejects a truncated input header");
        check(express_gpu_gl_counted_array_bytes(1,
                  end_query_header_size, end_query_header_size + 16,
                  &end_query_header_bytes) &&
                  end_query_header_bytes == end_query_header_size,
              "glEndQuery header extent excludes unused descriptor tail");
    }


    {
        size_t map_header_bytes = 99;
        const size_t map_header_size = sizeof(uint32_t) +
            2 * sizeof(int64_t) + sizeof(uint32_t);

        check(express_gpu_gl_counted_array_bytes(1, map_header_size,
                  map_header_size, &map_header_bytes) &&
                  map_header_bytes == map_header_size,
              "glMapBufferRange_read accepts its exact target/offset/length/access header");
        check(!express_gpu_gl_counted_array_bytes(1, map_header_size,
                  map_header_size - 1, &map_header_bytes) &&
                  map_header_bytes == 0,
              "glMapBufferRange_read rejects a truncated fixed header");
        check(express_gpu_gl_counted_array_bytes(1, map_header_size,
                  map_header_size + 16, &map_header_bytes) &&
                  map_header_bytes == map_header_size,
              "glMapBufferRange_read header extent excludes unused descriptor tail");
    }

    {
        size_t map_copy_bytes = 99;

        check(express_gpu_gl_signed_output_bytes(64, 64, &map_copy_bytes) &&
                  map_copy_bytes == 64,
              "glMapBufferRange_read accepts an exact read destination capacity");
        check(!express_gpu_gl_signed_output_bytes(64, 63, &map_copy_bytes) &&
                  map_copy_bytes == 0,
              "glMapBufferRange_read rejects a short read destination");
        check(!express_gpu_gl_signed_output_bytes(0, 64, &map_copy_bytes) &&
                  map_copy_bytes == 0,
              "glMapBufferRange_read rejects a zero-byte mapping");
        check(!express_gpu_gl_signed_output_bytes(-1, 64, &map_copy_bytes) &&
                  map_copy_bytes == 0,
              "glMapBufferRange_read rejects a negative mapping length");
        check(!express_gpu_gl_signed_output_bytes(64, 0, &map_copy_bytes) &&
                  map_copy_bytes == 0,
              "glMapBufferRange_read rejects a missing read destination capacity");
        check(!express_gpu_gl_signed_output_bytes(64, 64, NULL),
              "glMapBufferRange_read rejects a missing required-size output");
    }


    {
        size_t pipeline_header_bytes = 99;
        const size_t pipeline_header_size = sizeof(uint32_t);

        check(express_gpu_gl_counted_array_bytes(1, pipeline_header_size,
                  pipeline_header_size, &pipeline_header_bytes) &&
                  pipeline_header_bytes == pipeline_header_size,
              "glValidateProgramPipeline accepts its exact GLuint input header");
        check(!express_gpu_gl_counted_array_bytes(1, pipeline_header_size,
                  pipeline_header_size - 1, &pipeline_header_bytes) &&
                  pipeline_header_bytes == 0,
              "glValidateProgramPipeline rejects a truncated input header");
        check(express_gpu_gl_counted_array_bytes(1, pipeline_header_size,
                  pipeline_header_size + 16, &pipeline_header_bytes) &&
                  pipeline_header_bytes == pipeline_header_size,
              "glValidateProgramPipeline header extent excludes descriptor tail");
    }


    {
        size_t binding_divisor_header_bytes = 99;
        const size_t binding_divisor_header_size = 2 * sizeof(uint32_t);

        check(express_gpu_gl_counted_array_bytes(2, sizeof(uint32_t),
                  binding_divisor_header_size,
                  &binding_divisor_header_bytes) &&
                  binding_divisor_header_bytes == binding_divisor_header_size,
              "glVertexBindingDivisor accepts its exact two-GLuint header");
        check(!express_gpu_gl_counted_array_bytes(2, sizeof(uint32_t),
                  binding_divisor_header_size - 1,
                  &binding_divisor_header_bytes) &&
                  binding_divisor_header_bytes == 0,
              "glVertexBindingDivisor rejects a truncated two-GLuint header");
        check(express_gpu_gl_counted_array_bytes(2, sizeof(uint32_t),
                  binding_divisor_header_size + 16,
                  &binding_divisor_header_bytes) &&
                  binding_divisor_header_bytes == binding_divisor_header_size,
              "glVertexBindingDivisor header extent excludes descriptor tail");
    }


    {
        size_t draw_indirect_header_bytes = 99;
        const size_t draw_indirect_header_size =
            sizeof(uint32_t) + sizeof(int64_t);

        check(express_gpu_gl_counted_array_bytes(1,
                  draw_indirect_header_size, draw_indirect_header_size,
                  &draw_indirect_header_bytes) &&
                  draw_indirect_header_bytes == draw_indirect_header_size,
              "glDrawArraysIndirect_with_bound accepts its exact mode/offset header");
        check(!express_gpu_gl_counted_array_bytes(1,
                  draw_indirect_header_size, draw_indirect_header_size - 1,
                  &draw_indirect_header_bytes) &&
                  draw_indirect_header_bytes == 0,
              "glDrawArraysIndirect_with_bound rejects a truncated mode/offset header");
        check(express_gpu_gl_counted_array_bytes(1,
                  draw_indirect_header_size, draw_indirect_header_size + 16,
                  &draw_indirect_header_bytes) &&
                  draw_indirect_header_bytes == draw_indirect_header_size,
              "glDrawArraysIndirect_with_bound header extent excludes descriptor tail");
    }

    {
        size_t draw_arrays_indirect_payload_bytes = 99;
        const size_t draw_arrays_indirect_payload_size =
            sizeof(uint32_t) + 4U * sizeof(uint32_t);

        check(express_gpu_gl_counted_array_bytes(1,
                  draw_arrays_indirect_payload_size,
                  draw_arrays_indirect_payload_size,
                  &draw_arrays_indirect_payload_bytes) &&
                  draw_arrays_indirect_payload_bytes ==
                      draw_arrays_indirect_payload_size,
              "glDrawArraysIndirect_without_bound accepts mode plus full command payload");
        check(!express_gpu_gl_counted_array_bytes(1,
                  draw_arrays_indirect_payload_size,
                  draw_arrays_indirect_payload_size - 1,
                  &draw_arrays_indirect_payload_bytes) &&
                  draw_arrays_indirect_payload_bytes == 0,
              "glDrawArraysIndirect_without_bound rejects a truncated command payload");
        check(express_gpu_gl_counted_array_bytes(1,
                  draw_arrays_indirect_payload_size,
                  draw_arrays_indirect_payload_size + 16,
                  &draw_arrays_indirect_payload_bytes) &&
                  draw_arrays_indirect_payload_bytes ==
                      draw_arrays_indirect_payload_size,
              "glDrawArraysIndirect_without_bound extent excludes unused descriptor tail");
    }

    {
        size_t draw_elements_indirect_header_bytes = 99;
        const size_t draw_elements_indirect_header_size =
            2U * sizeof(uint32_t) + sizeof(int64_t);

        check(express_gpu_gl_counted_array_bytes(1,
                  draw_elements_indirect_header_size,
                  draw_elements_indirect_header_size,
                  &draw_elements_indirect_header_bytes) &&
                  draw_elements_indirect_header_bytes ==
                      draw_elements_indirect_header_size,
              "glDrawElementsIndirect_with_bound accepts exact mode/type/offset header");
        check(!express_gpu_gl_counted_array_bytes(1,
                  draw_elements_indirect_header_size,
                  draw_elements_indirect_header_size - 1,
                  &draw_elements_indirect_header_bytes) &&
                  draw_elements_indirect_header_bytes == 0,
              "glDrawElementsIndirect_with_bound rejects truncated mode/type/offset header");
        check(express_gpu_gl_counted_array_bytes(1,
                  draw_elements_indirect_header_size,
                  draw_elements_indirect_header_size + 16,
                  &draw_elements_indirect_header_bytes) &&
                  draw_elements_indirect_header_bytes ==
                      draw_elements_indirect_header_size,
              "glDrawElementsIndirect_with_bound extent excludes descriptor tail");
    }

    {
        size_t draw_elements_indirect_payload_bytes = 99;
        const size_t draw_elements_indirect_payload_size =
            2U * sizeof(uint32_t) + 4U * sizeof(uint32_t) +
            sizeof(int32_t);

        check(express_gpu_gl_counted_array_bytes(1,
                  draw_elements_indirect_payload_size,
                  draw_elements_indirect_payload_size,
                  &draw_elements_indirect_payload_bytes) &&
                  draw_elements_indirect_payload_bytes ==
                      draw_elements_indirect_payload_size,
              "glDrawElementsIndirect_without_bound accepts mode/type plus full command payload");
        check(!express_gpu_gl_counted_array_bytes(1,
                  draw_elements_indirect_payload_size,
                  draw_elements_indirect_payload_size - 1,
                  &draw_elements_indirect_payload_bytes) &&
                  draw_elements_indirect_payload_bytes == 0,
              "glDrawElementsIndirect_without_bound rejects a truncated command payload");
        check(express_gpu_gl_counted_array_bytes(1,
                  draw_elements_indirect_payload_size,
                  draw_elements_indirect_payload_size + 16,
                  &draw_elements_indirect_payload_bytes) &&
                  draw_elements_indirect_payload_bytes ==
                      draw_elements_indirect_payload_size,
              "glDrawElementsIndirect_without_bound extent excludes unused descriptor tail");
    }

    {
        const size_t program_binary_header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[32] = {0};
        uint8_t unaligned_payload[33] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t program = UINT32_C(0x11223344);
        uint32_t binary_format = UINT32_C(0x8e21);
        int32_t binary_length = 8;
        const uint8_t binary_bytes[8] =
            { 0x10, 0x21, 0x32, 0x43, 0x54, 0x65, 0x76, 0x87 };
        uint32_t decoded_program = 99;
        uint32_t decoded_format = 99;
        int32_t decoded_length = 99;
        size_t binary_offset = 99;
        size_t required_bytes = 99;
        size_t exact_bytes = program_binary_header_bytes + sizeof(binary_bytes);

        memcpy(payload, &program, sizeof(program));
        memcpy(payload + sizeof(program), &binary_format, sizeof(binary_format));
        memcpy(payload + sizeof(program) + sizeof(binary_format),
            &binary_length, sizeof(binary_length));
        memcpy(payload + program_binary_header_bytes, binary_bytes,
            sizeof(binary_bytes));
        memcpy(unaligned, payload, exact_bytes);

        check(express_gpu_gl_program_binary_payload_layout(unaligned,
                  exact_bytes, &decoded_program, &decoded_format,
                  &decoded_length, &binary_offset, &required_bytes),
              "glProgramBinary_special accepts an exact unaligned payload");
        check(decoded_program == program && decoded_format == binary_format &&
                  decoded_length == binary_length,
              "glProgramBinary_special decodes program, format and length");
        check(binary_offset == program_binary_header_bytes &&
                  required_bytes == exact_bytes,
              "glProgramBinary_special computes exact binary offset and payload size");
        check(memcmp(unaligned + binary_offset, binary_bytes,
                  sizeof(binary_bytes)) == 0,
              "glProgramBinary_special preserves the binary byte sequence");

        decoded_program = 9;
        decoded_format = 9;
        decoded_length = 9;
        binary_offset = 9;
        required_bytes = 9;
        check(!express_gpu_gl_program_binary_payload_layout(unaligned,
                  program_binary_header_bytes - 1, &decoded_program,
                  &decoded_format, &decoded_length, &binary_offset,
                  &required_bytes),
              "glProgramBinary_special rejects a truncated fixed header");
        check(decoded_program == 0 && decoded_format == 0 &&
                  decoded_length == 0 && binary_offset == 0 &&
                  required_bytes == 0,
              "glProgramBinary_special clears decoded outputs on failure");

        check(!express_gpu_gl_program_binary_payload_layout(unaligned,
                  exact_bytes - 1, &decoded_program, &decoded_format,
                  &decoded_length, &binary_offset, &required_bytes),
              "glProgramBinary_special rejects truncated binary bytes");

        check(express_gpu_gl_program_binary_payload_layout(unaligned,
                  exact_bytes + 4, &decoded_program, &decoded_format,
                  &decoded_length, &binary_offset, &required_bytes) &&
                  required_bytes == exact_bytes,
              "glProgramBinary_special ignores unused descriptor tail capacity");

        {
            int32_t negative_length = -1;
            memcpy(unaligned + sizeof(program) + sizeof(binary_format),
                &negative_length, sizeof(negative_length));
            check(!express_gpu_gl_program_binary_payload_layout(unaligned,
                      sizeof(unaligned_payload) - 1, &decoded_program,
                      &decoded_format, &decoded_length, &binary_offset,
                      &required_bytes),
                  "glProgramBinary_special rejects a negative binary length");
            memcpy(unaligned + sizeof(program) + sizeof(binary_format),
                &binary_length, sizeof(binary_length));
        }

        {
            int32_t zero = 0;
            memcpy(unaligned + sizeof(program) + sizeof(binary_format),
                &zero, sizeof(zero));
            check(express_gpu_gl_program_binary_payload_layout(unaligned,
                      program_binary_header_bytes, &decoded_program,
                      &decoded_format, &decoded_length, &binary_offset,
                      &required_bytes) && decoded_length == 0 &&
                      binary_offset == program_binary_header_bytes &&
                      required_bytes == program_binary_header_bytes,
                  "glProgramBinary_special accepts a zero-length binary");
        }

        check(!express_gpu_gl_program_binary_payload_layout(NULL,
                  exact_bytes, &decoded_program, &decoded_format,
                  &decoded_length, &binary_offset, &required_bytes),
              "glProgramBinary_special rejects a null payload");
        check(!express_gpu_gl_program_binary_payload_layout(unaligned,
                  exact_bytes, NULL, &decoded_format, &decoded_length,
                  &binary_offset, &required_bytes),
              "glProgramBinary_special rejects a missing output pointer");
    }

    {
        const size_t draw_buffers_header_bytes = sizeof(int32_t);
        uint8_t payload[20] = {0};
        uint8_t unaligned_payload[21] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        int32_t count = 3;
        const uint32_t buffer_values[3] = {
            UINT32_C(0x00000405), UINT32_C(0x00000406),
            UINT32_C(0x00000407)
        };
        int32_t decoded_count = -1;
        size_t buffers_offset = 99;
        size_t required_bytes = 99;
        size_t exact_bytes = draw_buffers_header_bytes + sizeof(buffer_values);

        memcpy(payload, &count, sizeof(count));
        memcpy(payload + draw_buffers_header_bytes, buffer_values,
            sizeof(buffer_values));
        memcpy(unaligned, payload, exact_bytes);

        check(express_gpu_gl_draw_buffers_payload_layout(unaligned,
                  exact_bytes, &decoded_count, &buffers_offset,
                  &required_bytes),
              "glDrawBuffers accepts an exact unaligned counted payload");
        check(decoded_count == count,
              "glDrawBuffers decodes the signed buffer count");
        check(buffers_offset == draw_buffers_header_bytes &&
                  required_bytes == exact_bytes,
              "glDrawBuffers computes the array offset and exact payload extent");
        check(memcmp(unaligned + buffers_offset, buffer_values,
                  sizeof(buffer_values)) == 0,
              "glDrawBuffers preserves the ordered GLenum array bytes");

        decoded_count = 9;
        buffers_offset = 9;
        required_bytes = 9;
        check(!express_gpu_gl_draw_buffers_payload_layout(unaligned,
                  draw_buffers_header_bytes - 1, &decoded_count,
                  &buffers_offset, &required_bytes),
              "glDrawBuffers rejects a truncated count header");
        check(decoded_count == 0 && buffers_offset == 0 && required_bytes == 0,
              "glDrawBuffers clears outputs after a truncated header");

        check(!express_gpu_gl_draw_buffers_payload_layout(unaligned,
                  exact_bytes - 1, &decoded_count, &buffers_offset,
                  &required_bytes),
              "glDrawBuffers rejects a truncated GLenum array");

        {
            int32_t negative_count = -1;
            memcpy(unaligned, &negative_count, sizeof(negative_count));
            check(!express_gpu_gl_draw_buffers_payload_layout(unaligned,
                      sizeof(unaligned_payload) - 1, &decoded_count,
                      &buffers_offset, &required_bytes),
                  "glDrawBuffers rejects a negative buffer count");
            memcpy(unaligned, &count, sizeof(count));
        }

        check(express_gpu_gl_draw_buffers_payload_layout(unaligned,
                  exact_bytes + 4, &decoded_count, &buffers_offset,
                  &required_bytes) && required_bytes == exact_bytes,
              "glDrawBuffers ignores unused descriptor tail capacity");

        {
            int32_t zero = 0;
            memcpy(unaligned, &zero, sizeof(zero));
            check(express_gpu_gl_draw_buffers_payload_layout(unaligned,
                      draw_buffers_header_bytes, &decoded_count,
                      &buffers_offset, &required_bytes) &&
                      decoded_count == 0 &&
                      buffers_offset == draw_buffers_header_bytes &&
                      required_bytes == draw_buffers_header_bytes,
                  "glDrawBuffers accepts an empty zero-count payload");
        }

        check(!express_gpu_gl_draw_buffers_payload_layout(NULL,
                  exact_bytes, &decoded_count, &buffers_offset,
                  &required_bytes),
              "glDrawBuffers rejects a null payload");
        check(!express_gpu_gl_draw_buffers_payload_layout(unaligned,
                  exact_bytes, NULL, &buffers_offset, &required_bytes),
              "glDrawBuffers rejects a missing decoded-count output");
        check(!express_gpu_gl_draw_buffers_payload_layout(unaligned,
                  exact_bytes, &decoded_count, NULL, &required_bytes),
              "glDrawBuffers rejects a missing array-offset output");
        check(!express_gpu_gl_draw_buffers_payload_layout(unaligned,
                  exact_bytes, &decoded_count, &buffers_offset, NULL),
              "glDrawBuffers rejects a missing required-size output");
#if SIZE_MAX == UINT32_MAX
        {
            int32_t maximum_count = INT32_MAX;
            memcpy(unaligned, &maximum_count, sizeof(maximum_count));
            check(!express_gpu_gl_draw_buffers_payload_layout(unaligned,
                      SIZE_MAX, &decoded_count, &buffers_offset,
                      &required_bytes),
                  "glDrawBuffers rejects count-to-byte overflow on 32-bit size_t");
        }
#endif
    }

    {
        uint8_t payload[28] = {0};
        uint8_t unaligned_payload[29] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        int32_t first = -17;
        int32_t count = 23;
        uint32_t decoded_mode = 99;
        int32_t decoded_first = 99;
        int32_t decoded_count = 99;
        const size_t header_bytes =
            sizeof(mode) + sizeof(first) + sizeof(count);

        memcpy(payload, &mode, sizeof(mode));
        memcpy(payload + sizeof(mode), &first, sizeof(first));
        memcpy(payload + sizeof(mode) + sizeof(first), &count, sizeof(count));
        memcpy(unaligned, payload, header_bytes);

        check(express_gpu_gl_draw_arrays_header_decode(unaligned,
                  header_bytes, &decoded_mode, &decoded_first, &decoded_count),
              "glDrawArrays accepts an exact unaligned fixed header");
        check(decoded_mode == mode && decoded_first == first &&
                  decoded_count == count,
              "glDrawArrays preserves mode, signed first and signed count values");

        check(express_gpu_gl_draw_arrays_header_decode(unaligned,
                  header_bytes + 4, &decoded_mode, &decoded_first,
                  &decoded_count),
              "glDrawArrays ignores unused descriptor tail capacity");

        decoded_mode = 9;
        decoded_first = 9;
        decoded_count = 9;
        check(!express_gpu_gl_draw_arrays_header_decode(unaligned,
                  header_bytes - 1, &decoded_mode, &decoded_first,
                  &decoded_count),
              "glDrawArrays rejects a truncated fixed header");
        check(decoded_mode == 0 && decoded_first == 0 && decoded_count == 0,
              "glDrawArrays clears decoded fields after truncation");

        check(!express_gpu_gl_draw_arrays_header_decode(NULL, header_bytes,
                  &decoded_mode, &decoded_first, &decoded_count),
              "glDrawArrays rejects a null payload");
        check(!express_gpu_gl_draw_arrays_header_decode(unaligned,
                  header_bytes, NULL, &decoded_first, &decoded_count),
              "glDrawArrays rejects a missing mode output");
        check(!express_gpu_gl_draw_arrays_header_decode(unaligned,
                  header_bytes, &decoded_mode, NULL, &decoded_count),
              "glDrawArrays rejects a missing first output");
        check(!express_gpu_gl_draw_arrays_header_decode(unaligned,
                  header_bytes, &decoded_mode, &decoded_first, NULL),
              "glDrawArrays rejects a missing count output");
    }

    {
        uint8_t payload[24] = {0};
        uint8_t unaligned_payload[25] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        int32_t first = -5;
        int32_t count = 31;
        int32_t instance_count = -2;
        uint32_t decoded_mode = 99;
        int32_t decoded_first = 99;
        int32_t decoded_count = 99;
        int32_t decoded_instances = 99;
        const size_t header_bytes = sizeof(mode) + sizeof(first) +
            sizeof(count) + sizeof(instance_count);

        memcpy(payload, &mode, sizeof(mode));
        memcpy(payload + sizeof(mode), &first, sizeof(first));
        memcpy(payload + sizeof(mode) + sizeof(first), &count, sizeof(count));
        memcpy(payload + sizeof(mode) + sizeof(first) + sizeof(count),
            &instance_count, sizeof(instance_count));
        memcpy(unaligned, payload, header_bytes);

        check(express_gpu_gl_draw_arrays_instanced_header_decode(unaligned,
                  header_bytes, &decoded_mode, &decoded_first,
                  &decoded_count, &decoded_instances),
              "glDrawArraysInstanced accepts an exact unaligned fixed header");
        check(decoded_mode == mode && decoded_first == first &&
                  decoded_count == count && decoded_instances == instance_count,
              "glDrawArraysInstanced preserves every field including signed values");

        check(express_gpu_gl_draw_arrays_instanced_header_decode(unaligned,
                  header_bytes + 4, &decoded_mode, &decoded_first,
                  &decoded_count, &decoded_instances),
              "glDrawArraysInstanced ignores unused descriptor tail capacity");

        decoded_mode = 9;
        decoded_first = 9;
        decoded_count = 9;
        decoded_instances = 9;
        check(!express_gpu_gl_draw_arrays_instanced_header_decode(unaligned,
                  header_bytes - 1, &decoded_mode, &decoded_first,
                  &decoded_count, &decoded_instances),
              "glDrawArraysInstanced rejects a truncated fixed header");
        check(decoded_mode == 0 && decoded_first == 0 &&
                  decoded_count == 0 && decoded_instances == 0,
              "glDrawArraysInstanced clears decoded fields after truncation");

        check(!express_gpu_gl_draw_arrays_instanced_header_decode(NULL,
                  header_bytes, &decoded_mode, &decoded_first,
                  &decoded_count, &decoded_instances),
              "glDrawArraysInstanced rejects a null payload");
        check(!express_gpu_gl_draw_arrays_instanced_header_decode(unaligned,
                  header_bytes, &decoded_mode, &decoded_first,
                  &decoded_count, NULL),
              "glDrawArraysInstanced rejects a missing instance-count output");
    }

    {
        uint8_t payload[28] = {0};
        uint8_t unaligned_payload[29] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        int32_t count = -23;
        uint32_t type = UINT32_C(0x00001405);
        int64_t indices = INT64_C(0x0102030405060708);
        int32_t instance_count = -7;
        uint32_t decoded_mode = 99;
        int32_t decoded_count = 99;
        uint32_t decoded_type = 99;
        int64_t decoded_indices = 99;
        int32_t decoded_instances = 99;
        const size_t header_bytes = 3 * sizeof(uint32_t) +
            sizeof(int64_t) + sizeof(int32_t);
        size_t offset = 0;

        memcpy(payload + offset, &mode, sizeof(mode));
        offset += sizeof(mode);
        memcpy(payload + offset, &count, sizeof(count));
        offset += sizeof(count);
        memcpy(payload + offset, &type, sizeof(type));
        offset += sizeof(type);
        memcpy(payload + offset, &indices, sizeof(indices));
        offset += sizeof(indices);
        memcpy(payload + offset, &instance_count, sizeof(instance_count));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices, &decoded_instances),
              "bound glDrawElementsInstanced accepts an exact unaligned header");
        check(decoded_mode == mode && decoded_count == count &&
                  decoded_type == type && decoded_indices == indices &&
                  decoded_instances == instance_count,
              "bound glDrawElementsInstanced preserves all fields and signed values");

        check(express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices, &decoded_instances),
              "bound glDrawElementsInstanced ignores unused descriptor tail capacity");

        decoded_mode = 9;
        decoded_count = 9;
        decoded_type = 9;
        decoded_indices = 9;
        decoded_instances = 9;
        check(!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices, &decoded_instances),
              "bound glDrawElementsInstanced rejects a truncated fixed header");
        check(decoded_mode == 0 && decoded_count == 0 && decoded_type == 0 &&
                  decoded_indices == 0 && decoded_instances == 0,
              "bound glDrawElementsInstanced clears outputs after truncation");

        check(!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  NULL, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices, &decoded_instances),
              "bound glDrawElementsInstanced rejects a null payload");
        check(!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_count,
                  &decoded_type, &decoded_indices, &decoded_instances),
              "bound glDrawElementsInstanced rejects a missing mode output");
        check(!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, NULL,
                  &decoded_type, &decoded_indices, &decoded_instances),
              "bound glDrawElementsInstanced rejects a missing count output");
        check(!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  NULL, &decoded_indices, &decoded_instances),
              "bound glDrawElementsInstanced rejects a missing type output");
        check(!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, NULL, &decoded_instances),
              "bound glDrawElementsInstanced rejects a missing index output");
        check(!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices, NULL),
              "bound glDrawElementsInstanced rejects a missing instance-count output");
    }

    {
        uint8_t payload[24] = {0};
        uint8_t unaligned_payload[25] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        int32_t count = -23;
        uint32_t type = UINT32_C(0x00001405);
        int64_t indices = INT64_C(0x0102030405060708);
        uint32_t decoded_mode = 99;
        int32_t decoded_count = 99;
        uint32_t decoded_type = 99;
        int64_t decoded_indices = 99;
        const size_t header_bytes = 3 * sizeof(uint32_t) + sizeof(int64_t);
        size_t offset = 0;

        memcpy(payload + offset, &mode, sizeof(mode));
        offset += sizeof(mode);
        memcpy(payload + offset, &count, sizeof(count));
        offset += sizeof(count);
        memcpy(payload + offset, &type, sizeof(type));
        offset += sizeof(type);
        memcpy(payload + offset, &indices, sizeof(indices));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_draw_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices),
              "bound glDrawElements accepts an exact unaligned header");
        check(decoded_mode == mode && decoded_count == count &&
                  decoded_type == type && decoded_indices == indices,
              "bound glDrawElements preserves signed count and 64-bit index offset");

        check(express_gpu_gl_draw_elements_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices),
              "bound glDrawElements ignores unused descriptor tail capacity");

        decoded_mode = 9;
        decoded_count = 9;
        decoded_type = 9;
        decoded_indices = 9;
        check(!express_gpu_gl_draw_elements_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices),
              "bound glDrawElements rejects a truncated fixed header");
        check(decoded_mode == 0 && decoded_count == 0 &&
                  decoded_type == 0 && decoded_indices == 0,
              "bound glDrawElements clears outputs after truncation");

        check(!express_gpu_gl_draw_elements_bound_header_decode(
                  NULL, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_indices),
              "bound glDrawElements rejects a null payload");
        check(!express_gpu_gl_draw_elements_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_count,
                  &decoded_type, &decoded_indices),
              "bound glDrawElements rejects a missing mode output");
        check(!express_gpu_gl_draw_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, NULL,
                  &decoded_type, &decoded_indices),
              "bound glDrawElements rejects a missing count output");
        check(!express_gpu_gl_draw_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  NULL, &decoded_indices),
              "bound glDrawElements rejects a missing type output");
        check(!express_gpu_gl_draw_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, NULL),
              "bound glDrawElements rejects a missing index output");
    }

    {
        uint8_t payload[20] = {0};
        uint8_t unaligned_payload[21] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        int32_t count = -29;
        uint32_t type = UINT32_C(0x00001405);
        int32_t instance_count = -11;
        uint32_t decoded_mode = 99;
        int32_t decoded_count = 99;
        uint32_t decoded_type = 99;
        int32_t decoded_instances = 99;
        const size_t header_bytes = 3 * sizeof(uint32_t) + sizeof(int32_t);
        size_t offset = 0;

        memcpy(payload + offset, &mode, sizeof(mode));
        offset += sizeof(mode);
        memcpy(payload + offset, &count, sizeof(count));
        offset += sizeof(count);
        memcpy(payload + offset, &type, sizeof(type));
        offset += sizeof(type);
        memcpy(payload + offset, &instance_count, sizeof(instance_count));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_instances),
              "unbound glDrawElementsInstanced accepts an exact unaligned header");
        check(decoded_mode == mode && decoded_count == count &&
                  decoded_type == type && decoded_instances == instance_count,
              "unbound glDrawElementsInstanced preserves fields and signed values");

        check(express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_instances),
              "unbound glDrawElementsInstanced ignores descriptor tail capacity");

        decoded_mode = 9;
        decoded_count = 9;
        decoded_type = 9;
        decoded_instances = 9;
        check(!express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_instances),
              "unbound glDrawElementsInstanced rejects truncated fixed headers");
        check(decoded_mode == 0 && decoded_count == 0 &&
                  decoded_type == 0 && decoded_instances == 0,
              "unbound glDrawElementsInstanced clears outputs after truncation");

        check(!express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  NULL, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, &decoded_instances),
              "unbound glDrawElementsInstanced rejects null payloads");
        check(!express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_count,
                  &decoded_type, &decoded_instances),
              "unbound glDrawElementsInstanced rejects missing mode output");
        check(!express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, NULL,
                  &decoded_type, &decoded_instances),
              "unbound glDrawElementsInstanced rejects missing count output");
        check(!express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  NULL, &decoded_instances),
              "unbound glDrawElementsInstanced rejects missing type output");
        check(!express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type, NULL),
              "unbound glDrawElementsInstanced rejects missing instance output");
    }


    {
        uint8_t payload[16] = {0};
        uint8_t unaligned_payload[17] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        int32_t count = -29;
        uint32_t type = UINT32_C(0x00001405);
        uint32_t decoded_mode = 99;
        int32_t decoded_count = 99;
        uint32_t decoded_type = 99;
        const size_t header_bytes = 3 * sizeof(uint32_t);

        memcpy(payload, &mode, sizeof(mode));
        memcpy(payload + sizeof(mode), &count, sizeof(count));
        memcpy(payload + sizeof(mode) + sizeof(count), &type, sizeof(type));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_draw_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type),
              "unbound glDrawElements accepts an exact unaligned fixed header");
        check(decoded_mode == mode && decoded_count == count &&
                  decoded_type == type,
              "unbound glDrawElements preserves mode, signed count and type");

        check(express_gpu_gl_draw_elements_without_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_mode, &decoded_count,
                  &decoded_type),
              "unbound glDrawElements ignores unused descriptor tail capacity");

        decoded_mode = 9;
        decoded_count = 9;
        decoded_type = 9;
        check(!express_gpu_gl_draw_elements_without_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_mode, &decoded_count,
                  &decoded_type),
              "unbound glDrawElements rejects a truncated fixed header");
        check(decoded_mode == 0 && decoded_count == 0 && decoded_type == 0,
              "unbound glDrawElements clears decoded outputs after truncation");

        check(!express_gpu_gl_draw_elements_without_bound_header_decode(
                  NULL, header_bytes, &decoded_mode, &decoded_count,
                  &decoded_type),
              "unbound glDrawElements rejects a null payload");
        check(!express_gpu_gl_draw_elements_without_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_count, &decoded_type),
              "unbound glDrawElements rejects a missing mode output");
        check(!express_gpu_gl_draw_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, NULL, &decoded_type),
              "unbound glDrawElements rejects a missing count output");
        check(!express_gpu_gl_draw_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_count, NULL),
              "unbound glDrawElements rejects a missing type output");
    }


    {
        uint8_t payload[24] = {0};
        uint8_t unaligned_payload[25] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        uint32_t start = UINT32_C(0x01020304);
        uint32_t end = UINT32_C(0xA0B0C0D0);
        int32_t count = -37;
        uint32_t type = UINT32_C(0x00001405);
        uint32_t decoded_mode = 99;
        uint32_t decoded_start = 99;
        uint32_t decoded_end = 99;
        int32_t decoded_count = 99;
        uint32_t decoded_type = 99;
        const size_t header_bytes = 4 * sizeof(uint32_t) + sizeof(int32_t);
        size_t offset = 0;

        memcpy(payload + offset, &mode, sizeof(mode));
        offset += sizeof(mode);
        memcpy(payload + offset, &start, sizeof(start));
        offset += sizeof(start);
        memcpy(payload + offset, &end, sizeof(end));
        offset += sizeof(end);
        memcpy(payload + offset, &count, sizeof(count));
        offset += sizeof(count);
        memcpy(payload + offset, &type, sizeof(type));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type),
              "unbound glDrawRangeElements accepts an exact unaligned header");
        check(decoded_mode == mode && decoded_start == start &&
                  decoded_end == end && decoded_count == count &&
                  decoded_type == type,
              "unbound glDrawRangeElements preserves ordered fields and signed count");

        check(express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type),
              "unbound glDrawRangeElements ignores descriptor tail capacity");

        decoded_mode = 9;
        decoded_start = 9;
        decoded_end = 9;
        decoded_count = 9;
        decoded_type = 9;
        check(!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type),
              "unbound glDrawRangeElements rejects a truncated fixed header");
        check(decoded_mode == 0 && decoded_start == 0 && decoded_end == 0 &&
                  decoded_count == 0 && decoded_type == 0,
              "unbound glDrawRangeElements clears all outputs after truncation");

        check(!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  NULL, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type),
              "unbound glDrawRangeElements rejects a null payload");
        check(!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_start, &decoded_end,
                  &decoded_count, &decoded_type),
              "unbound glDrawRangeElements rejects a missing mode output");
        check(!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, NULL, &decoded_end,
                  &decoded_count, &decoded_type),
              "unbound glDrawRangeElements rejects a missing start output");
        check(!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start, NULL,
                  &decoded_count, &decoded_type),
              "unbound glDrawRangeElements rejects a missing end output");
        check(!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, NULL, &decoded_type),
              "unbound glDrawRangeElements rejects a missing count output");
        check(!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, NULL),
              "unbound glDrawRangeElements rejects a missing type output");
    }


    {
        uint8_t payload[32] = {0};
        uint8_t unaligned_payload[33] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t mode = UINT32_C(0x00000004);
        uint32_t start = UINT32_C(0x01020304);
        uint32_t end = UINT32_C(0xA0B0C0D0);
        int32_t count = -41;
        uint32_t type = UINT32_C(0x00001405);
        int64_t indices = INT64_C(0x0102030405060708);
        uint32_t decoded_mode = 99;
        uint32_t decoded_start = 99;
        uint32_t decoded_end = 99;
        int32_t decoded_count = 99;
        uint32_t decoded_type = 99;
        int64_t decoded_indices = 99;
        const size_t header_bytes = 5 * sizeof(uint32_t) + sizeof(int64_t);
        size_t offset = 0;

        memcpy(payload + offset, &mode, sizeof(mode));
        offset += sizeof(mode);
        memcpy(payload + offset, &start, sizeof(start));
        offset += sizeof(start);
        memcpy(payload + offset, &end, sizeof(end));
        offset += sizeof(end);
        memcpy(payload + offset, &count, sizeof(count));
        offset += sizeof(count);
        memcpy(payload + offset, &type, sizeof(type));
        offset += sizeof(type);
        memcpy(payload + offset, &indices, sizeof(indices));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type,
                  &decoded_indices),
              "bound glDrawRangeElements accepts an exact unaligned 28-byte header");
        check(decoded_mode == mode && decoded_start == start &&
                  decoded_end == end && decoded_count == count &&
                  decoded_type == type && decoded_indices == indices,
              "bound glDrawRangeElements preserves ordered fields, signed count and full 64-bit offset");

        check(express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type,
                  &decoded_indices),
              "bound glDrawRangeElements ignores unused descriptor tail capacity");

        decoded_mode = 9;
        decoded_start = 9;
        decoded_end = 9;
        decoded_count = 9;
        decoded_type = 9;
        decoded_indices = 9;
        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type,
                  &decoded_indices),
              "bound glDrawRangeElements rejects a truncated fixed header");
        check(decoded_mode == 0 && decoded_start == 0 && decoded_end == 0 &&
                  decoded_count == 0 && decoded_type == 0 &&
                  decoded_indices == 0,
              "bound glDrawRangeElements clears all outputs after truncation");

        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  NULL, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type,
                  &decoded_indices),
              "bound glDrawRangeElements rejects a null payload");
        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_start, &decoded_end,
                  &decoded_count, &decoded_type, &decoded_indices),
              "bound glDrawRangeElements rejects a missing mode output");
        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, NULL, &decoded_end,
                  &decoded_count, &decoded_type, &decoded_indices),
              "bound glDrawRangeElements rejects a missing start output");
        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start, NULL,
                  &decoded_count, &decoded_type, &decoded_indices),
              "bound glDrawRangeElements rejects a missing end output");
        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, NULL, &decoded_type, &decoded_indices),
              "bound glDrawRangeElements rejects a missing count output");
        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, NULL, &decoded_indices),
              "bound glDrawRangeElements rejects a missing type output");
        check(!express_gpu_gl_draw_range_elements_bound_header_decode(
                  unaligned, header_bytes, &decoded_mode, &decoded_start,
                  &decoded_end, &decoded_count, &decoded_type, NULL),
              "bound glDrawRangeElements rejects a missing indices output");
    }


    {
        uint8_t payload[32] = {0};
        uint8_t unaligned_payload[33] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t index = UINT32_C(0xA1B2C3D4);
        int32_t size = -3;
        uint32_t type = UINT32_C(0x1406);
        uint8_t normalized = UINT8_C(1);
        int32_t stride = -29;
        int64_t pointer = INT64_C(0x12345678ABCDEF01);
        uint32_t decoded_index = 99;
        int32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        uint8_t decoded_normalized = 99;
        int32_t decoded_stride = 99;
        int64_t decoded_pointer = 99;
        const size_t header_bytes = 3 * sizeof(uint32_t) + sizeof(uint32_t) +
            sizeof(int32_t) + sizeof(int64_t);
        size_t offset = 0;

        memcpy(payload + offset, &index, sizeof(index));
        offset += sizeof(index);
        memcpy(payload + offset, &size, sizeof(size));
        offset += sizeof(size);
        memcpy(payload + offset, &type, sizeof(type));
        offset += sizeof(type);
        memcpy(payload + offset, &normalized, sizeof(normalized));
        payload[offset + 1] = UINT8_C(0xA5);
        payload[offset + 2] = UINT8_C(0xB6);
        payload[offset + 3] = UINT8_C(0xC7);
        offset += sizeof(uint32_t);
        memcpy(payload + offset, &stride, sizeof(stride));
        offset += sizeof(stride);
        memcpy(payload + offset, &pointer, sizeof(pointer));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_pointer),
              "bound glVertexAttribPointer accepts an exact unaligned header");
        check(decoded_index == index && decoded_size == size &&
                  decoded_type == type && decoded_normalized == normalized &&
                  decoded_stride == stride && decoded_pointer == pointer,
              "bound glVertexAttribPointer preserves fields, signed values and full 64-bit pointer");
        
        check(express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_pointer),
              "bound glVertexAttribPointer ignores descriptor tail capacity");

        decoded_index = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_normalized = 9;
        decoded_stride = 9;
        decoded_pointer = 9;
        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_pointer),
              "bound glVertexAttribPointer rejects a truncated fixed header");
        check(decoded_index == 0 && decoded_size == 0 && decoded_type == 0 &&
                  decoded_normalized == 0 && decoded_stride == 0 &&
                  decoded_pointer == 0,
              "bound glVertexAttribPointer clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  NULL, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_pointer),
              "bound glVertexAttribPointer rejects a null payload");
        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_normalized, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribPointer rejects a missing index output");
        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, NULL, &decoded_type,
                  &decoded_normalized, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribPointer rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size, NULL,
                  &decoded_normalized, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribPointer rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, NULL, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribPointer rejects a missing normalized output");
        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, NULL, &decoded_pointer),
              "bound glVertexAttribPointer rejects a missing stride output");
        check(!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride, NULL),
              "bound glVertexAttribPointer rejects a missing pointer output");
    }

    {
        uint8_t payload[36] = {0};
        uint8_t unaligned_payload[37] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t index = UINT32_C(0xA1B2C3D4);
        uint32_t size = UINT32_C(0xF1234567);
        uint32_t type = UINT32_C(0x1406);
        uint8_t normalized = UINT8_C(1);
        int32_t stride = -29;
        uint32_t index_father = UINT32_C(0x10293847);
        int64_t offset_value = INT64_C(0x12345678ABCDEF01);
        uint32_t decoded_index = 99;
        uint32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        uint8_t decoded_normalized = 99;
        int32_t decoded_stride = 99;
        uint32_t decoded_index_father = 99;
        int64_t decoded_offset = 99;
        const size_t header_bytes = 6 * sizeof(uint32_t) + sizeof(int64_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &index, sizeof(index));
        cursor += sizeof(index);
        memcpy(payload + cursor, &size, sizeof(size));
        cursor += sizeof(size);
        memcpy(payload + cursor, &type, sizeof(type));
        cursor += sizeof(type);
        memcpy(payload + cursor, &normalized, sizeof(normalized));
        payload[cursor + 1] = UINT8_C(0xA5);
        payload[cursor + 2] = UINT8_C(0xB6);
        payload[cursor + 3] = UINT8_C(0xC7);
        cursor += sizeof(uint32_t);
        memcpy(payload + cursor, &stride, sizeof(stride));
        cursor += sizeof(stride);
        memcpy(payload + cursor, &index_father, sizeof(index_father));
        cursor += sizeof(index_father);
        memcpy(payload + cursor, &offset_value, sizeof(offset_value));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_index_father, &decoded_offset),
              "glVertexAttribPointer offset accepts an exact unaligned header");
        check(decoded_index == index && decoded_size == size &&
                  decoded_type == type && decoded_normalized == normalized &&
                  decoded_stride == stride &&
                  decoded_index_father == index_father &&
                  decoded_offset == offset_value,
              "glVertexAttribPointer offset preserves unsigned size, signed stride, parent index and full 64-bit offset");

        check(express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes + 4, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_index_father, &decoded_offset),
              "glVertexAttribPointer offset ignores unused descriptor tail capacity");

        decoded_index = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_normalized = 9;
        decoded_stride = 9;
        decoded_index_father = 9;
        decoded_offset = 9;
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes - 1, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_index_father, &decoded_offset),
              "glVertexAttribPointer offset rejects a truncated fixed header");
        check(decoded_index == 0 && decoded_size == 0 && decoded_type == 0 &&
                  decoded_normalized == 0 && decoded_stride == 0 &&
                  decoded_index_father == 0 && decoded_offset == 0,
              "glVertexAttribPointer offset clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  NULL, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_index_father, &decoded_offset),
              "glVertexAttribPointer offset rejects a null payload");
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_normalized, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribPointer offset rejects a missing index output");
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, NULL, &decoded_type,
                  &decoded_normalized, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribPointer offset rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size, NULL,
                  &decoded_normalized, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribPointer offset rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, NULL, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribPointer offset rejects a missing normalized output");
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, NULL,
                  &decoded_index_father, &decoded_offset),
              "glVertexAttribPointer offset rejects a missing stride output");
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride, NULL,
                  &decoded_offset),
              "glVertexAttribPointer offset rejects a missing parent-buffer output");
        check(!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_index_father, NULL),
              "glVertexAttribPointer offset rejects a missing offset output");
    }

    {
        uint8_t payload[28] = {0};
        uint8_t unaligned_payload[29] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t index = UINT32_C(0xA1B2C3D4);
        int32_t size = -7;
        uint32_t type = UINT32_C(0x1404);
        int32_t stride = -37;
        int64_t pointer = INT64_C(0x12345678ABCDEF01);
        uint32_t decoded_index = 99;
        int32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        int32_t decoded_stride = 99;
        int64_t decoded_pointer = 99;
        const size_t header_bytes = 4 * sizeof(uint32_t) + sizeof(int64_t);
        size_t offset = 0;

        memcpy(payload + offset, &index, sizeof(index));
        offset += sizeof(index);
        memcpy(payload + offset, &size, sizeof(size));
        offset += sizeof(size);
        memcpy(payload + offset, &type, sizeof(type));
        offset += sizeof(type);
        memcpy(payload + offset, &stride, sizeof(stride));
        offset += sizeof(stride);
        memcpy(payload + offset, &pointer, sizeof(pointer));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribIPointer accepts an exact unaligned header");
        check(decoded_index == index && decoded_size == size &&
                  decoded_type == type && decoded_stride == stride &&
                  decoded_pointer == pointer,
              "bound glVertexAttribIPointer preserves ordered fields, signed values and full 64-bit pointer");

        check(express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribIPointer ignores unused descriptor tail capacity");

        decoded_index = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_stride = 9;
        decoded_pointer = 9;
        check(!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribIPointer rejects a truncated fixed header");
        check(decoded_index == 0 && decoded_size == 0 && decoded_type == 0 &&
                  decoded_stride == 0 && decoded_pointer == 0,
              "bound glVertexAttribIPointer clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  NULL, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_pointer),
              "bound glVertexAttribIPointer rejects a null payload");
        check(!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_stride, &decoded_pointer),
              "bound glVertexAttribIPointer rejects a missing index output");
        check(!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, NULL, &decoded_type,
                  &decoded_stride, &decoded_pointer),
              "bound glVertexAttribIPointer rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size, NULL,
                  &decoded_stride, &decoded_pointer),
              "bound glVertexAttribIPointer rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, NULL, &decoded_pointer),
              "bound glVertexAttribIPointer rejects a missing stride output");
        check(!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, NULL),
              "bound glVertexAttribIPointer rejects a missing pointer output");
    }

    {
        uint8_t payload[32] = {0};
        uint8_t unaligned_payload[33] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t index = UINT32_C(0xA1B2C3D4);
        int32_t size = -5;
        uint32_t type = UINT32_C(0x1404);
        int32_t stride = -41;
        uint32_t index_father = UINT32_C(0x10293847);
        int64_t offset_value = INT64_C(0x12345678ABCDEF01);
        uint32_t decoded_index = 99;
        int32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        int32_t decoded_stride = 99;
        uint32_t decoded_index_father = 99;
        int64_t decoded_offset = 99;
        const size_t header_bytes = 5 * sizeof(uint32_t) + sizeof(int64_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &index, sizeof(index));
        cursor += sizeof(index);
        memcpy(payload + cursor, &size, sizeof(size));
        cursor += sizeof(size);
        memcpy(payload + cursor, &type, sizeof(type));
        cursor += sizeof(type);
        memcpy(payload + cursor, &stride, sizeof(stride));
        cursor += sizeof(stride);
        memcpy(payload + cursor, &index_father, sizeof(index_father));
        cursor += sizeof(index_father);
        memcpy(payload + cursor, &offset_value, sizeof(offset_value));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribIPointer offset accepts an exact unaligned header");
        check(decoded_index == index && decoded_size == size &&
                  decoded_type == type && decoded_stride == stride &&
                  decoded_index_father == index_father &&
                  decoded_offset == offset_value,
              "glVertexAttribIPointer offset preserves ordered fields, signed values, parent index and full 64-bit offset");

        check(express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes + 4, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribIPointer offset ignores unused descriptor tail capacity");

        decoded_index = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_stride = 9;
        decoded_index_father = 9;
        decoded_offset = 9;
        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes - 1, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribIPointer offset rejects a truncated fixed header");
        check(decoded_index == 0 && decoded_size == 0 && decoded_type == 0 &&
                  decoded_stride == 0 && decoded_index_father == 0 &&
                  decoded_offset == 0,
              "glVertexAttribIPointer offset clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  NULL, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_index_father,
                  &decoded_offset),
              "glVertexAttribIPointer offset rejects a null payload");
        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_stride, &decoded_index_father, &decoded_offset),
              "glVertexAttribIPointer offset rejects a missing index output");
        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, NULL, &decoded_type,
                  &decoded_stride, &decoded_index_father, &decoded_offset),
              "glVertexAttribIPointer offset rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size, NULL,
                  &decoded_stride, &decoded_index_father, &decoded_offset),
              "glVertexAttribIPointer offset rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, NULL, &decoded_index_father, &decoded_offset),
              "glVertexAttribIPointer offset rejects a missing stride output");
        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, NULL, &decoded_offset),
              "glVertexAttribIPointer offset rejects a missing parent-buffer output");
        check(!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_index_father, NULL),
              "glVertexAttribIPointer offset rejects a missing offset output");
    }

    {
        uint8_t payload[32] = {0};
        uint8_t unaligned_payload[33] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t index = UINT32_C(0xA1B2C3D4);
        int32_t size = -4;
        uint32_t type = UINT32_C(0x1406);
        uint8_t normalized = UINT8_C(1);
        int32_t stride = -36;
        uint32_t data_offset = UINT32_C(0xF1234567);
        uint32_t data_length = UINT32_C(0x89ABCDEF);
        uint32_t decoded_index = 99;
        int32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        uint8_t decoded_normalized = 99;
        int32_t decoded_stride = 99;
        uint32_t decoded_offset = 99;
        uint32_t decoded_length = 99;
        const size_t header_bytes = 7 * sizeof(uint32_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &index, sizeof(index));
        cursor += sizeof(index);
        memcpy(payload + cursor, &size, sizeof(size));
        cursor += sizeof(size);
        memcpy(payload + cursor, &type, sizeof(type));
        cursor += sizeof(type);
        memcpy(payload + cursor, &normalized, sizeof(normalized));
        payload[cursor + 1] = UINT8_C(0xA5);
        payload[cursor + 2] = UINT8_C(0xB6);
        payload[cursor + 3] = UINT8_C(0xC7);
        cursor += sizeof(uint32_t);
        memcpy(payload + cursor, &stride, sizeof(stride));
        cursor += sizeof(stride);
        memcpy(payload + cursor, &data_offset, sizeof(data_offset));
        cursor += sizeof(data_offset);
        memcpy(payload + cursor, &data_length, sizeof(data_length));
        memcpy(unaligned, payload, header_bytes + 4);

        check(express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_offset, &decoded_length),
              "unbound glVertexAttribPointer accepts an exact unaligned header");
        check(decoded_index == index && decoded_size == size &&
                  decoded_type == type && decoded_normalized == normalized &&
                  decoded_stride == stride && decoded_offset == data_offset &&
                  decoded_length == data_length,
              "unbound glVertexAttribPointer preserves ordered fields, signed values and unsigned data range");

        check(express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_offset, &decoded_length),
              "unbound glVertexAttribPointer ignores unused descriptor tail capacity");

        decoded_index = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_normalized = 9;
        decoded_stride = 9;
        decoded_offset = 9;
        decoded_length = 9;
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_offset, &decoded_length),
              "unbound glVertexAttribPointer rejects a truncated fixed header");
        check(decoded_index == 0 && decoded_size == 0 && decoded_type == 0 &&
                  decoded_normalized == 0 && decoded_stride == 0 &&
                  decoded_offset == 0 && decoded_length == 0,
              "unbound glVertexAttribPointer clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  NULL, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_offset, &decoded_length),
              "unbound glVertexAttribPointer rejects a null header");
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_normalized, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribPointer rejects a missing index output");
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, NULL, &decoded_type,
                  &decoded_normalized, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribPointer rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size, NULL,
                  &decoded_normalized, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribPointer rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, NULL, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribPointer rejects a missing normalized output");
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, NULL, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribPointer rejects a missing stride output");
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride, NULL,
                  &decoded_length),
              "unbound glVertexAttribPointer rejects a missing data-offset output");
        check(!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_stride,
                  &decoded_offset, NULL),
              "unbound glVertexAttribPointer rejects a missing data-length output");
    }


    {
        uint8_t payload[24] = {0};
        uint8_t unaligned_payload[25] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t index = UINT32_C(0xA1B2C3D4);
        int32_t size = -9;
        uint32_t type = UINT32_C(0x1404);
        int32_t stride = -43;
        uint32_t data_offset = UINT32_C(0xF1234567);
        uint32_t data_length = UINT32_C(0x89ABCDEF);
        uint32_t decoded_index = 99;
        int32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        int32_t decoded_stride = 99;
        uint32_t decoded_offset = 99;
        uint32_t decoded_length = 99;
        const size_t header_bytes = 6 * sizeof(uint32_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &index, sizeof(index));
        cursor += sizeof(index);
        memcpy(payload + cursor, &size, sizeof(size));
        cursor += sizeof(size);
        memcpy(payload + cursor, &type, sizeof(type));
        cursor += sizeof(type);
        memcpy(payload + cursor, &stride, sizeof(stride));
        cursor += sizeof(stride);
        memcpy(payload + cursor, &data_offset, sizeof(data_offset));
        cursor += sizeof(data_offset);
        memcpy(payload + cursor, &data_length, sizeof(data_length));
        payload[24] = UINT8_C(0xD1);
        payload[25] = UINT8_C(0xD2);
        payload[26] = UINT8_C(0xD3);
        payload[27] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribIPointer accepts an exact unaligned header");
        check(decoded_index == index && decoded_size == size &&
                  decoded_type == type && decoded_stride == stride &&
                  decoded_offset == data_offset && decoded_length == data_length,
              "unbound glVertexAttribIPointer preserves ordered fields, signed values and unsigned data range");

        check(express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes + 4, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribIPointer ignores unused descriptor tail capacity");

        decoded_index = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_stride = 9;
        decoded_offset = 9;
        decoded_length = 9;
        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes - 1, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribIPointer rejects a truncated fixed header");
        check(decoded_index == 0 && decoded_size == 0 && decoded_type == 0 &&
                  decoded_stride == 0 && decoded_offset == 0 &&
                  decoded_length == 0,
              "unbound glVertexAttribIPointer clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  NULL, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_offset,
                  &decoded_length),
              "unbound glVertexAttribIPointer rejects a null header");
        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_stride, &decoded_offset, &decoded_length),
              "unbound glVertexAttribIPointer rejects a missing index output");
        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, NULL, &decoded_type,
                  &decoded_stride, &decoded_offset, &decoded_length),
              "unbound glVertexAttribIPointer rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size, NULL,
                  &decoded_stride, &decoded_offset, &decoded_length),
              "unbound glVertexAttribIPointer rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, NULL, &decoded_offset, &decoded_length),
              "unbound glVertexAttribIPointer rejects a missing stride output");
        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, NULL, &decoded_length),
              "unbound glVertexAttribIPointer rejects a missing data-offset output");
        check(!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                  unaligned, header_bytes, &decoded_index, &decoded_size,
                  &decoded_type, &decoded_stride, &decoded_offset, NULL),
              "unbound glVertexAttribIPointer rejects a missing data-length output");
    }



    {
        uint8_t payload[21] = {0};
        uint8_t unaligned_payload[22] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t attribindex = UINT32_C(0xA1B2C3D4);
        int32_t size = -5;
        uint32_t type = UINT32_C(0x1406);
        uint8_t normalized = UINT8_C(1);
        uint32_t relativeoffset = UINT32_C(0x89ABCDEF);
        uint32_t decoded_attribindex = 99;
        int32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        uint8_t decoded_normalized = 99;
        uint32_t decoded_relativeoffset = 99;
        const size_t header_bytes = 3 * sizeof(uint32_t) +
            sizeof(uint8_t) + sizeof(uint32_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &attribindex, sizeof(attribindex));
        cursor += sizeof(attribindex);
        memcpy(payload + cursor, &size, sizeof(size));
        cursor += sizeof(size);
        memcpy(payload + cursor, &type, sizeof(type));
        cursor += sizeof(type);
        memcpy(payload + cursor, &normalized, sizeof(normalized));
        cursor += sizeof(normalized);
        memcpy(payload + cursor, &relativeoffset, sizeof(relativeoffset));
        payload[17] = UINT8_C(0xD1);
        payload[18] = UINT8_C(0xD2);
        payload[19] = UINT8_C(0xD3);
        payload[20] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_relativeoffset),
              "glVertexAttribFormat accepts its exact unaligned packed header");
        check(decoded_attribindex == attribindex && decoded_size == size &&
                  decoded_type == type && decoded_normalized == normalized &&
                  decoded_relativeoffset == relativeoffset,
              "glVertexAttribFormat preserves signed size, normalized byte and unaligned relative offset");

        check(express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes + 4, &decoded_attribindex,
                  &decoded_size, &decoded_type, &decoded_normalized,
                  &decoded_relativeoffset),
              "glVertexAttribFormat ignores unused descriptor tail capacity");

        decoded_attribindex = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_normalized = 9;
        decoded_relativeoffset = 9;
        check(!express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes - 1, &decoded_attribindex,
                  &decoded_size, &decoded_type, &decoded_normalized,
                  &decoded_relativeoffset),
              "glVertexAttribFormat rejects a truncated packed header");
        check(decoded_attribindex == 0 && decoded_size == 0 &&
                  decoded_type == 0 && decoded_normalized == 0 &&
                  decoded_relativeoffset == 0,
              "glVertexAttribFormat clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_format_header_decode(
                  NULL, header_bytes, &decoded_attribindex, &decoded_size,
                  &decoded_type, &decoded_normalized, &decoded_relativeoffset),
              "glVertexAttribFormat rejects a null payload");
        check(!express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_normalized, &decoded_relativeoffset),
              "glVertexAttribFormat rejects a missing attribute-index output");
        check(!express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, NULL,
                  &decoded_type, &decoded_normalized, &decoded_relativeoffset),
              "glVertexAttribFormat rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, &decoded_size,
                  NULL, &decoded_normalized, &decoded_relativeoffset),
              "glVertexAttribFormat rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, &decoded_size,
                  &decoded_type, NULL, &decoded_relativeoffset),
              "glVertexAttribFormat rejects a missing normalized output");
        check(!express_gpu_gl_vertex_attrib_format_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, &decoded_size,
                  &decoded_type, &decoded_normalized, NULL),
              "glVertexAttribFormat rejects a missing relative-offset output");
    }

    {
        uint8_t payload[20] = {0};
        uint8_t unaligned_payload[21] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        uint32_t attribindex = UINT32_C(0x10293847);
        int32_t size = -3;
        uint32_t type = UINT32_C(0x1404);
        uint32_t relativeoffset = UINT32_C(0xF1E2D3C4);
        uint32_t decoded_attribindex = 99;
        int32_t decoded_size = 99;
        uint32_t decoded_type = 99;
        uint32_t decoded_relativeoffset = 99;
        const size_t header_bytes = 4 * sizeof(uint32_t);
        size_t cursor = 0;

        memcpy(payload + cursor, &attribindex, sizeof(attribindex));
        cursor += sizeof(attribindex);
        memcpy(payload + cursor, &size, sizeof(size));
        cursor += sizeof(size);
        memcpy(payload + cursor, &type, sizeof(type));
        cursor += sizeof(type);
        memcpy(payload + cursor, &relativeoffset, sizeof(relativeoffset));
        payload[16] = UINT8_C(0xE1);
        payload[17] = UINT8_C(0xE2);
        payload[18] = UINT8_C(0xE3);
        payload[19] = UINT8_C(0xE4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_vertex_attrib_iformat_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, &decoded_size,
                  &decoded_type, &decoded_relativeoffset),
              "glVertexAttribIFormat accepts an exact unaligned header");
        check(decoded_attribindex == attribindex && decoded_size == size &&
                  decoded_type == type && decoded_relativeoffset == relativeoffset,
              "glVertexAttribIFormat preserves field order, signed size and relative offset");

        check(express_gpu_gl_vertex_attrib_iformat_header_decode(
                  unaligned, header_bytes + 4, &decoded_attribindex,
                  &decoded_size, &decoded_type, &decoded_relativeoffset),
              "glVertexAttribIFormat ignores unused descriptor tail capacity");

        decoded_attribindex = 9;
        decoded_size = 9;
        decoded_type = 9;
        decoded_relativeoffset = 9;
        check(!express_gpu_gl_vertex_attrib_iformat_header_decode(
                  unaligned, header_bytes - 1, &decoded_attribindex,
                  &decoded_size, &decoded_type, &decoded_relativeoffset),
              "glVertexAttribIFormat rejects a truncated fixed header");
        check(decoded_attribindex == 0 && decoded_size == 0 &&
                  decoded_type == 0 && decoded_relativeoffset == 0,
              "glVertexAttribIFormat clears all outputs after truncation");

        check(!express_gpu_gl_vertex_attrib_iformat_header_decode(
                  NULL, header_bytes, &decoded_attribindex, &decoded_size,
                  &decoded_type, &decoded_relativeoffset),
              "glVertexAttribIFormat rejects a null payload");
        check(!express_gpu_gl_vertex_attrib_iformat_header_decode(
                  unaligned, header_bytes, NULL, &decoded_size, &decoded_type,
                  &decoded_relativeoffset),
              "glVertexAttribIFormat rejects a missing attribute-index output");
        check(!express_gpu_gl_vertex_attrib_iformat_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, NULL,
                  &decoded_type, &decoded_relativeoffset),
              "glVertexAttribIFormat rejects a missing size output");
        check(!express_gpu_gl_vertex_attrib_iformat_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, &decoded_size,
                  NULL, &decoded_relativeoffset),
              "glVertexAttribIFormat rejects a missing type output");
        check(!express_gpu_gl_vertex_attrib_iformat_header_decode(
                  unaligned, header_bytes, &decoded_attribindex, &decoded_size,
                  &decoded_type, NULL),
              "glVertexAttribIFormat rejects a missing relative-offset output");
    }


    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_payload[17] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8A8B8C8D);
        const uint32_t expected_index = UINT32_C(0x10203040);
        const uint32_t expected_buffer = UINT32_C(0xFEDCBA98);
        uint32_t decoded_target = 99;
        uint32_t decoded_index = 99;
        uint32_t decoded_buffer = 99;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_index,
            sizeof(expected_index));
        memcpy(payload + sizeof(expected_target) + sizeof(expected_index),
            &expected_buffer, sizeof(expected_buffer));
        payload[12] = 0xA1;
        payload[13] = 0xB2;
        payload[14] = 0xC3;
        payload[15] = 0xD4;
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_target, &decoded_index, &decoded_buffer),
              "glBindBufferBase accepts exact unaligned 12-byte input");
        check(decoded_target == expected_target &&
                  decoded_index == expected_index &&
                  decoded_buffer == expected_buffer,
              "glBindBufferBase preserves target/index/buffer field order");

        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_target, &decoded_index,
                  &decoded_buffer),
              "glBindBufferBase ignores descriptor tail capacity");

        decoded_target = 99;
        decoded_index = 99;
        decoded_buffer = 99;
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_index,
                  &decoded_buffer),
              "glBindBufferBase rejects a truncated fixed header");
        check(decoded_target == 0 && decoded_index == 0 && decoded_buffer == 0,
              "glBindBufferBase clears outputs after truncation");

        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_target, &decoded_index, &decoded_buffer),
              "glBindBufferBase rejects a null payload");
        check(!express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  NULL, &decoded_index, &decoded_buffer),
              "glBindBufferBase rejects a missing target output");
        check(!express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_target, NULL, &decoded_buffer),
              "glBindBufferBase rejects a missing index output");
        check(!express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_target, &decoded_index, NULL),
              "glBindBufferBase rejects a missing buffer output");
    }


    {
        const size_t header_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x0DE1);
        const uint32_t expected_texture = UINT32_C(0x89ABCDEF);
        uint32_t decoded_target = 99;
        uint32_t decoded_texture = 99;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_texture,
            sizeof(expected_texture));
        payload[8] = UINT8_C(0xA1);
        payload[9] = UINT8_C(0xB2);
        payload[10] = UINT8_C(0xC3);
        payload[11] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_bind_texture_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_texture),
              "glBindTexture accepts exact unaligned 8-byte input");
        check(decoded_target == expected_target &&
                  decoded_texture == expected_texture,
              "glBindTexture preserves target/texture field order");

        check(express_gpu_gl_bind_texture_header_decode(unaligned,
                  sizeof(payload), &decoded_target, &decoded_texture),
              "glBindTexture ignores descriptor tail capacity");

        decoded_target = 99;
        decoded_texture = 99;
        check(!express_gpu_gl_bind_texture_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_texture),
              "glBindTexture rejects a truncated fixed header");
        check(decoded_target == 0 && decoded_texture == 0,
              "glBindTexture clears outputs after truncation");

        check(!express_gpu_gl_bind_texture_header_decode(NULL, header_bytes,
                  &decoded_target, &decoded_texture),
              "glBindTexture rejects a null payload");
        check(!express_gpu_gl_bind_texture_header_decode(unaligned,
                  header_bytes, NULL, &decoded_texture),
              "glBindTexture rejects a missing target output");
        check(!express_gpu_gl_bind_texture_header_decode(unaligned,
                  header_bytes, &decoded_target, NULL),
              "glBindTexture rejects a missing texture output");
    }


    {
        const size_t header_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8D41);
        const uint32_t expected_renderbuffer = UINT32_C(0xCDEF0123);
        uint32_t decoded_target = 99;
        uint32_t decoded_renderbuffer = 99;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_renderbuffer,
            sizeof(expected_renderbuffer));
        payload[8] = UINT8_C(0xA5);
        payload[9] = UINT8_C(0xB6);
        payload[10] = UINT8_C(0xC7);
        payload[11] = UINT8_C(0xD8);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_bind_renderbuffer_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_renderbuffer),
              "glBindRenderbuffer accepts exact unaligned 8-byte input");
        check(decoded_target == expected_target &&
                  decoded_renderbuffer == expected_renderbuffer,
              "glBindRenderbuffer preserves target/renderbuffer field order");

        check(express_gpu_gl_bind_renderbuffer_header_decode(unaligned,
                  sizeof(payload), &decoded_target, &decoded_renderbuffer),
              "glBindRenderbuffer ignores descriptor tail capacity");

        decoded_target = 99;
        decoded_renderbuffer = 99;
        check(!express_gpu_gl_bind_renderbuffer_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_renderbuffer),
              "glBindRenderbuffer rejects a truncated fixed header");
        check(decoded_target == 0 && decoded_renderbuffer == 0,
              "glBindRenderbuffer clears outputs after truncation");

        check(!express_gpu_gl_bind_renderbuffer_header_decode(NULL,
                  header_bytes, &decoded_target, &decoded_renderbuffer),
              "glBindRenderbuffer rejects a null payload");
        check(!express_gpu_gl_bind_renderbuffer_header_decode(unaligned,
                  header_bytes, NULL, &decoded_renderbuffer),
              "glBindRenderbuffer rejects a missing target output");
        check(!express_gpu_gl_bind_renderbuffer_header_decode(unaligned,
                  header_bytes, &decoded_target, NULL),
              "glBindRenderbuffer rejects a missing renderbuffer output");
    }

    {
        const size_t header_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_unit = UINT32_C(0x00000007);
        const uint32_t expected_sampler = UINT32_C(0xD1E2F304);
        uint32_t decoded_unit = 99;
        uint32_t decoded_sampler = 99;

        memcpy(payload, &expected_unit, sizeof(expected_unit));
        memcpy(payload + sizeof(expected_unit), &expected_sampler,
            sizeof(expected_sampler));
        payload[8] = UINT8_C(0xA5);
        payload[9] = UINT8_C(0xB6);
        payload[10] = UINT8_C(0xC7);
        payload[11] = UINT8_C(0xD8);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_bind_sampler_header_decode(unaligned,
                  header_bytes, &decoded_unit, &decoded_sampler),
              "glBindSampler accepts exact unaligned 8-byte input");
        check(decoded_unit == expected_unit &&
                  decoded_sampler == expected_sampler,
              "glBindSampler preserves unit/sampler field order");

        check(express_gpu_gl_bind_sampler_header_decode(unaligned,
                  sizeof(payload), &decoded_unit, &decoded_sampler),
              "glBindSampler ignores unused descriptor tail capacity");

        decoded_unit = 99;
        decoded_sampler = 99;
        check(!express_gpu_gl_bind_sampler_header_decode(unaligned,
                  header_bytes - 1, &decoded_unit, &decoded_sampler),
              "glBindSampler rejects a truncated fixed header");
        check(decoded_unit == 0 && decoded_sampler == 0,
              "glBindSampler clears outputs after truncation");

        check(!express_gpu_gl_bind_sampler_header_decode(NULL, header_bytes,
                  &decoded_unit, &decoded_sampler),
              "glBindSampler rejects a null payload");
        check(!express_gpu_gl_bind_sampler_header_decode(unaligned,
                  header_bytes, NULL, &decoded_sampler),
              "glBindSampler rejects a missing unit output");
        check(!express_gpu_gl_bind_sampler_header_decode(unaligned,
                  header_bytes, &decoded_unit, NULL),
              "glBindSampler rejects a missing sampler output");
    }

    {
        const size_t header_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8D40);
        const uint32_t expected_framebuffer = UINT32_C(0xE2F30415);
        uint32_t decoded_target = 99;
        uint32_t decoded_framebuffer = 99;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_framebuffer,
            sizeof(expected_framebuffer));
        payload[8] = UINT8_C(0xA5);
        payload[9] = UINT8_C(0xB6);
        payload[10] = UINT8_C(0xC7);
        payload[11] = UINT8_C(0xD8);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_bind_framebuffer_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_framebuffer),
              "glBindFramebuffer accepts exact unaligned 8-byte input");
        check(decoded_target == expected_target &&
                  decoded_framebuffer == expected_framebuffer,
              "glBindFramebuffer preserves target/framebuffer field order");

        check(express_gpu_gl_bind_framebuffer_header_decode(unaligned,
                  sizeof(payload), &decoded_target, &decoded_framebuffer),
              "glBindFramebuffer ignores unused descriptor tail capacity");

        decoded_target = 99;
        decoded_framebuffer = 99;
        check(!express_gpu_gl_bind_framebuffer_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_framebuffer),
              "glBindFramebuffer rejects a truncated fixed header");
        check(decoded_target == 0 && decoded_framebuffer == 0,
              "glBindFramebuffer clears outputs after truncation");

        check(!express_gpu_gl_bind_framebuffer_header_decode(NULL, header_bytes,
                  &decoded_target, &decoded_framebuffer),
              "glBindFramebuffer rejects a null payload");
        check(!express_gpu_gl_bind_framebuffer_header_decode(unaligned,
                  header_bytes, NULL, &decoded_framebuffer),
              "glBindFramebuffer rejects a missing target output");
        check(!express_gpu_gl_bind_framebuffer_header_decode(unaligned,
                  header_bytes, &decoded_target, NULL),
              "glBindFramebuffer rejects a missing framebuffer output");
    }


    {
        uint8_t payload[24] = {0};
        uint8_t unaligned_payload[25] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_program = UINT32_C(0xF1234567);
        const uint32_t expected_index = UINT32_C(0x89ABCDEF);
        const char valid_name[] = "a_position";
        uint32_t decoded_program = 0;
        uint32_t decoded_index = 0;

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_index,
            sizeof(expected_index));
        memcpy(payload + 8, valid_name, sizeof(valid_name));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(unaligned, 8,
                  &decoded_program, &decoded_index),
              "glBindAttribLocation accepts an unaligned fixed header");
        check(decoded_program == expected_program &&
                  decoded_index == expected_index,
              "glBindAttribLocation preserves program/index field order");
        check(memchr(unaligned + 8, '\0', sizeof(valid_name)) != NULL,
              "glBindAttribLocation finds the name terminator within bounds");
        check(memchr(unaligned + 8, '\0', sizeof(valid_name) - 1) == NULL,
              "glBindAttribLocation does not accept a truncated name");
        check(!express_gpu_gl_two_uint_header_decode(unaligned, 7,
                  &decoded_program, &decoded_index),
              "glBindAttribLocation rejects a truncated fixed header");
        check(!express_gpu_gl_two_uint_header_decode(NULL, 8,
                  &decoded_program, &decoded_index),
              "glBindAttribLocation rejects null fixed-header input");
        check(!express_gpu_gl_two_uint_header_decode(unaligned, 8,
                  NULL, &decoded_index),
              "glBindAttribLocation rejects a missing program output");
        check(!express_gpu_gl_two_uint_header_decode(unaligned, 8,
                  &decoded_program, NULL),
              "glBindAttribLocation rejects a missing index output");
    }



    /* glMemoryBarrier reuses the bounded single-GLuint decoder for GLbitfield. */
    {
        uint8_t payload[8] = {0};
        uint8_t unaligned_payload[9] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_barriers = UINT32_C(0xA5C3F00F);
        uint32_t decoded_barriers = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_barriers, sizeof(expected_barriers));
        payload[4] = UINT8_C(0xA1);
        payload[5] = UINT8_C(0xB2);
        payload[6] = UINT8_C(0xC3);
        payload[7] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(uint32_t), &decoded_barriers),
              "glMemoryBarrier accepts its exact unaligned GLbitfield header");
        check(decoded_barriers == expected_barriers,
              "glMemoryBarrier preserves the full barrier bitfield");
        check(express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_barriers),
              "glMemoryBarrier ignores unused descriptor tail capacity");

        decoded_barriers = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(uint32_t) - 1, &decoded_barriers),
              "glMemoryBarrier rejects a truncated GLbitfield header");
        check(decoded_barriers == 0,
              "glMemoryBarrier clears its decoded bitfield after truncation");
        check(!express_gpu_gl_uint_header_decode(NULL, sizeof(uint32_t),
                  &decoded_barriers),
              "glMemoryBarrier rejects a null payload");
        check(!express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(uint32_t), NULL),
              "glMemoryBarrier rejects a missing decoded output");
    }

    /* glMemoryBarrierByRegion uses the same fixed 4-byte GLbitfield contract. */
    {
        uint8_t payload[8] = {0};
        uint8_t unaligned_payload[9] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_barriers = UINT32_C(0x6D2B91E7);
        uint32_t decoded_barriers = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_barriers, sizeof(expected_barriers));
        payload[4] = UINT8_C(0x91);
        payload[5] = UINT8_C(0x82);
        payload[6] = UINT8_C(0x73);
        payload[7] = UINT8_C(0x64);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(uint32_t), &decoded_barriers),
              "glMemoryBarrierByRegion accepts its exact unaligned GLbitfield header");
        check(decoded_barriers == expected_barriers,
              "glMemoryBarrierByRegion preserves the full barrier bitfield");
        check(express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_barriers),
              "glMemoryBarrierByRegion ignores unused descriptor tail capacity");

        decoded_barriers = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(uint32_t) - 1, &decoded_barriers),
              "glMemoryBarrierByRegion rejects a truncated GLbitfield header");
        check(decoded_barriers == 0,
              "glMemoryBarrierByRegion clears its decoded bitfield after truncation");
        check(!express_gpu_gl_uint_header_decode(NULL, sizeof(uint32_t),
                  &decoded_barriers),
              "glMemoryBarrierByRegion rejects a null payload");
        check(!express_gpu_gl_uint_header_decode(unaligned,
                  sizeof(uint32_t), NULL),
              "glMemoryBarrierByRegion rejects a missing decoded output");
    }

    /* glFramebufferParameteri carries two enums and one signed GLint. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[16] = {0};
        uint8_t unaligned_payload[17] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8D40);
        const uint32_t expected_pname = UINT32_C(0x9310);
        const int32_t expected_param = -123456789;
        uint32_t expected_param_bits = 0;
        uint32_t decoded_target = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_pname = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_param_bits = UINT32_C(0xFFFFFFFF);
        int32_t decoded_param = 0;

        memcpy(&expected_param_bits, &expected_param,
            sizeof(expected_param_bits));
        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_param_bits,
            sizeof(expected_param_bits));
        payload[12] = UINT8_C(0xA1);
        payload[13] = UINT8_C(0xB2);
        payload[14] = UINT8_C(0xC3);
        payload[15] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_pname,
                  &decoded_param_bits),
              "glFramebufferParameteri accepts exact unaligned 12-byte input");
        memcpy(&decoded_param, &decoded_param_bits, sizeof(decoded_param));
        check(decoded_target == expected_target &&
                  decoded_pname == expected_pname &&
                  decoded_param == expected_param,
              "glFramebufferParameteri preserves field order and signed GLint bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_target, &decoded_pname,
                  &decoded_param_bits),
              "glFramebufferParameteri ignores descriptor tail capacity");

        decoded_target = UINT32_C(0xFFFFFFFF);
        decoded_pname = UINT32_C(0xFFFFFFFF);
        decoded_param_bits = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_target, &decoded_pname,
                  &decoded_param_bits),
              "glFramebufferParameteri rejects a truncated 12-byte header");
        check(decoded_target == 0 && decoded_pname == 0 &&
                  decoded_param_bits == 0,
              "glFramebufferParameteri clears outputs after truncation");
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_target, &decoded_pname, &decoded_param_bits),
              "glFramebufferParameteri rejects a null payload");
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, NULL, &decoded_pname, &decoded_param_bits),
              "glFramebufferParameteri rejects a missing target output");
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, &decoded_target, NULL, &decoded_param_bits),
              "glFramebufferParameteri rejects a missing pname output");
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes, &decoded_target, &decoded_pname, NULL),
              "glFramebufferParameteri rejects a missing param output");
    }

    /* glSampleMaski uses an exact GLuint maskNumber + GLbitfield mask header. */
    {
        const size_t header_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[12] = {0};
        uint8_t unaligned_payload[13] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_mask_number = UINT32_C(1);
        const uint32_t expected_mask = UINT32_C(0xA5C3F00F);
        uint32_t decoded_mask_number = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_mask = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_mask_number, sizeof(expected_mask_number));
        memcpy(payload + sizeof(expected_mask_number), &expected_mask,
            sizeof(expected_mask));
        payload[8] = UINT8_C(0xA1);
        payload[9] = UINT8_C(0xB2);
        payload[10] = UINT8_C(0xC3);
        payload[11] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(unaligned, header_bytes,
                  &decoded_mask_number, &decoded_mask),
              "glSampleMaski accepts its exact unaligned 8-byte header");
        check(decoded_mask_number == expected_mask_number &&
                  decoded_mask == expected_mask,
              "glSampleMaski preserves maskNumber/mask field order and full mask bits");
        check(express_gpu_gl_two_uint_header_decode(unaligned,
                  sizeof(payload), &decoded_mask_number, &decoded_mask),
              "glSampleMaski ignores descriptor tail capacity");

        decoded_mask_number = UINT32_C(0xFFFFFFFF);
        decoded_mask = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_mask_number, &decoded_mask),
              "glSampleMaski rejects a truncated 8-byte header");
        check(decoded_mask_number == 0 && decoded_mask == 0,
              "glSampleMaski clears both decoded outputs after truncation");
        check(!express_gpu_gl_two_uint_header_decode(NULL, header_bytes,
                  &decoded_mask_number, &decoded_mask),
              "glSampleMaski rejects a null payload");
        check(!express_gpu_gl_two_uint_header_decode(unaligned, header_bytes,
                  NULL, &decoded_mask),
              "glSampleMaski rejects a missing maskNumber output");
        check(!express_gpu_gl_two_uint_header_decode(unaligned, header_bytes,
                  &decoded_mask_number, NULL),
              "glSampleMaski rejects a missing mask output");
    }

    /* glTexStorage2DMultisample is a packed 21-byte mixed-type input record. */
    {
        const size_t header_bytes = 5 * sizeof(uint32_t) + sizeof(uint8_t);
        uint8_t payload[25] = {0};
        uint8_t unaligned_payload[26] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x9100);
        const int32_t expected_samples = -7;
        const uint32_t expected_internalformat = UINT32_C(0x8058);
        const int32_t expected_width = 1920;
        const int32_t expected_height = -1080;
        const uint8_t expected_fixedsamplelocations = UINT8_C(0xA5);
        uint32_t decoded_target = UINT32_C(0xFFFFFFFF);
        int32_t decoded_samples = INT32_MAX;
        uint32_t decoded_internalformat = UINT32_C(0xFFFFFFFF);
        int32_t decoded_width = INT32_MAX;
        int32_t decoded_height = INT32_MAX;
        uint8_t decoded_fixedsamplelocations = UINT8_C(0xFF);
        size_t cursor = 0;

        memcpy(payload + cursor, &expected_target, sizeof(expected_target));
        cursor += sizeof(expected_target);
        memcpy(payload + cursor, &expected_samples, sizeof(expected_samples));
        cursor += sizeof(expected_samples);
        memcpy(payload + cursor, &expected_internalformat,
            sizeof(expected_internalformat));
        cursor += sizeof(expected_internalformat);
        memcpy(payload + cursor, &expected_width, sizeof(expected_width));
        cursor += sizeof(expected_width);
        memcpy(payload + cursor, &expected_height, sizeof(expected_height));
        cursor += sizeof(expected_height);
        memcpy(payload + cursor, &expected_fixedsamplelocations,
            sizeof(expected_fixedsamplelocations));
        payload[21] = UINT8_C(0xB1);
        payload[22] = UINT8_C(0xB2);
        payload[23] = UINT8_C(0xB3);
        payload[24] = UINT8_C(0xB4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample accepts exact unaligned 21-byte input");
        check(decoded_target == expected_target &&
                  decoded_samples == expected_samples &&
                  decoded_internalformat == expected_internalformat &&
                  decoded_width == expected_width &&
                  decoded_height == expected_height &&
                  decoded_fixedsamplelocations == expected_fixedsamplelocations,
              "glTexStorage2DMultisample preserves packed field order and signed values");
        check(express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, sizeof(payload), &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample ignores descriptor tail capacity");

        decoded_target = UINT32_C(0xFFFFFFFF);
        decoded_samples = INT32_MAX;
        decoded_internalformat = UINT32_C(0xFFFFFFFF);
        decoded_width = INT32_MAX;
        decoded_height = INT32_MAX;
        decoded_fixedsamplelocations = UINT8_C(0xFF);
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes - 1, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample rejects a truncated 21-byte input");
        check(decoded_target == 0 && decoded_samples == 0 &&
                  decoded_internalformat == 0 && decoded_width == 0 &&
                  decoded_height == 0 && decoded_fixedsamplelocations == 0,
              "glTexStorage2DMultisample clears outputs after truncation");
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  NULL, header_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample rejects a null payload");
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes, NULL, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample rejects a missing target output");
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes, &decoded_target, NULL,
                  &decoded_internalformat, &decoded_width, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample rejects a missing samples output");
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_samples,
                  NULL, &decoded_width, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample rejects a missing internalformat output");
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, NULL, &decoded_height,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample rejects a missing width output");
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, NULL,
                  &decoded_fixedsamplelocations),
              "glTexStorage2DMultisample rejects a missing height output");
        check(!express_gpu_gl_tex_storage_2d_multisample_header_decode(
                  unaligned, header_bytes, &decoded_target, &decoded_samples,
                  &decoded_internalformat, &decoded_width, &decoded_height,
                  NULL),
              "glTexStorage2DMultisample rejects a missing fixedsamplelocations output");
    }

    /* glDiscardFramebufferEXT uses a fixed target/count prefix and GLenum array. */
    {
        const size_t prefix_bytes = 2 * sizeof(uint32_t);
        const size_t required_bytes = prefix_bytes + 2 * sizeof(uint32_t);
        uint8_t payload[20] = {0};
        uint8_t unaligned_payload[21] = {0};
        uint8_t *unaligned = unaligned_payload + 1;
        const uint32_t expected_target = UINT32_C(0x8D40);
        const int32_t expected_count = 2;
        const uint32_t expected_attachments[2] = {
            UINT32_C(0x1800), UINT32_C(0x1801)
        };
        uint32_t decoded_target = UINT32_C(0xFFFFFFFF);
        int32_t decoded_count = INT32_MAX;
        uint32_t decoded_attachments[2] = {
            UINT32_C(0xFFFFFFFF), UINT32_C(0xFFFFFFFF)
        };

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_count,
            sizeof(expected_count));
        memcpy(payload + prefix_bytes, expected_attachments,
            sizeof(expected_attachments));
        payload[16] = UINT8_C(0xA1);
        payload[17] = UINT8_C(0xB2);
        payload[18] = UINT8_C(0xC3);
        payload[19] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_discard_framebuffer_header_decode(
                  unaligned, required_bytes, &decoded_target, &decoded_count,
                  decoded_attachments, 2),
              "glDiscardFramebufferEXT accepts exact unaligned counted input");
        check(decoded_target == expected_target && decoded_count == expected_count &&
                  decoded_attachments[0] == expected_attachments[0] &&
                  decoded_attachments[1] == expected_attachments[1],
              "glDiscardFramebufferEXT preserves target/count/attachment order");
        check(express_gpu_gl_discard_framebuffer_header_decode(
                  unaligned, sizeof(payload), &decoded_target, &decoded_count,
                  decoded_attachments, 2),
              "glDiscardFramebufferEXT ignores descriptor tail capacity");

        decoded_target = UINT32_C(0xFFFFFFFF);
        decoded_count = INT32_MAX;
        check(!express_gpu_gl_discard_framebuffer_header_decode(
                  unaligned, required_bytes - 1, &decoded_target, &decoded_count,
                  decoded_attachments, 2),
              "glDiscardFramebufferEXT rejects a truncated attachment array");
        check(decoded_target == 0 && decoded_count == 0,
              "glDiscardFramebufferEXT clears header outputs after truncation");
        check(!express_gpu_gl_discard_framebuffer_header_decode(
                  unaligned, required_bytes, &decoded_target, &decoded_count,
                  decoded_attachments, 1),
              "glDiscardFramebufferEXT rejects insufficient attachment output capacity");
        check(!express_gpu_gl_discard_framebuffer_header_decode(
                  unaligned, required_bytes, &decoded_target, &decoded_count,
                  NULL, 0),
              "glDiscardFramebufferEXT rejects a missing positive-count array output");
        check(!express_gpu_gl_discard_framebuffer_header_decode(
                  NULL, required_bytes, &decoded_target, &decoded_count,
                  decoded_attachments, 2),
              "glDiscardFramebufferEXT rejects a null payload");
        check(!express_gpu_gl_discard_framebuffer_header_decode(
                  unaligned, required_bytes, NULL, &decoded_count,
                  decoded_attachments, 2),
              "glDiscardFramebufferEXT rejects a missing target output");
        check(!express_gpu_gl_discard_framebuffer_header_decode(
                  unaligned, required_bytes, &decoded_target, NULL,
                  decoded_attachments, 2),
              "glDiscardFramebufferEXT rejects a missing count output");

        {
            const int32_t zero_count = 0;
            const int32_t negative_count = -1;
            memcpy(payload + sizeof(expected_target), &zero_count,
                sizeof(zero_count));
            check(express_gpu_gl_discard_framebuffer_header_decode(
                      payload, prefix_bytes, &decoded_target, &decoded_count,
                      NULL, 0) &&
                      decoded_target == expected_target && decoded_count == 0,
                  "glDiscardFramebufferEXT accepts a zero-count header without an array");
            memcpy(payload + sizeof(expected_target), &negative_count,
                sizeof(negative_count));
            check(express_gpu_gl_discard_framebuffer_header_decode(
                      payload, prefix_bytes, &decoded_target, &decoded_count,
                      NULL, 0) &&
                      decoded_target == expected_target &&
                      decoded_count == negative_count,
                  "glDiscardFramebufferEXT preserves negative counts for GL error handling");
        }
    }



    /* glTexParameterf/i are packed 12-byte target/pname/value records. */
    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[14] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x0DE1);
        const uint32_t expected_pname = UINT32_C(0x2801);
        const uint32_t expected_bits = UINT32_C(0x3F400000);
        uint32_t target = 99, pname = 99;
        size_t offset = 99, bytes = 99;
        memcpy(payload, &expected_target, 4);
        memcpy(payload + 4, &expected_pname, 4);
        memcpy(payload + 8, &expected_bits, 4);
        memcpy(unaligned, payload, sizeof(payload));
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  &target, &pname, &offset, &bytes),
              "glTexParameter scalar payload accepts exact unaligned record");
        check(target == expected_target && pname == expected_pname &&
                  offset == 8 && bytes == 12,
              "glTexParameter scalar payload preserves prefix and exact extent");
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload) + 1, sizeof(uint32_t), 1,
                  &target, &pname, &offset, &bytes),
              "glTexParameter scalar payload ignores descriptor tail");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload) - 1, sizeof(uint32_t), 1,
                  &target, &pname, &offset, &bytes) &&
                  target == 0 && pname == 0 && offset == 0 && bytes == 0,
              "glTexParameter scalar payload rejects truncation and clears outputs");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  NULL, sizeof(payload), sizeof(uint32_t), 1,
                  &target, &pname, &offset, &bytes),
              "glTexParameter scalar payload rejects null input");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint64_t), 1,
                  &target, &pname, &offset, &bytes),
              "glTexParameter scalar payload rejects unsupported element width");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  NULL, &pname, &offset, &bytes),
              "glTexParameter scalar payload rejects missing target output");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  &target, NULL, &offset, &bytes),
              "glTexParameter scalar payload rejects missing pname output");
    }

    /* glTexParameterfv/iv carry a pname-sized typed array after the prefix. */
    {
        uint8_t payload[24] = {0};
        uint8_t unaligned_storage[25] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x0DE1);
        const uint32_t expected_pname = UINT32_C(0x1004); /* BORDER_COLOR */
        uint32_t target = 0, pname = 0;
        size_t offset = 0, bytes = 0;
        uint32_t values[4] = {1, 2, 3, 4};
        memcpy(payload, &expected_target, 4);
        memcpy(payload + 4, &expected_pname, 4);
        memcpy(payload + 8, values, sizeof(values));
        memcpy(unaligned, payload, sizeof(payload));
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(float), 4,
                  &target, &pname, &offset, &bytes),
              "glTexParameterfv accepts four-component exact unaligned payload");
        check(target == expected_target && pname == expected_pname &&
                  offset == 8 && bytes == sizeof(payload),
              "glTexParameter vector payload preserves prefix and array extent");
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 4,
                  &target, &pname, &offset, &bytes),
              "glTexParameteriv accepts four-component integer payload");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload) - 1, sizeof(float), 4,
                  &target, &pname, &offset, &bytes) && bytes == 0,
              "glTexParameter vector payload rejects truncated arrays");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(float), SIZE_MAX,
                  &target, &pname, &offset, &bytes),
              "glTexParameter vector payload rejects size overflow");
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(float), 1,
                  &target, &pname, &offset, &bytes) && bytes == 12,
              "glTexParameter scalar pname uses a one-element vector payload");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(float), 4,
                  &target, &pname, NULL, &bytes),
              "glTexParameter vector payload rejects missing offset output");
    }


    /* glTexParameterx uses the same packed GLint scalar record. */
    {
        uint8_t payload[12] = {0};
        uint8_t unaligned_storage[13] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_target = UINT32_C(0x0DE1);
        const uint32_t expected_pname = UINT32_C(0x2801);
        const int32_t expected_fixed = INT32_C(-65536);
        int32_t decoded_fixed = 0;
        uint32_t target = 0, pname = 0;
        size_t offset = 0, required = 0;

        memcpy(payload, &expected_target, sizeof(expected_target));
        memcpy(payload + sizeof(expected_target), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_fixed,
            sizeof(expected_fixed));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  &target, &pname, &offset, &required),
              "glTexParameterx accepts exact unaligned scalar record");
        memcpy(&decoded_fixed, unaligned + offset, sizeof(decoded_fixed));
        check(target == expected_target && pname == expected_pname &&
                  decoded_fixed == expected_fixed && required == sizeof(payload),
              "glTexParameterx preserves signed fixed-point parameter bits");
        check(express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload) + 1, sizeof(uint32_t), 1,
                  &target, &pname, &offset, &required),
              "glTexParameterx ignores descriptor tail bytes");
        check(!express_gpu_gl_texture_parameter_payload_layout(
                  unaligned, sizeof(payload) - 1, sizeof(uint32_t), 1,
                  &target, &pname, &offset, &required) && required == 0,
              "glTexParameterx rejects truncated scalar record");
    }

    /* glFogxvOES uses a single pname followed by a bounded GLfixed vector. */
    {
        const size_t prefix_bytes = sizeof(uint32_t);
        uint8_t payload[24] = {0};
        uint8_t unaligned_storage[25] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pname = UINT32_C(0x0B66); /* GL_FOG_COLOR */
        const int32_t expected_values[4] = {
            INT32_C(-65536), INT32_MIN + 31, INT32_MAX - 41, INT32_C(-13)
        };
        int32_t decoded_values[4] = {0, 0, 0, 0};
        uint32_t decoded_pname = UINT32_C(0xFFFFFFFF);
        size_t values_offset = 99;
        size_t required_bytes = 99;
        const size_t value_count = 4;
        const size_t vector_bytes = sizeof(expected_values);

        memcpy(payload, &expected_pname, sizeof(expected_pname));
        memcpy(payload + prefix_bytes, expected_values, vector_bytes);
        payload[20] = UINT8_C(0xA1);
        payload[21] = UINT8_C(0xB2);
        payload[22] = UINT8_C(0xC3);
        payload[23] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes),
              "glFogxvOES accepts exact unaligned four-value vector payload");
        memcpy(decoded_values, unaligned + values_offset, vector_bytes);
        check(decoded_pname == expected_pname && values_offset == prefix_bytes &&
                  required_bytes == prefix_bytes + vector_bytes &&
                  memcmp(decoded_values, expected_values, vector_bytes) == 0,
              "glFogxvOES preserves pname and signed fixed-point vector bits");
        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_pname, &values_offset, &required_bytes),
              "glFogxvOES ignores descriptor tail after the complete vector");

        required_bytes = 99;
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes - 1, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes) &&
                  decoded_pname == 0 && values_offset == 0 && required_bytes == 0,
              "glFogxvOES rejects a truncated vector and clears outputs");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  NULL, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes),
              "glFogxvOES rejects a null vector payload");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_pname, &values_offset, &required_bytes),
              "glFogxvOES rejects overflowing vector byte counts");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  NULL, &values_offset, &required_bytes),
              "glFogxvOES rejects a missing pname output");

        {
            const uint32_t scalar_pname = UINT32_C(0x0B62); /* GL_FOG_DENSITY */
            const int32_t scalar_value = INT32_C(65536);
            uint8_t scalar_payload[8] = {0};
            memcpy(scalar_payload, &scalar_pname, sizeof(scalar_pname));
            memcpy(scalar_payload + prefix_bytes, &scalar_value,
                sizeof(scalar_value));
            check(express_gpu_gl_enum_vector_payload_layout(
                      scalar_payload, sizeof(scalar_payload), sizeof(uint32_t),
                      1, &decoded_pname, &values_offset, &required_bytes) &&
                      decoded_pname == scalar_pname &&
                      required_bytes == sizeof(scalar_payload),
                  "glFogxvOES accepts scalar pname with one fixed-point value");
        }
    }

    /* glLightModelxvOES uses a single pname followed by a fixed-point vector. */
    {
        const size_t prefix_bytes = sizeof(uint32_t);
        uint8_t payload[24] = {0};
        uint8_t unaligned_storage[25] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pname = UINT32_C(0x0B53); /* GL_LIGHT_MODEL_AMBIENT */
        const int32_t expected_values[4] = {
            INT32_C(-65536), INT32_MIN + 19, INT32_MAX - 29, INT32_C(-7)
        };
        int32_t decoded_values[4] = {0, 0, 0, 0};
        uint32_t decoded_pname = UINT32_C(0xFFFFFFFF);
        size_t values_offset = 99;
        size_t required_bytes = 99;
        const size_t vector_bytes = sizeof(expected_values);
        const size_t value_count = 4;

        memcpy(payload, &expected_pname, sizeof(expected_pname));
        memcpy(payload + prefix_bytes, expected_values, vector_bytes);
        payload[20] = UINT8_C(0x11);
        payload[21] = UINT8_C(0x22);
        payload[22] = UINT8_C(0x33);
        payload[23] = UINT8_C(0x44);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes),
              "glLightModelxvOES accepts exact unaligned four-value payload");
        memcpy(decoded_values, unaligned + values_offset, vector_bytes);
        check(decoded_pname == expected_pname &&
                  values_offset == prefix_bytes &&
                  required_bytes == prefix_bytes + vector_bytes &&
                  memcmp(decoded_values, expected_values, vector_bytes) == 0,
              "glLightModelxvOES preserves pname and signed fixed-point values");
        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_pname, &values_offset, &required_bytes),
              "glLightModelxvOES ignores descriptor tail bytes");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes - 1,
                  sizeof(uint32_t), value_count, &decoded_pname,
                  &values_offset, &required_bytes) &&
                  decoded_pname == 0 && values_offset == 0 && required_bytes == 0,
              "glLightModelxvOES rejects truncated vector");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  NULL, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes),
              "glLightModelxvOES rejects null vector payload");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_pname, &values_offset, &required_bytes),
              "glLightModelxvOES rejects overflowing vector byte count");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  NULL, &values_offset, &required_bytes),
              "glLightModelxvOES rejects missing pname output");

        {
            const uint32_t scalar_pname = UINT32_C(0x0B52); /* GL_LIGHT_MODEL_TWO_SIDE */
            const int32_t scalar_value = INT32_C(65536);
            uint8_t scalar_payload[8] = {0};
            memcpy(scalar_payload, &scalar_pname, sizeof(scalar_pname));
            memcpy(scalar_payload + prefix_bytes, &scalar_value,
                sizeof(scalar_value));
            check(express_gpu_gl_enum_vector_payload_layout(
                      scalar_payload, sizeof(scalar_payload), sizeof(uint32_t),
                      1, &decoded_pname, &values_offset, &required_bytes) &&
                      decoded_pname == scalar_pname &&
                      required_bytes == sizeof(scalar_payload),
                  "glLightModelxvOES accepts scalar pname with one fixed-point value");
        }
    }

    /* glLightxvOES carries light, pname and a pname-sized GLfixed vector. */
    {
        const size_t prefix_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[28] = {0};
        uint8_t unaligned_storage[29] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_light = UINT32_C(0x4000); /* GL_LIGHT0 */
        const uint32_t expected_pname = UINT32_C(0x1203); /* GL_POSITION */
        const int32_t expected_values[4] = {
            INT32_C(-65536), INT32_MIN + 23, INT32_MAX - 37, INT32_C(-9)
        };
        int32_t decoded_values[4] = {0, 0, 0, 0};
        uint32_t decoded_light = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_pname = UINT32_C(0xFFFFFFFF);
        size_t values_offset = 99;
        size_t required_bytes = 99;
        const size_t value_count = 4;
        const size_t vector_bytes = sizeof(expected_values);

        memcpy(payload, &expected_light, sizeof(expected_light));
        memcpy(payload + sizeof(expected_light), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + prefix_bytes, expected_values, vector_bytes);
        payload[24] = UINT8_C(0x51);
        payload[25] = UINT8_C(0x62);
        payload[26] = UINT8_C(0x73);
        payload[27] = UINT8_C(0x84);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_light, &decoded_pname, &values_offset,
                  &required_bytes),
              "glLightxvOES accepts exact unaligned light/pname/vector payload");
        memcpy(decoded_values, unaligned + values_offset, vector_bytes);
        check(decoded_light == expected_light && decoded_pname == expected_pname &&
                  values_offset == prefix_bytes &&
                  required_bytes == prefix_bytes + vector_bytes &&
                  memcmp(decoded_values, expected_values, vector_bytes) == 0,
              "glLightxvOES preserves light, pname order and signed fixed-point values");
        check(express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_light, &decoded_pname, &values_offset,
                  &required_bytes),
              "glLightxvOES ignores descriptor tail bytes");

        required_bytes = 99;
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes - 1, sizeof(uint32_t),
                  value_count, &decoded_light, &decoded_pname, &values_offset,
                  &required_bytes) &&
                  decoded_light == 0 && decoded_pname == 0 &&
                  values_offset == 0 && required_bytes == 0,
              "glLightxvOES rejects truncated vector and clears outputs");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  NULL, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_light, &decoded_pname, &values_offset,
                  &required_bytes),
              "glLightxvOES rejects null vector payload");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_light, &decoded_pname, &values_offset,
                  &required_bytes),
              "glLightxvOES rejects overflowing vector byte count");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  NULL, &decoded_pname, &values_offset, &required_bytes),
              "glLightxvOES rejects missing first-enum output");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_light, NULL, &values_offset, &required_bytes),
              "glLightxvOES rejects missing pname output");

        {
            const uint32_t scalar_pname = UINT32_C(0x1205); /* GL_SPOT_EXPONENT */
            const int32_t scalar_value = INT32_C(65536);
            uint8_t scalar_payload[12] = {0};
            memcpy(scalar_payload, &expected_light, sizeof(expected_light));
            memcpy(scalar_payload + sizeof(expected_light), &scalar_pname,
                sizeof(scalar_pname));
            memcpy(scalar_payload + prefix_bytes, &scalar_value,
                sizeof(scalar_value));
            check(express_gpu_gl_enum_enum_vector_payload_layout(
                      scalar_payload, sizeof(scalar_payload), sizeof(uint32_t),
                      1, &decoded_light, &decoded_pname, &values_offset,
                      &required_bytes) &&
                      decoded_light == expected_light &&
                      decoded_pname == scalar_pname &&
                      required_bytes == sizeof(scalar_payload),
                  "glLightxvOES accepts scalar GL_SPOT_EXPONENT payload");
        }

        {
            const uint32_t vector_pname = UINT32_C(0x1204); /* GL_SPOT_DIRECTION */
            const int32_t direction[3] = {
                INT32_C(65536), INT32_C(-32768), INT32_C(16384)
            };
            uint8_t direction_payload[20] = {0};
            memcpy(direction_payload, &expected_light, sizeof(expected_light));
            memcpy(direction_payload + sizeof(expected_light), &vector_pname,
                sizeof(vector_pname));
            memcpy(direction_payload + prefix_bytes, direction,
                sizeof(direction));
            check(express_gpu_gl_enum_enum_vector_payload_layout(
                      direction_payload, sizeof(direction_payload),
                      sizeof(uint32_t), 3, &decoded_light, &decoded_pname,
                      &values_offset, &required_bytes) &&
                      decoded_light == expected_light &&
                      decoded_pname == vector_pname &&
                      required_bytes == sizeof(direction_payload),
                  "glLightxvOES accepts three-value GL_SPOT_DIRECTION payload");
        }
    }

    /* glMaterialxvOES carries face, pname and a pname-sized GLfixed vector. */
    {
        const size_t prefix_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[28] = {0};
        uint8_t unaligned_storage[29] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_face = UINT32_C(0x0408); /* GL_FRONT_AND_BACK */
        const uint32_t expected_pname = UINT32_C(0x1602); /* GL_AMBIENT_AND_DIFFUSE */
        const int32_t expected_values[4] = {
            INT32_C(-65536), INT32_MIN + 31, INT32_MAX - 47, INT32_C(-13)
        };
        int32_t decoded_values[4] = {0, 0, 0, 0};
        uint32_t decoded_face = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_pname = UINT32_C(0xFFFFFFFF);
        size_t values_offset = 99;
        size_t required_bytes = 99;
        const size_t value_count = 4;
        const size_t vector_bytes = sizeof(expected_values);

        memcpy(payload, &expected_face, sizeof(expected_face));
        memcpy(payload + sizeof(expected_face), &expected_pname,
            sizeof(expected_pname));
        memcpy(payload + prefix_bytes, expected_values, vector_bytes);
        payload[24] = UINT8_C(0x51);
        payload[25] = UINT8_C(0x62);
        payload[26] = UINT8_C(0x73);
        payload[27] = UINT8_C(0x84);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_face, &decoded_pname, &values_offset,
                  &required_bytes),
              "glMaterialxvOES accepts exact unaligned face/pname/vector payload");
        memcpy(decoded_values, unaligned + values_offset, vector_bytes);
        check(decoded_face == expected_face && decoded_pname == expected_pname &&
                  values_offset == prefix_bytes &&
                  required_bytes == prefix_bytes + vector_bytes &&
                  memcmp(decoded_values, expected_values, vector_bytes) == 0,
              "glMaterialxvOES preserves face, pname order and signed fixed-point values");
        check(express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_face, &decoded_pname, &values_offset,
                  &required_bytes),
              "glMaterialxvOES ignores descriptor tail bytes");

        required_bytes = 99;
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes - 1, sizeof(uint32_t),
                  value_count, &decoded_face, &decoded_pname, &values_offset,
                  &required_bytes) &&
                  decoded_face == 0 && decoded_pname == 0 &&
                  values_offset == 0 && required_bytes == 0,
              "glMaterialxvOES rejects truncated vector and clears outputs");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  NULL, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_face, &decoded_pname, &values_offset,
                  &required_bytes),
              "glMaterialxvOES rejects null vector payload");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_face, &decoded_pname, &values_offset,
                  &required_bytes),
              "glMaterialxvOES rejects overflowing vector byte count");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  NULL, &decoded_pname, &values_offset, &required_bytes),
              "glMaterialxvOES rejects missing face output");
        check(!express_gpu_gl_enum_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_face, NULL, &values_offset, &required_bytes),
              "glMaterialxvOES rejects missing pname output");

        {
            const uint32_t scalar_pname = UINT32_C(0x1601); /* GL_SHININESS */
            const int32_t scalar_value = INT32_C(32768);
            uint8_t scalar_payload[12] = {0};
            memcpy(scalar_payload, &expected_face, sizeof(expected_face));
            memcpy(scalar_payload + sizeof(expected_face), &scalar_pname,
                sizeof(scalar_pname));
            memcpy(scalar_payload + prefix_bytes, &scalar_value,
                sizeof(scalar_value));
            check(express_gpu_gl_enum_enum_vector_payload_layout(
                      scalar_payload, sizeof(scalar_payload), sizeof(uint32_t),
                      1, &decoded_face, &decoded_pname, &values_offset,
                      &required_bytes) &&
                      decoded_face == expected_face &&
                      decoded_pname == scalar_pname &&
                      required_bytes == sizeof(scalar_payload),
                  "glMaterialxvOES accepts scalar GL_SHININESS payload");
        }

        {
            /* This shared pname-table entry is three components, but is not
             * asserted to be a valid glMaterialxvOES pname. */
            const uint32_t sizing_pname = UINT32_C(0x1204); /* GL_SPOT_DIRECTION */
            const int32_t direction_values[3] = {
                INT32_C(65536), INT32_C(-32768), INT32_C(16384)
            };
            uint8_t direction_payload[20] = {0};
            memcpy(direction_payload, &expected_face, sizeof(expected_face));
            memcpy(direction_payload + sizeof(expected_face), &sizing_pname,
                sizeof(sizing_pname));
            memcpy(direction_payload + prefix_bytes, direction_values,
                sizeof(direction_values));
            check(express_gpu_gl_enum_enum_vector_payload_layout(
                      direction_payload, sizeof(direction_payload),
                      sizeof(uint32_t), 3, &decoded_face, &decoded_pname,
                      &values_offset, &required_bytes) &&
                      decoded_face == expected_face &&
                      decoded_pname == sizing_pname &&
                      required_bytes == sizeof(direction_payload),
                  "glMaterialxvOES layout preserves shared three-value pname extent");
        }
    }

    /* glPointParameterxvOES carries one pname and a pname-sized GLfixed vector. */
    {
        const size_t prefix_bytes = sizeof(uint32_t);
        uint8_t payload[20] = {0};
        uint8_t unaligned_storage[21] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pname = UINT32_C(0x8129); /* GL_POINT_DISTANCE_ATTENUATION */
        const int32_t expected_values[3] = {
            INT32_C(-65536), INT32_MIN + 17, INT32_MAX - 23
        };
        int32_t decoded_values[3] = {0, 0, 0};
        uint32_t decoded_pname = UINT32_C(0xFFFFFFFF);
        size_t values_offset = 99;
        size_t required_bytes = 99;
        const size_t value_count = 3;
        const size_t vector_bytes = sizeof(expected_values);

        memcpy(payload, &expected_pname, sizeof(expected_pname));
        memcpy(payload + prefix_bytes, expected_values, vector_bytes);
        payload[16] = UINT8_C(0x31);
        payload[17] = UINT8_C(0x42);
        payload[18] = UINT8_C(0x53);
        payload[19] = UINT8_C(0x64);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes),
              "glPointParameterxvOES accepts exact unaligned three-value payload");
        memcpy(decoded_values, unaligned + values_offset, vector_bytes);
        check(decoded_pname == expected_pname &&
                  values_offset == prefix_bytes &&
                  required_bytes == prefix_bytes + vector_bytes &&
                  memcmp(decoded_values, expected_values, vector_bytes) == 0,
              "glPointParameterxvOES preserves pname and signed fixed-point values");
        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_pname, &values_offset, &required_bytes),
              "glPointParameterxvOES ignores descriptor tail bytes");

        required_bytes = 99;
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes - 1, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes) &&
                  decoded_pname == 0 && values_offset == 0 && required_bytes == 0,
              "glPointParameterxvOES rejects truncated vector and clears outputs");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  NULL, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_pname, &values_offset, &required_bytes),
              "glPointParameterxvOES rejects null vector payload");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_pname, &values_offset, &required_bytes),
              "glPointParameterxvOES rejects overflowing vector byte count");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  NULL, &values_offset, &required_bytes),
              "glPointParameterxvOES rejects missing pname output");

        {
            const uint32_t scalar_pname = UINT32_C(0x8126); /* GL_POINT_SIZE_MIN */
            const int32_t scalar_value = INT32_C(32768);
            uint8_t scalar_payload[8] = {0};
            memcpy(scalar_payload, &scalar_pname, sizeof(scalar_pname));
            memcpy(scalar_payload + prefix_bytes, &scalar_value,
                sizeof(scalar_value));
            check(express_gpu_gl_enum_vector_payload_layout(
                      scalar_payload, sizeof(scalar_payload), sizeof(uint32_t),
                      1, &decoded_pname, &values_offset, &required_bytes) &&
                      decoded_pname == scalar_pname &&
                      required_bytes == sizeof(scalar_payload),
                  "glPointParameterxvOES accepts scalar GL_POINT_SIZE_MIN payload");
        }
    }

    /* glClipPlanexOES carries one plane enum and exactly four GLfixed values. */
    {
        const size_t prefix_bytes = sizeof(uint32_t);
        const size_t value_count = 4;
        uint8_t payload[24] = {0};
        uint8_t unaligned_storage[25] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_plane = UINT32_C(0x3000); /* GL_CLIP_PLANE0 */
        const int32_t expected_equation[4] = {
            INT32_C(-65536), INT32_MIN + 29, INT32_MAX - 41, INT32_C(-17)
        };
        int32_t decoded_equation[4] = {0, 0, 0, 0};
        uint32_t decoded_plane = UINT32_C(0xFFFFFFFF);
        size_t values_offset = 99;
        size_t required_bytes = 99;
        const size_t vector_bytes = sizeof(expected_equation);

        memcpy(payload, &expected_plane, sizeof(expected_plane));
        memcpy(payload + prefix_bytes, expected_equation, vector_bytes);
        payload[20] = UINT8_C(0x15);
        payload[21] = UINT8_C(0x26);
        payload[22] = UINT8_C(0x37);
        payload[23] = UINT8_C(0x48);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_plane, &values_offset, &required_bytes),
              "glClipPlanexOES accepts exact unaligned plane/equation payload");
        memcpy(decoded_equation, unaligned + values_offset, vector_bytes);
        check(decoded_plane == expected_plane &&
                  values_offset == prefix_bytes &&
                  required_bytes == prefix_bytes + vector_bytes &&
                  memcmp(decoded_equation, expected_equation, vector_bytes) == 0,
              "glClipPlanexOES preserves plane and four signed fixed-point values");
        check(express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &decoded_plane, &values_offset, &required_bytes),
              "glClipPlanexOES ignores descriptor tail bytes");

        required_bytes = 99;
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, prefix_bytes + vector_bytes - 1, sizeof(uint32_t),
                  value_count, &decoded_plane, &values_offset, &required_bytes) &&
                  decoded_plane == 0 && values_offset == 0 && required_bytes == 0,
              "glClipPlanexOES rejects truncated equation and clears outputs");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  NULL, prefix_bytes + vector_bytes, sizeof(uint32_t),
                  value_count, &decoded_plane, &values_offset, &required_bytes),
              "glClipPlanexOES rejects null equation payload");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &decoded_plane, &values_offset, &required_bytes),
              "glClipPlanexOES rejects overflowing fixed-point vector count");
        check(!express_gpu_gl_enum_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  NULL, &values_offset, &required_bytes),
              "glClipPlanexOES rejects missing plane output");
    }

    /* glNormal3xOES carries three unprefixed GLfixed components. */
    {
        const size_t value_count = 3;
        const size_t normal_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[3 * sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[3 * sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_normal[3] = {
            INT32_MIN + INT32_C(0x1357),
            INT32_MAX - INT32_C(0x2468),
            INT32_C(-65536)
        };
        int32_t decoded_normal[3] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_normal, normal_bytes);
        payload[normal_bytes] = UINT8_C(0xA5);
        payload[normal_bytes + 1] = UINT8_C(0xB6);
        payload[normal_bytes + 2] = UINT8_C(0xC7);
        payload[normal_bytes + 3] = UINT8_C(0xD8);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, normal_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glNormal3xOES accepts exact unaligned three-component input");
        memcpy(decoded_normal, unaligned, normal_bytes);
        check(required_bytes == normal_bytes &&
                  memcmp(decoded_normal, expected_normal, normal_bytes) == 0,
              "glNormal3xOES preserves nx/ny/nz order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == normal_bytes,
              "glNormal3xOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, normal_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glNormal3xOES rejects a truncated normal vector and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, normal_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glNormal3xOES rejects null normal payload");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 0,
                  &required_bytes) && required_bytes == 0,
              "glNormal3xOES rejects an empty normal vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes) && required_bytes == 0,
              "glNormal3xOES rejects overflowing normal element counts");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, value_count,
                  &required_bytes) && required_bytes == 0,
              "glNormal3xOES rejects non-32-bit fixed element widths");
    }

    /* glOrthoxOES carries left/right/bottom/top/near/far GLfixed values. */
    {
        const size_t value_count = 6;
        const size_t ortho_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[6 * sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[6 * sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_ortho[6] = {
            INT32_MIN + INT32_C(0x1122),
            INT32_MAX - INT32_C(0x2233),
            INT32_C(-65536),
            INT32_C(32768),
            INT32_C(-16384),
            INT32_C(262144)
        };
        int32_t decoded_ortho[6] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_ortho, ortho_bytes);
        payload[ortho_bytes] = UINT8_C(0xA1);
        payload[ortho_bytes + 1] = UINT8_C(0xB2);
        payload[ortho_bytes + 2] = UINT8_C(0xC3);
        payload[ortho_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, ortho_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glOrthoxOES accepts exact unaligned six-value input");
        memcpy(decoded_ortho, unaligned, ortho_bytes);
        check(required_bytes == ortho_bytes &&
                  memcmp(decoded_ortho, expected_ortho, ortho_bytes) == 0,
              "glOrthoxOES preserves left/right/bottom/top/near/far order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == ortho_bytes,
              "glOrthoxOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, ortho_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glOrthoxOES rejects truncated orthographic input and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, ortho_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glOrthoxOES rejects null orthographic payload");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 0,
                  &required_bytes) && required_bytes == 0,
              "glOrthoxOES rejects an empty fixed-point vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes) && required_bytes == 0,
              "glOrthoxOES rejects overflowing element counts");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, value_count,
                  &required_bytes) && required_bytes == 0,
              "glOrthoxOES rejects non-32-bit fixed element widths");
    }

    /* Matrix setters carry sixteen unprefixed GLfixed values. */
    {
        const size_t value_count = 16;
        const size_t matrix_bytes = 16 * sizeof(uint32_t);
        uint8_t payload[16 * sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[16 * sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_matrix[16] = {
            -65536, INT32_MIN + 19, INT32_MAX - 23, -17,
            0, 1, 65536, -65536,
            65537, -123456789, 123456789, INT32_MIN,
            INT32_MAX, -42, 42, INT32_C(0x7F123456)
        };
        int32_t decoded_matrix[16] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_matrix, matrix_bytes);
        payload[matrix_bytes] = UINT8_C(0x15);
        payload[matrix_bytes + 1] = UINT8_C(0x26);
        payload[matrix_bytes + 2] = UINT8_C(0x37);
        payload[matrix_bytes + 3] = UINT8_C(0x48);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, matrix_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glLoadMatrixxOES and glMultMatrixxOES accept unaligned 4x4 matrices");
        memcpy(decoded_matrix, unaligned, matrix_bytes);
        check(required_bytes == matrix_bytes &&
                  memcmp(decoded_matrix, expected_matrix, matrix_bytes) == 0,
              "fixed-point matrix payload preserves all sixteen signed values");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == matrix_bytes,
              "fixed-point matrix payload ignores descriptor tail bytes");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, matrix_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "fixed-point matrix payload rejects truncation and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, matrix_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "fixed-point matrix payload rejects null input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes) && required_bytes == 0,
              "fixed-point matrix payload rejects overflowing value count");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, value_count,
                  &required_bytes) && required_bytes == 0,
              "fixed-point matrix payload rejects non-32-bit element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  NULL),
              "fixed-point matrix payload rejects missing size output");
    }

    /* glClearColorxOES carries four unprefixed GLfixed RGBA components. */
    {
        const size_t value_count = 4;
        const size_t color_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[4 * sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_color[4] = {
            INT32_MIN + 31, -65536, 32768, INT32_MAX - 47
        };
        int32_t decoded_color[4] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_color, color_bytes);
        payload[color_bytes] = UINT8_C(0x51);
        payload[color_bytes + 1] = UINT8_C(0x62);
        payload[color_bytes + 2] = UINT8_C(0x73);
        payload[color_bytes + 3] = UINT8_C(0x84);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, color_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glClearColorxOES accepts an unaligned four-component color");
        memcpy(decoded_color, unaligned, color_bytes);
        check(required_bytes == color_bytes &&
                  memcmp(decoded_color, expected_color, color_bytes) == 0,
              "glClearColorxOES preserves RGBA order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == color_bytes,
              "glClearColorxOES ignores descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, color_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glClearColorxOES rejects truncated RGBA input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, color_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glClearColorxOES rejects null RGBA input");
    }

    /* glClearDepthxOES carries one unprefixed GLfixed depth value. */
    {
        const size_t depth_bytes = sizeof(uint32_t);
        uint8_t payload[sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_depth = INT32_MIN + 53;
        int32_t decoded_depth = 0;
        size_t required_bytes = 99;

        memcpy(payload, &expected_depth, depth_bytes);
        payload[depth_bytes] = UINT8_C(0x15);
        payload[depth_bytes + 1] = UINT8_C(0x26);
        payload[depth_bytes + 2] = UINT8_C(0x37);
        payload[depth_bytes + 3] = UINT8_C(0x48);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, depth_bytes, sizeof(uint32_t), 1,
                  &required_bytes),
              "glClearDepthxOES accepts unaligned scalar depth input");
        memcpy(&decoded_depth, unaligned, depth_bytes);
        check(required_bytes == depth_bytes &&
                  memcmp(&decoded_depth, &expected_depth, depth_bytes) == 0,
              "glClearDepthxOES preserves the signed GLfixed bit pattern");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == depth_bytes,
              "glClearDepthxOES ignores descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, depth_bytes - 1, sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == 0,
              "glClearDepthxOES rejects truncated scalar input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, depth_bytes, sizeof(uint32_t), 1, &required_bytes),
              "glClearDepthxOES rejects null scalar input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes),
              "fixed-point scalar layout rejects overflowing value counts");
    }

    /* glColor4xOES carries four unprefixed GLfixed color components. */
    {
        const size_t value_count = 4;
        const size_t color_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[4 * sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_color[4] = {
            INT32_MIN + 67, -131072, 196608, INT32_MAX - 79
        };
        int32_t decoded_color[4] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_color, color_bytes);
        payload[color_bytes] = UINT8_C(0x25);
        payload[color_bytes + 1] = UINT8_C(0x36);
        payload[color_bytes + 2] = UINT8_C(0x47);
        payload[color_bytes + 3] = UINT8_C(0x58);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, color_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glColor4xOES accepts unaligned four-component color input");
        memcpy(decoded_color, unaligned, color_bytes);
        check(required_bytes == color_bytes &&
                  memcmp(decoded_color, expected_color, color_bytes) == 0,
              "glColor4xOES preserves RGBA order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == color_bytes,
              "glColor4xOES ignores descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, color_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glColor4xOES rejects truncated four-component input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, color_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glColor4xOES rejects null color input");
    }

    /* glDepthRangexOES carries near and far GLfixed values. */
    {
        const size_t value_count = 2;
        const size_t range_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[2 * sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[2 * sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_range[2] = {
            INT32_MIN + 83, INT32_MAX - 97
        };
        int32_t decoded_range[2] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_range, range_bytes);
        payload[range_bytes] = UINT8_C(0x31);
        payload[range_bytes + 1] = UINT8_C(0x42);
        payload[range_bytes + 2] = UINT8_C(0x53);
        payload[range_bytes + 3] = UINT8_C(0x64);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, range_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glDepthRangexOES accepts unaligned near/far input");
        memcpy(decoded_range, unaligned, range_bytes);
        check(required_bytes == range_bytes &&
                  memcmp(decoded_range, expected_range, range_bytes) == 0,
              "glDepthRangexOES preserves near/far order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == range_bytes,
              "glDepthRangexOES ignores descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, range_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glDepthRangexOES rejects truncated near/far input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, range_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glDepthRangexOES rejects null near/far input");
    }

    /* glFrustumxOES carries six unprefixed GLfixed values. */
    {
        const size_t value_count = 6;
        const size_t frustum_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[6 * sizeof(uint32_t) + 4] = {0};
        uint8_t unaligned_storage[6 * sizeof(uint32_t) + 5] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_frustum[6] = {
            INT32_MIN + 11, INT32_MAX - 17, INT32_C(-65536),
            INT32_C(32768), INT32_MIN + 29, INT32_MAX - 31
        };
        int32_t decoded_frustum[6] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_frustum, frustum_bytes);
        payload[frustum_bytes] = UINT8_C(0xA1);
        payload[frustum_bytes + 1] = UINT8_C(0xB2);
        payload[frustum_bytes + 2] = UINT8_C(0xC3);
        payload[frustum_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, frustum_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glFrustumxOES accepts unaligned six-value input");
        memcpy(decoded_frustum, unaligned, frustum_bytes);
        check(required_bytes == frustum_bytes &&
                  memcmp(decoded_frustum, expected_frustum, frustum_bytes) == 0,
              "glFrustumxOES preserves left/right/bottom/top/near/far order and signed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == frustum_bytes,
              "glFrustumxOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, frustum_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glFrustumxOES rejects truncated six-value input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, frustum_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glFrustumxOES rejects null fixed-vector input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes) && required_bytes == 0,
              "glFrustumxOES rejects overflowing value count");
    }

    /* glLineWidthxOES carries one unprefixed signed GLfixed value. */
    {
        const size_t width_bytes = sizeof(uint32_t);
        uint8_t payload[2 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[2 * sizeof(uint32_t) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_width = INT32_MIN + INT32_C(0x13579);
        int32_t decoded_width = 0;
        size_t required_bytes = 99;

        memcpy(payload, &expected_width, sizeof(expected_width));
        payload[width_bytes] = UINT8_C(0xA1);
        payload[width_bytes + 1] = UINT8_C(0xB2);
        payload[width_bytes + 2] = UINT8_C(0xC3);
        payload[width_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, width_bytes, sizeof(uint32_t), 1,
                  &required_bytes),
              "glLineWidthxOES accepts exact unaligned scalar input");
        memcpy(&decoded_width, unaligned, sizeof(decoded_width));
        check(required_bytes == width_bytes &&
                  decoded_width == expected_width,
              "glLineWidthxOES preserves signed GLfixed width bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == width_bytes,
              "glLineWidthxOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, width_bytes - 1, sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == 0,
              "glLineWidthxOES rejects truncated scalar input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, width_bytes, sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == 0,
              "glLineWidthxOES rejects null scalar input");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes) && required_bytes == 0,
              "glLineWidthxOES rejects overflowing value count");
    }


    /* glPointSizexOES carries one unprefixed signed GLfixed point size. */
    {
        const size_t point_size_bytes = sizeof(uint32_t);
        uint8_t payload[2 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[2 * sizeof(uint32_t) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_size = INT32_MIN + INT32_C(0x2468A);
        int32_t decoded_size = 0;
        size_t required_bytes = 99;

        memcpy(payload, &expected_size, point_size_bytes);
        payload[point_size_bytes] = UINT8_C(0xA1);
        payload[point_size_bytes + 1] = UINT8_C(0xB2);
        payload[point_size_bytes + 2] = UINT8_C(0xC3);
        payload[point_size_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, point_size_bytes, sizeof(uint32_t), 1,
                  &required_bytes),
              "glPointSizexOES accepts exact unaligned scalar input");
        memcpy(&decoded_size, unaligned, point_size_bytes);
        check(required_bytes == point_size_bytes &&
                  decoded_size == expected_size,
              "glPointSizexOES preserves the signed GLfixed point-size value");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == point_size_bytes,
              "glPointSizexOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, point_size_bytes - 1, sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == 0,
              "glPointSizexOES rejects truncated scalar input and clears output");
        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, point_size_bytes, sizeof(uint32_t), 1,
                  &required_bytes) && required_bytes == 0,
              "glPointSizexOES rejects null scalar input and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 0,
                  &required_bytes),
              "glPointSizexOES rejects an empty fixed-point vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, 1, &required_bytes),
              "glPointSizexOES rejects an invalid fixed-point element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes),
              "glPointSizexOES rejects overflowing element counts");
    }


    /* glPolygonOffsetxOES carries unprefixed factor and units GLfixed values. */
    {
        const size_t value_count = 2;
        const size_t offset_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[3 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_offsets[2] = {
            INT32_MIN + INT32_C(0x13579), INT32_MAX - INT32_C(0x2468A)
        };
        int32_t decoded_offsets[2] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_offsets, offset_bytes);
        payload[offset_bytes] = UINT8_C(0xA1);
        payload[offset_bytes + 1] = UINT8_C(0xB2);
        payload[offset_bytes + 2] = UINT8_C(0xC3);
        payload[offset_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, offset_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glPolygonOffsetxOES accepts exact unaligned factor/units input");
        memcpy(decoded_offsets, unaligned, offset_bytes);
        check(required_bytes == offset_bytes &&
                  memcmp(decoded_offsets, expected_offsets,
                      sizeof(expected_offsets)) == 0,
              "glPolygonOffsetxOES preserves factor/units order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == offset_bytes,
              "glPolygonOffsetxOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, offset_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glPolygonOffsetxOES rejects truncated factor/units input and clears output");
        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, offset_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glPolygonOffsetxOES rejects null input and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 0,
                  &required_bytes),
              "glPolygonOffsetxOES rejects an empty fixed-point vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, value_count, &required_bytes),
              "glPolygonOffsetxOES rejects an invalid fixed-point element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes),
              "glPolygonOffsetxOES rejects overflowing element counts");
    }


    /* glRotatexOES carries unprefixed angle/x/y/z GLfixed values. */
    {
        const size_t value_count = 4;
        const size_t rotation_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[5 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_rotation[4] = {
            INT32_MIN + INT32_C(0x10203),
            INT32_MAX - INT32_C(0x20405),
            INT32_MIN + INT32_C(0x30607),
            INT32_MAX - INT32_C(0x40809)
        };
        int32_t decoded_rotation[4] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_rotation, rotation_bytes);
        payload[rotation_bytes] = UINT8_C(0xA1);
        payload[rotation_bytes + 1] = UINT8_C(0xB2);
        payload[rotation_bytes + 2] = UINT8_C(0xC3);
        payload[rotation_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, rotation_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glRotatexOES accepts exact unaligned angle/x/y/z input");
        memcpy(decoded_rotation, unaligned, rotation_bytes);
        check(required_bytes == rotation_bytes &&
                  memcmp(decoded_rotation, expected_rotation,
                      sizeof(expected_rotation)) == 0,
              "glRotatexOES preserves angle/x/y/z order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == rotation_bytes,
              "glRotatexOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, rotation_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glRotatexOES rejects truncated four-value input and clears output");
        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, rotation_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glRotatexOES rejects null input and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 0,
                  &required_bytes),
              "glRotatexOES rejects an empty fixed-point vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, value_count, &required_bytes),
              "glRotatexOES rejects an invalid fixed-point element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes),
              "glRotatexOES rejects overflowing element counts");
    }


    /* glScalexOES carries unprefixed x/y/z GLfixed scale values. */
    {
        const size_t value_count = 3;
        const size_t scale_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_scale[3] = {
            INT32_MIN + INT32_C(0x13579),
            INT32_MAX - INT32_C(0x2468A),
            INT32_MIN + INT32_C(0x369AC)
        };
        int32_t decoded_scale[3] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_scale, scale_bytes);
        payload[scale_bytes] = UINT8_C(0xA1);
        payload[scale_bytes + 1] = UINT8_C(0xB2);
        payload[scale_bytes + 2] = UINT8_C(0xC3);
        payload[scale_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, scale_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glScalexOES accepts exact unaligned x/y/z input");
        memcpy(decoded_scale, unaligned, scale_bytes);
        check(required_bytes == scale_bytes &&
                  memcmp(decoded_scale, expected_scale,
                      sizeof(expected_scale)) == 0,
              "glScalexOES preserves x/y/z order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == scale_bytes,
              "glScalexOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, scale_bytes - 1, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glScalexOES rejects truncated three-value input and clears output");
        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, scale_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glScalexOES rejects null input and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 0,
                  &required_bytes),
              "glScalexOES rejects an empty fixed-point vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, value_count, &required_bytes),
              "glScalexOES rejects an invalid fixed-point element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes),
              "glScalexOES rejects overflowing element counts");
    }

    /* glTranslatexOES carries unprefixed x/y/z GLfixed translation values. */
    {
        const size_t value_count = 3;
        const size_t translation_bytes = value_count * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const int32_t expected_translation[3] = {
            INT32_MIN + INT32_C(0x13579),
            INT32_MAX - INT32_C(0x2468A),
            INT32_MIN + INT32_C(0x369AC)
        };
        int32_t decoded_translation[3] = {0};
        size_t required_bytes = 99;

        memcpy(payload, expected_translation, translation_bytes);
        payload[translation_bytes] = UINT8_C(0xA1);
        payload[translation_bytes + 1] = UINT8_C(0xB2);
        payload[translation_bytes + 2] = UINT8_C(0xC3);
        payload[translation_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, translation_bytes, sizeof(uint32_t), value_count,
                  &required_bytes),
              "glTranslatexOES accepts exact unaligned x/y/z input");
        memcpy(decoded_translation, unaligned, translation_bytes);
        check(required_bytes == translation_bytes &&
                  memcmp(decoded_translation, expected_translation,
                      sizeof(expected_translation)) == 0,
              "glTranslatexOES preserves x/y/z order and signed GLfixed bits");
        check(express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == translation_bytes,
              "glTranslatexOES ignores unused descriptor tail capacity");

        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, translation_bytes - 1, sizeof(uint32_t),
                  value_count, &required_bytes) && required_bytes == 0,
              "glTranslatexOES rejects truncated input and clears output");
        required_bytes = 99;
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  NULL, translation_bytes, sizeof(uint32_t), value_count,
                  &required_bytes) && required_bytes == 0,
              "glTranslatexOES rejects null input and clears output");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), 0,
                  &required_bytes),
              "glTranslatexOES rejects an empty fixed-point vector");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), 0, value_count, &required_bytes),
              "glTranslatexOES rejects an invalid fixed-point element width");
        check(!express_gpu_gl_fixed_vector_payload_layout(
                  unaligned, sizeof(payload), sizeof(uint32_t), SIZE_MAX,
                  &required_bytes),
              "glTranslatexOES rejects overflowing element counts");
    }

    /* glProgramUniform1ui packs GLuint program, signed GLint location and unsigned GLuint value. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xD1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(37);
        const uint32_t expected_value = UINT32_C(0xF1234567);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value = UINT32_C(0xAAAAAAAA);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value,
            sizeof(expected_value));
        memset(payload + header_bytes, 0xB6, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_1ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value),
              "glProgramUniform1ui accepts exact unaligned 12-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value == expected_value,
              "glProgramUniform1ui preserves program/location/unsigned value order and high-bit value");

        check(express_gpu_gl_program_uniform_1ui_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value == expected_value,
              "glProgramUniform1ui ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value = UINT32_C(0xAAAAAAAA);
        check(!express_gpu_gl_program_uniform_1ui_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value),
              "glProgramUniform1ui rejects a truncated 12-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value == 0,
              "glProgramUniform1ui clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value = UINT32_C(0xAAAAAAAA);
        check(!express_gpu_gl_program_uniform_1ui_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value),
              "glProgramUniform1ui rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value == 0,
              "glProgramUniform1ui clears every output after null input");

        check(!express_gpu_gl_program_uniform_1ui_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location, &decoded_value),
              "glProgramUniform1ui rejects a missing program output");
        check(!express_gpu_gl_program_uniform_1ui_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL, &decoded_value),
              "glProgramUniform1ui rejects a missing location output");
        check(!express_gpu_gl_program_uniform_1ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location, NULL),
              "glProgramUniform1ui rejects a missing value output");
    }

    /* glProgramUniform4ui packs GLuint program, signed GLint location and four unsigned GLuint values. */
    {
        const size_t header_bytes = 6 * sizeof(uint32_t);
        uint8_t payload[7 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(97);
        const uint32_t expected_value0 = UINT32_C(0xF1234567);
        const uint32_t expected_value1 = UINT32_C(0x89ABCDEF);
        const uint32_t expected_value2 = UINT32_C(0xFEDCBA98);
        const uint32_t expected_value3 = UINT32_C(0x76543210);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value0 = UINT32_C(0xAAAAAAAA);
        uint32_t decoded_value1 = UINT32_C(0xBBBBBBBB);
        uint32_t decoded_value2 = UINT32_C(0xCCCCCCCC);
        uint32_t decoded_value3 = UINT32_C(0xDDDDDDDD);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0,
            sizeof(expected_value0));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1,
            sizeof(expected_value1));
        memcpy(payload + 4 * sizeof(uint32_t), &expected_value2,
            sizeof(expected_value2));
        memcpy(payload + 5 * sizeof(uint32_t), &expected_value3,
            sizeof(expected_value3));
        memset(payload + header_bytes, 0xE8, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4ui accepts exact unaligned 24-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2 &&
                  decoded_value3 == expected_value3,
              "glProgramUniform4ui preserves program/location/unsigned value order and full 32-bit patterns");

        check(express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2 &&
                  decoded_value3 == expected_value3,
              "glProgramUniform4ui ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = UINT32_C(0xAAAAAAAA);
        decoded_value1 = UINT32_C(0xBBBBBBBB);
        decoded_value2 = UINT32_C(0xCCCCCCCC);
        decoded_value3 = UINT32_C(0xDDDDDDDD);
        check(!express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4ui rejects a truncated 24-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0 && decoded_value3 == 0,
              "glProgramUniform4ui clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = UINT32_C(0xAAAAAAAA);
        decoded_value1 = UINT32_C(0xBBBBBBBB);
        decoded_value2 = UINT32_C(0xCCCCCCCC);
        decoded_value3 = UINT32_C(0xDDDDDDDD);
        check(!express_gpu_gl_program_uniform_4ui_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4ui rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0 && decoded_value3 == 0,
              "glProgramUniform4ui clears every output after null input");

        check(!express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location, &decoded_value0,
                  &decoded_value1, &decoded_value2, &decoded_value3),
              "glProgramUniform4ui rejects a missing program output");
        check(!express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL, &decoded_value0,
                  &decoded_value1, &decoded_value2, &decoded_value3),
              "glProgramUniform4ui rejects a missing location output");
        check(!express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location, NULL,
                  &decoded_value1, &decoded_value2, &decoded_value3),
              "glProgramUniform4ui rejects a missing first value output");
        check(!express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, NULL, &decoded_value2, &decoded_value3),
              "glProgramUniform4ui rejects a missing second value output");
        check(!express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, NULL, &decoded_value3),
              "glProgramUniform4ui rejects a missing third value output");
        check(!express_gpu_gl_program_uniform_4ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2, NULL),
              "glProgramUniform4ui rejects a missing fourth value output");
    }

    /* glProgramUniform1f packs GLuint program, signed GLint location and
     * the raw 32-bit representation of one GLfloat value.
     */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(113);
        const uint32_t expected_value_bits = UINT32_C(0x7FC12345);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value_bits = UINT32_C(0xAAAAAAAA);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value_bits,
            sizeof(expected_value_bits));
        memset(payload + header_bytes, 0xF1, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_1f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value_bits),
              "glProgramUniform1f accepts exact unaligned 12-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value_bits == expected_value_bits,
              "glProgramUniform1f preserves program/location order and exact GLfloat bits");

        check(express_gpu_gl_program_uniform_1f_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value_bits) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value_bits == expected_value_bits,
              "glProgramUniform1f ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value_bits = UINT32_C(0xAAAAAAAA);
        check(!express_gpu_gl_program_uniform_1f_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value_bits),
              "glProgramUniform1f rejects a truncated 12-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value_bits == 0,
              "glProgramUniform1f clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value_bits = UINT32_C(0xAAAAAAAA);
        check(!express_gpu_gl_program_uniform_1f_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value_bits),
              "glProgramUniform1f rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value_bits == 0,
              "glProgramUniform1f clears every output after null input");

        check(!express_gpu_gl_program_uniform_1f_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location, &decoded_value_bits),
              "glProgramUniform1f rejects a missing program output");
        check(!express_gpu_gl_program_uniform_1f_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL, &decoded_value_bits),
              "glProgramUniform1f rejects a missing location output");
        check(!express_gpu_gl_program_uniform_1f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location, NULL),
              "glProgramUniform1f rejects a missing value-bits output");
    }

    /* glProgramUniform2f packs GLuint program, signed GLint location and
     * two raw 32-bit GLfloat value representations.
     */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        uint8_t payload[5 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE2345678);
        const int32_t expected_location = INT32_MIN + INT32_C(127);
        const uint32_t expected_value0_bits = UINT32_C(0x80000000);
        const uint32_t expected_value1_bits = UINT32_C(0x7FC23456);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        uint32_t decoded_value1_bits = UINT32_C(0xBBBBBBBB);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0_bits,
            sizeof(expected_value0_bits));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1_bits,
            sizeof(expected_value1_bits));
        memset(payload + header_bytes, 0xF2, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_2f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits),
              "glProgramUniform2f accepts exact unaligned 16-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0_bits == expected_value0_bits &&
                  decoded_value1_bits == expected_value1_bits,
              "glProgramUniform2f preserves program/location order and both exact GLfloat bit patterns");

        check(express_gpu_gl_program_uniform_2f_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0_bits == expected_value0_bits &&
                  decoded_value1_bits == expected_value1_bits,
              "glProgramUniform2f ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        check(!express_gpu_gl_program_uniform_2f_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits),
              "glProgramUniform2f rejects a truncated 16-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0_bits == 0 && decoded_value1_bits == 0,
              "glProgramUniform2f clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        check(!express_gpu_gl_program_uniform_2f_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits),
              "glProgramUniform2f rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0_bits == 0 && decoded_value1_bits == 0,
              "glProgramUniform2f clears every output after null input");

        check(!express_gpu_gl_program_uniform_2f_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location, &decoded_value0_bits,
                  &decoded_value1_bits),
              "glProgramUniform2f rejects a missing program output");
        check(!express_gpu_gl_program_uniform_2f_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL, &decoded_value0_bits,
                  &decoded_value1_bits),
              "glProgramUniform2f rejects a missing location output");
        check(!express_gpu_gl_program_uniform_2f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location, NULL,
                  &decoded_value1_bits),
              "glProgramUniform2f rejects a missing first value-bits output");
        check(!express_gpu_gl_program_uniform_2f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, NULL),
              "glProgramUniform2f rejects a missing second value-bits output");
    }

    /* glProgramUniform3f packs GLuint program, signed GLint location and
     * three raw 32-bit GLfloat value representations.
     */
    {
        const size_t header_bytes = 5 * sizeof(uint32_t);
        uint8_t payload[6 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE3456789);
        const int32_t expected_location = INT32_MIN + INT32_C(139);
        const uint32_t expected_value0_bits = UINT32_C(0x80000000);
        const uint32_t expected_value1_bits = UINT32_C(0x7FC34567);
        const uint32_t expected_value2_bits = UINT32_C(0x7F800000);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        uint32_t decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        uint32_t decoded_value2_bits = UINT32_C(0xCCCCCCCC);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0_bits,
            sizeof(expected_value0_bits));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1_bits,
            sizeof(expected_value1_bits));
        memcpy(payload + 4 * sizeof(uint32_t), &expected_value2_bits,
            sizeof(expected_value2_bits));
        memset(payload + header_bytes, 0xF3, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits),
              "glProgramUniform3f accepts exact unaligned 20-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0_bits == expected_value0_bits &&
                  decoded_value1_bits == expected_value1_bits &&
                  decoded_value2_bits == expected_value2_bits,
              "glProgramUniform3f preserves program/location order and all three exact GLfloat bit patterns");

        check(express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0_bits == expected_value0_bits &&
                  decoded_value1_bits == expected_value1_bits &&
                  decoded_value2_bits == expected_value2_bits,
              "glProgramUniform3f ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        decoded_value2_bits = UINT32_C(0xCCCCCCCC);
        check(!express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits),
              "glProgramUniform3f rejects a truncated 20-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0_bits == 0 && decoded_value1_bits == 0 &&
                  decoded_value2_bits == 0,
              "glProgramUniform3f clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        decoded_value2_bits = UINT32_C(0xCCCCCCCC);
        check(!express_gpu_gl_program_uniform_3f_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits),
              "glProgramUniform3f rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0_bits == 0 && decoded_value1_bits == 0 &&
                  decoded_value2_bits == 0,
              "glProgramUniform3f clears every output after null input");

        check(!express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location, &decoded_value0_bits,
                  &decoded_value1_bits, &decoded_value2_bits),
              "glProgramUniform3f rejects a missing program output");
        check(!express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL, &decoded_value0_bits,
                  &decoded_value1_bits, &decoded_value2_bits),
              "glProgramUniform3f rejects a missing location output");
        check(!express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location, NULL,
                  &decoded_value1_bits, &decoded_value2_bits),
              "glProgramUniform3f rejects a missing first value-bits output");
        check(!express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, NULL, &decoded_value2_bits),
              "glProgramUniform3f rejects a missing second value-bits output");
        check(!express_gpu_gl_program_uniform_3f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits, NULL),
              "glProgramUniform3f rejects a missing third value-bits output");
    }

    /* glProgramUniform4f packs GLuint program, signed GLint location and
     * four raw 32-bit GLfloat value representations.
     */
    {
        const size_t header_bytes = 6 * sizeof(uint32_t);
        uint8_t payload[7 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE456789A);
        const int32_t expected_location = INT32_MIN + INT32_C(251);
        const uint32_t expected_value0_bits = UINT32_C(0x80000000);
        const uint32_t expected_value1_bits = UINT32_C(0x7FC45678);
        const uint32_t expected_value2_bits = UINT32_C(0x7F800000);
        const uint32_t expected_value3_bits = UINT32_C(0xFF800000);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        uint32_t decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        uint32_t decoded_value2_bits = UINT32_C(0xCCCCCCCC);
        uint32_t decoded_value3_bits = UINT32_C(0xDDDDDDDD);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0_bits,
            sizeof(expected_value0_bits));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1_bits,
            sizeof(expected_value1_bits));
        memcpy(payload + 4 * sizeof(uint32_t), &expected_value2_bits,
            sizeof(expected_value2_bits));
        memcpy(payload + 5 * sizeof(uint32_t), &expected_value3_bits,
            sizeof(expected_value3_bits));
        memset(payload + header_bytes, 0xF4, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits, &decoded_value3_bits),
              "glProgramUniform4f accepts exact unaligned 24-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0_bits == expected_value0_bits &&
                  decoded_value1_bits == expected_value1_bits &&
                  decoded_value2_bits == expected_value2_bits &&
                  decoded_value3_bits == expected_value3_bits,
              "glProgramUniform4f preserves program/location order and all four exact GLfloat bit patterns");

        check(express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits, &decoded_value3_bits) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0_bits == expected_value0_bits &&
                  decoded_value1_bits == expected_value1_bits &&
                  decoded_value2_bits == expected_value2_bits &&
                  decoded_value3_bits == expected_value3_bits,
              "glProgramUniform4f ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        decoded_value2_bits = UINT32_C(0xCCCCCCCC);
        decoded_value3_bits = UINT32_C(0xDDDDDDDD);
        check(!express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits, &decoded_value3_bits),
              "glProgramUniform4f rejects a truncated 24-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0_bits == 0 && decoded_value1_bits == 0 &&
                  decoded_value2_bits == 0 && decoded_value3_bits == 0,
              "glProgramUniform4f clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0_bits = UINT32_C(0xAAAAAAAA);
        decoded_value1_bits = UINT32_C(0xBBBBBBBB);
        decoded_value2_bits = UINT32_C(0xCCCCCCCC);
        decoded_value3_bits = UINT32_C(0xDDDDDDDD);
        check(!express_gpu_gl_program_uniform_4f_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits, &decoded_value3_bits),
              "glProgramUniform4f rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0_bits == 0 && decoded_value1_bits == 0 &&
                  decoded_value2_bits == 0 && decoded_value3_bits == 0,
              "glProgramUniform4f clears every output after null input");

        check(!express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location, &decoded_value0_bits,
                  &decoded_value1_bits, &decoded_value2_bits,
                  &decoded_value3_bits),
              "glProgramUniform4f rejects a missing program output");
        check(!express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL, &decoded_value0_bits,
                  &decoded_value1_bits, &decoded_value2_bits,
                  &decoded_value3_bits),
              "glProgramUniform4f rejects a missing location output");
        check(!express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location, NULL,
                  &decoded_value1_bits, &decoded_value2_bits,
                  &decoded_value3_bits),
              "glProgramUniform4f rejects a missing first value-bits output");
        check(!express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, NULL, &decoded_value2_bits,
                  &decoded_value3_bits),
              "glProgramUniform4f rejects a missing second value-bits output");
        check(!express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits, NULL,
                  &decoded_value3_bits),
              "glProgramUniform4f rejects a missing third value-bits output");
        check(!express_gpu_gl_program_uniform_4f_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0_bits, &decoded_value1_bits,
                  &decoded_value2_bits, NULL),
              "glProgramUniform4f rejects a missing fourth value-bits output");
    }

    /* glProgramUniform3ui packs GLuint program, signed GLint location and three unsigned GLuint values. */
    {
        const size_t header_bytes = 5 * sizeof(uint32_t);
        uint8_t payload[6 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(71);
        const uint32_t expected_value0 = UINT32_C(0xF1234567);
        const uint32_t expected_value1 = UINT32_C(0x89ABCDEF);
        const uint32_t expected_value2 = UINT32_C(0xFEDCBA98);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value0 = UINT32_C(0xAAAAAAAA);
        uint32_t decoded_value1 = UINT32_C(0xBBBBBBBB);
        uint32_t decoded_value2 = UINT32_C(0xCCCCCCCC);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0,
            sizeof(expected_value0));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1,
            sizeof(expected_value1));
        memcpy(payload + 4 * sizeof(uint32_t), &expected_value2,
            sizeof(expected_value2));
        memset(payload + header_bytes, 0xD7, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3ui accepts exact unaligned 20-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2,
              "glProgramUniform3ui preserves program/location/unsigned value order and high-bit values");

        check(express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2,
              "glProgramUniform3ui ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = UINT32_C(0xAAAAAAAA);
        decoded_value1 = UINT32_C(0xBBBBBBBB);
        decoded_value2 = UINT32_C(0xCCCCCCCC);
        check(!express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3ui rejects a truncated 20-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0,
              "glProgramUniform3ui clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = UINT32_C(0xAAAAAAAA);
        decoded_value1 = UINT32_C(0xBBBBBBBB);
        decoded_value2 = UINT32_C(0xCCCCCCCC);
        check(!express_gpu_gl_program_uniform_3ui_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3ui rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0,
              "glProgramUniform3ui clears every output after null input");

        check(!express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3ui rejects a missing program output");
        check(!express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3ui rejects a missing location output");
        check(!express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  NULL, &decoded_value1, &decoded_value2),
              "glProgramUniform3ui rejects a missing first value output");
        check(!express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, NULL, &decoded_value2),
              "glProgramUniform3ui rejects a missing second value output");
        check(!express_gpu_gl_program_uniform_3ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, NULL),
              "glProgramUniform3ui rejects a missing third value output");
    }

    /* glProgramUniform2ui packs GLuint program, signed GLint location and two unsigned GLuint values. */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        uint8_t payload[5 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(53);
        const uint32_t expected_value0 = UINT32_C(0xF1234567);
        const uint32_t expected_value1 = UINT32_C(0x89ABCDEF);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        uint32_t decoded_value0 = UINT32_C(0xAAAAAAAA);
        uint32_t decoded_value1 = UINT32_C(0xBBBBBBBB);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0,
            sizeof(expected_value0));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1,
            sizeof(expected_value1));
        memset(payload + header_bytes, 0xC6, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_2ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2ui accepts exact unaligned 16-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1,
              "glProgramUniform2ui preserves program/location/unsigned value order and high-bit values");

        check(express_gpu_gl_program_uniform_2ui_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1,
              "glProgramUniform2ui ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = UINT32_C(0xAAAAAAAA);
        decoded_value1 = UINT32_C(0xBBBBBBBB);
        check(!express_gpu_gl_program_uniform_2ui_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2ui rejects a truncated 16-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0,
              "glProgramUniform2ui clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = UINT32_C(0xAAAAAAAA);
        decoded_value1 = UINT32_C(0xBBBBBBBB);
        check(!express_gpu_gl_program_uniform_2ui_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2ui rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0,
              "glProgramUniform2ui clears every output after null input");

        check(!express_gpu_gl_program_uniform_2ui_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2ui rejects a missing program output");
        check(!express_gpu_gl_program_uniform_2ui_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2ui rejects a missing location output");
        check(!express_gpu_gl_program_uniform_2ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  NULL, &decoded_value1),
              "glProgramUniform2ui rejects a missing first value output");
        check(!express_gpu_gl_program_uniform_2ui_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, NULL),
              "glProgramUniform2ui rejects a missing second value output");
    }

    /* glProgramUniform4i packs GLuint program, signed location and four GLint values. */
    {
        const size_t header_bytes = 6 * sizeof(uint32_t);
        uint8_t payload[7 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xC1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(83);
        const int32_t expected_value0 = INT32_MIN + INT32_C(13);
        const int32_t expected_value1 = -INT32_C(20261211);
        const int32_t expected_value2 = INT32_MAX - INT32_C(29);
        const int32_t expected_value3 = INT32_MIN + INT32_C(7);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        int32_t decoded_value0 = INT32_C(456);
        int32_t decoded_value1 = INT32_C(789);
        int32_t decoded_value2 = INT32_C(999);
        int32_t decoded_value3 = INT32_C(111);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0,
            sizeof(expected_value0));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1,
            sizeof(expected_value1));
        memcpy(payload + 4 * sizeof(uint32_t), &expected_value2,
            sizeof(expected_value2));
        memcpy(payload + 5 * sizeof(uint32_t), &expected_value3,
            sizeof(expected_value3));
        memset(payload + header_bytes, 0xA7, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4i accepts exact unaligned 24-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2 &&
                  decoded_value3 == expected_value3,
              "glProgramUniform4i preserves program/location/value0/value1/value2/value3 order and signed fields");
        check(express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2 &&
                  decoded_value3 == expected_value3,
              "glProgramUniform4i ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = INT32_C(456);
        decoded_value1 = INT32_C(789);
        decoded_value2 = INT32_C(999);
        decoded_value3 = INT32_C(111);
        check(!express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4i rejects a truncated 24-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0 && decoded_value3 == 0,
              "glProgramUniform4i clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = INT32_C(456);
        decoded_value1 = INT32_C(789);
        decoded_value2 = INT32_C(999);
        decoded_value3 = INT32_C(111);
        check(!express_gpu_gl_program_uniform_4i_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4i rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0 && decoded_value3 == 0,
              "glProgramUniform4i clears every output after null input");

        check(!express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4i rejects a missing program output");
        check(!express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL,
                  &decoded_value0, &decoded_value1, &decoded_value2,
                  &decoded_value3),
              "glProgramUniform4i rejects a missing location output");
        check(!express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  NULL, &decoded_value1, &decoded_value2, &decoded_value3),
              "glProgramUniform4i rejects a missing first value output");
        check(!express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, NULL, &decoded_value2, &decoded_value3),
              "glProgramUniform4i rejects a missing second value output");
        check(!express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, NULL, &decoded_value3),
              "glProgramUniform4i rejects a missing third value output");
        check(!express_gpu_gl_program_uniform_4i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2, NULL),
              "glProgramUniform4i rejects a missing fourth value output");
    }

    /* glProgramUniform3i packs GLuint program, signed location and three GLint values. */
    {
        const size_t header_bytes = 5 * sizeof(uint32_t);
        uint8_t payload[6 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xD1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(91);
        const int32_t expected_value0 = INT32_MIN + INT32_C(17);
        const int32_t expected_value1 = -INT32_C(20261211);
        const int32_t expected_value2 = INT32_MAX - INT32_C(33);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        int32_t decoded_value0 = INT32_C(456);
        int32_t decoded_value1 = INT32_C(789);
        int32_t decoded_value2 = INT32_C(999);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0,
            sizeof(expected_value0));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1,
            sizeof(expected_value1));
        memcpy(payload + 4 * sizeof(uint32_t), &expected_value2,
            sizeof(expected_value2));
        memset(payload + header_bytes, 0xB9, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3i accepts exact unaligned 20-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2,
              "glProgramUniform3i preserves program/location/value0/value1/value2 order and signed fields");
        check(express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1 &&
                  decoded_value2 == expected_value2,
              "glProgramUniform3i ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = INT32_C(456);
        decoded_value1 = INT32_C(789);
        decoded_value2 = INT32_C(999);
        check(!express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3i rejects a truncated 20-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0,
              "glProgramUniform3i clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = INT32_C(456);
        decoded_value1 = INT32_C(789);
        decoded_value2 = INT32_C(999);
        check(!express_gpu_gl_program_uniform_3i_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3i rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0 &&
                  decoded_value2 == 0,
              "glProgramUniform3i clears every output after null input");

        check(!express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3i rejects a missing program output");
        check(!express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL,
                  &decoded_value0, &decoded_value1, &decoded_value2),
              "glProgramUniform3i rejects a missing location output");
        check(!express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  NULL, &decoded_value1, &decoded_value2),
              "glProgramUniform3i rejects a missing first value output");
        check(!express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, NULL, &decoded_value2),
              "glProgramUniform3i rejects a missing second value output");
        check(!express_gpu_gl_program_uniform_3i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1, NULL),
              "glProgramUniform3i rejects a missing third value output");
    }

    /* glProgramUniform2i packs GLuint program, signed location and two GLint values. */
    {
        const size_t header_bytes = 4 * sizeof(uint32_t);
        uint8_t payload[5 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xE1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(73);
        const int32_t expected_value0 = INT32_MIN + INT32_C(19);
        const int32_t expected_value1 = INT32_MAX - INT32_C(27);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        int32_t decoded_value0 = INT32_C(456);
        int32_t decoded_value1 = INT32_C(789);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value0,
            sizeof(expected_value0));
        memcpy(payload + 3 * sizeof(uint32_t), &expected_value1,
            sizeof(expected_value1));
        memset(payload + header_bytes, 0xC7, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_2i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2i accepts exact unaligned 16-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1,
              "glProgramUniform2i preserves program/location/value0/value1 order and signed fields");
        check(express_gpu_gl_program_uniform_2i_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value0 == expected_value0 &&
                  decoded_value1 == expected_value1,
              "glProgramUniform2i ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = INT32_C(456);
        decoded_value1 = INT32_C(789);
        check(!express_gpu_gl_program_uniform_2i_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2i rejects a truncated 16-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0,
              "glProgramUniform2i clears every output after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value0 = INT32_C(456);
        decoded_value1 = INT32_C(789);
        check(!express_gpu_gl_program_uniform_2i_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2i rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value0 == 0 && decoded_value1 == 0,
              "glProgramUniform2i clears every output after null input");

        check(!express_gpu_gl_program_uniform_2i_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2i rejects a missing program output");
        check(!express_gpu_gl_program_uniform_2i_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL,
                  &decoded_value0, &decoded_value1),
              "glProgramUniform2i rejects a missing location output");
        check(!express_gpu_gl_program_uniform_2i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  NULL, &decoded_value1),
              "glProgramUniform2i rejects a missing first value output");
        check(!express_gpu_gl_program_uniform_2i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value0, NULL),
              "glProgramUniform2i rejects a missing second value output");
    }

    /* glProgramUniform1i packs GLuint program, signed GLint location/value. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_program = UINT32_C(0xF1234567);
        const int32_t expected_location = INT32_MIN + INT32_C(31);
        const int32_t expected_value = -INT32_C(123456789);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);
        int32_t decoded_location = INT32_C(123);
        int32_t decoded_value = INT32_C(456);

        memcpy(payload, &expected_program, sizeof(expected_program));
        memcpy(payload + sizeof(expected_program), &expected_location,
            sizeof(expected_location));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_value,
            sizeof(expected_value));
        memset(payload + header_bytes, 0xD6, sizeof(uint32_t));
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_program_uniform_1i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value),
              "glProgramUniform1i accepts exact unaligned 12-byte input");
        check(decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value == expected_value,
              "glProgramUniform1i preserves program/location/value order and signed fields");
        check(express_gpu_gl_program_uniform_1i_header_decode(unaligned,
                  sizeof(payload), &decoded_program, &decoded_location,
                  &decoded_value) &&
                  decoded_program == expected_program &&
                  decoded_location == expected_location &&
                  decoded_value == expected_value,
              "glProgramUniform1i ignores unused descriptor tail capacity");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value = INT32_C(456);
        check(!express_gpu_gl_program_uniform_1i_header_decode(unaligned,
                  header_bytes - 1, &decoded_program, &decoded_location,
                  &decoded_value),
              "glProgramUniform1i rejects a truncated 12-byte record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value == 0,
              "glProgramUniform1i clears all decoded fields after truncation");

        decoded_program = UINT32_C(0xFFFFFFFF);
        decoded_location = INT32_C(123);
        decoded_value = INT32_C(456);
        check(!express_gpu_gl_program_uniform_1i_header_decode(NULL,
                  header_bytes, &decoded_program, &decoded_location,
                  &decoded_value),
              "glProgramUniform1i rejects a null record");
        check(decoded_program == 0 && decoded_location == 0 &&
                  decoded_value == 0,
              "glProgramUniform1i clears all decoded fields after null input");

        check(!express_gpu_gl_program_uniform_1i_header_decode(unaligned,
                  header_bytes, NULL, &decoded_location, &decoded_value),
              "glProgramUniform1i rejects a missing program output");
        check(!express_gpu_gl_program_uniform_1i_header_decode(unaligned,
                  header_bytes, &decoded_program, NULL, &decoded_value),
              "glProgramUniform1i rejects a missing location output");
        check(!express_gpu_gl_program_uniform_1i_header_decode(unaligned,
                  header_bytes, &decoded_program, &decoded_location, NULL),
              "glProgramUniform1i rejects a missing value output");
    }

    /* glUseProgramStages packs GLuint pipeline, GLbitfield stages, GLuint program. */
    {
        const size_t header_bytes = 3 * sizeof(uint32_t);
        uint8_t payload[4 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pipeline = UINT32_C(0xF1234567);
        const uint32_t expected_stages = UINT32_C(0xA5C3F00F);
        const uint32_t expected_program = UINT32_C(0x89ABCDEF);
        uint32_t decoded_pipeline = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_stages = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_pipeline, sizeof(expected_pipeline));
        memcpy(payload + sizeof(expected_pipeline), &expected_stages,
            sizeof(expected_stages));
        memcpy(payload + 2 * sizeof(uint32_t), &expected_program,
            sizeof(expected_program));
        payload[header_bytes] = UINT8_C(0xA1);
        payload[header_bytes + 1] = UINT8_C(0xB2);
        payload[header_bytes + 2] = UINT8_C(0xC3);
        payload[header_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_pipeline, &decoded_stages, &decoded_program),
              "glUseProgramStages accepts exact unaligned 12-byte input");
        check(decoded_pipeline == expected_pipeline &&
                  decoded_stages == expected_stages &&
                  decoded_program == expected_program,
              "glUseProgramStages preserves pipeline/stages/program order and all bitfield bits");
        check(express_gpu_gl_three_uint_header_decode(unaligned, sizeof(payload),
                  &decoded_pipeline, &decoded_stages, &decoded_program) &&
                  decoded_pipeline == expected_pipeline &&
                  decoded_stages == expected_stages &&
                  decoded_program == expected_program,
              "glUseProgramStages ignores unused descriptor tail capacity");

        decoded_pipeline = decoded_stages = decoded_program = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_pipeline, &decoded_stages,
                  &decoded_program),
              "glUseProgramStages rejects a truncated 12-byte record");
        check(decoded_pipeline == 0 && decoded_stages == 0 &&
                  decoded_program == 0,
              "glUseProgramStages clears decoded fields after truncation");

        decoded_pipeline = decoded_stages = decoded_program = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_three_uint_header_decode(NULL, header_bytes,
                  &decoded_pipeline, &decoded_stages, &decoded_program),
              "glUseProgramStages rejects a null record");
        check(decoded_pipeline == 0 && decoded_stages == 0 &&
                  decoded_program == 0,
              "glUseProgramStages clears decoded fields after null input");
        check(!express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  NULL, &decoded_stages, &decoded_program),
              "glUseProgramStages rejects a missing pipeline output");
        check(!express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_pipeline, NULL, &decoded_program),
              "glUseProgramStages rejects a missing stages output");
        check(!express_gpu_gl_three_uint_header_decode(unaligned, header_bytes,
                  &decoded_pipeline, &decoded_stages, NULL),
              "glUseProgramStages rejects a missing program output");
    }

    /* glActiveShaderProgram packs GLuint pipeline followed by GLuint program. */
    {
        const size_t header_bytes = 2 * sizeof(uint32_t);
        uint8_t payload[3 * sizeof(uint32_t)] = {0};
        uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
        uint8_t *unaligned = unaligned_storage + 1;
        const uint32_t expected_pipeline = UINT32_C(0xF1234567);
        const uint32_t expected_program = UINT32_C(0x89ABCDEF);
        uint32_t decoded_pipeline = UINT32_C(0xFFFFFFFF);
        uint32_t decoded_program = UINT32_C(0xFFFFFFFF);

        memcpy(payload, &expected_pipeline, sizeof(expected_pipeline));
        memcpy(payload + sizeof(expected_pipeline), &expected_program,
            sizeof(expected_program));
        payload[header_bytes] = UINT8_C(0xA1);
        payload[header_bytes + 1] = UINT8_C(0xB2);
        payload[header_bytes + 2] = UINT8_C(0xC3);
        payload[header_bytes + 3] = UINT8_C(0xD4);
        memcpy(unaligned, payload, sizeof(payload));

        check(express_gpu_gl_two_uint_header_decode(unaligned, header_bytes,
                  &decoded_pipeline, &decoded_program),
              "glActiveShaderProgram accepts exact unaligned 8-byte input");
        check(decoded_pipeline == expected_pipeline &&
                  decoded_program == expected_program,
              "glActiveShaderProgram preserves pipeline/program field order and full values");
        check(express_gpu_gl_two_uint_header_decode(unaligned, sizeof(payload),
                  &decoded_pipeline, &decoded_program) &&
                  decoded_pipeline == expected_pipeline &&
                  decoded_program == expected_program,
              "glActiveShaderProgram ignores unused descriptor tail capacity");

        decoded_pipeline = decoded_program = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(unaligned,
                  header_bytes - 1, &decoded_pipeline, &decoded_program),
              "glActiveShaderProgram rejects a truncated 8-byte record");
        check(decoded_pipeline == 0 && decoded_program == 0,
              "glActiveShaderProgram clears decoded fields after truncation");

        decoded_pipeline = decoded_program = UINT32_C(0xFFFFFFFF);
        check(!express_gpu_gl_two_uint_header_decode(NULL, header_bytes,
                  &decoded_pipeline, &decoded_program),
              "glActiveShaderProgram rejects a null record");
        check(decoded_pipeline == 0 && decoded_program == 0,
              "glActiveShaderProgram clears decoded fields after null input");
        check(!express_gpu_gl_two_uint_header_decode(unaligned, header_bytes,
                  NULL, &decoded_program),
              "glActiveShaderProgram rejects a missing pipeline output");
        check(!express_gpu_gl_two_uint_header_decode(unaligned, header_bytes,
                  &decoded_pipeline, NULL),
              "glActiveShaderProgram rejects a missing program output");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d GL query-payload checks failed\n", failures, checks);
        return 1;
    }
    printf("bounded GL query-payload contract: %d checks passed\n", checks);
    return 0;
}

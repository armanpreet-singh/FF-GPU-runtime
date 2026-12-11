#include "express-gpu/express_gpu_gl_draw_tex_payload.h"

#include <stdint.h>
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
    const size_t required_bytes = 9 * sizeof(uint32_t);
    const int32_t expected_coordinates[5] = {
        INT32_MIN, INT32_C(-1234567), INT32_C(0),
        INT32_C(7654321), INT32_MAX
    };
    const uint32_t expected_texture_bits[4] = {
        UINT32_C(0x80000000), UINT32_C(0x7FC12345),
        UINT32_C(0x7F800000), UINT32_C(0x3F800000)
    };
    uint8_t payload[9 * sizeof(uint32_t)] = {0};
    uint8_t unaligned_storage[sizeof(payload) + 1] = {0};
    uint8_t *unaligned = unaligned_storage + 1;
    int32_t coordinates[5] = {0};
    uint32_t texture_bits[4] = {0};
    size_t i;

    for (i = 0; i < 5; ++i) {
        memcpy(payload + i * sizeof(uint32_t), &expected_coordinates[i],
            sizeof(expected_coordinates[i]));
    }
    for (i = 0; i < 4; ++i) {
        memcpy(payload + (5 + i) * sizeof(uint32_t),
            &expected_texture_bits[i], sizeof(expected_texture_bits[i]));
    }
    memcpy(unaligned, payload, sizeof(payload));

    check(express_gpu_gl_draw_tex_i_payload_layout(unaligned, required_bytes,
              coordinates, texture_bits),
          "DrawTexiOES accepts the complete unaligned fixed record");
    check(memcmp(coordinates, expected_coordinates,
              sizeof(expected_coordinates)) == 0,
          "DrawTexiOES preserves all five signed integer fields");
    check(memcmp(texture_bits, expected_texture_bits,
              sizeof(expected_texture_bits)) == 0,
          "DrawTexiOES preserves raw float bit patterns");

    {
        uint8_t payload_with_tail[sizeof(payload) + sizeof(uint32_t)] = {0};
        memcpy(payload_with_tail, payload, sizeof(payload));
        memset(payload_with_tail + sizeof(payload), 0xA7, sizeof(uint32_t));
        check(express_gpu_gl_draw_tex_i_payload_layout(payload_with_tail,
                  sizeof(payload_with_tail), coordinates, texture_bits),
              "DrawTexiOES ignores descriptor tail capacity");
        check(memcmp(coordinates, expected_coordinates,
                  sizeof(expected_coordinates)) == 0 &&
                  memcmp(texture_bits, expected_texture_bits,
                  sizeof(expected_texture_bits)) == 0,
              "DrawTexiOES decodes only the fixed record fields");
    }

    memset(coordinates, 0x5A, sizeof(coordinates));
    memset(texture_bits, 0x5A, sizeof(texture_bits));
    check(!express_gpu_gl_draw_tex_i_payload_layout(unaligned,
              required_bytes - 1, coordinates, texture_bits),
          "DrawTexiOES rejects a truncated fixed record");
    {
        const int32_t zero_coordinates[5] = {0};
        const uint32_t zero_texture_bits[4] = {0};
        check(memcmp(coordinates, zero_coordinates,
                  sizeof(zero_coordinates)) == 0 &&
                  memcmp(texture_bits, zero_texture_bits,
                  sizeof(zero_texture_bits)) == 0,
              "DrawTexiOES clears outputs after truncated input");
    }

    memset(coordinates, 0x5A, sizeof(coordinates));
    memset(texture_bits, 0x5A, sizeof(texture_bits));
    check(!express_gpu_gl_draw_tex_i_payload_layout(NULL, required_bytes,
              coordinates, texture_bits),
          "DrawTexiOES rejects a null payload");
    {
        const int32_t zero_coordinates[5] = {0};
        const uint32_t zero_texture_bits[4] = {0};
        check(memcmp(coordinates, zero_coordinates,
                  sizeof(zero_coordinates)) == 0 &&
                  memcmp(texture_bits, zero_texture_bits,
                  sizeof(zero_texture_bits)) == 0,
              "DrawTexiOES clears outputs after null input");
    }

    check(!express_gpu_gl_draw_tex_i_payload_layout(unaligned, required_bytes,
              NULL, texture_bits),
          "DrawTexiOES rejects missing integer output storage");
    check(!express_gpu_gl_draw_tex_i_payload_layout(unaligned, required_bytes,
              coordinates, NULL),
          "DrawTexiOES rejects missing float-bit output storage");

    if (failures != 0) {
        fprintf(stderr, "%d/%d DrawTexiOES payload checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded DrawTexiOES payload contract: %d checks passed\n", checks);
    return 0;
}

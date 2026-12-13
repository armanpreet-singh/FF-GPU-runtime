#include "express-gpu/express_gpu_gl_static_values_payload.h"

#include <stdint.h>
#include <stdio.h>

static int failures;

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL:%d: %s\\n", __LINE__, #condition); \
        failures++; \
    } \
} while (0)

int main(void)
{
    const size_t extra_bytes = (size_t)512u * 100u + 400u;
    const size_t static_values_bytes = 640u;
    const size_t expected_payload_bytes = static_values_bytes + extra_bytes;
    size_t payload_bytes = 99u;
    size_t copy_bytes = 99u;

    CHECK(express_gpu_gl_static_values_payload_size(static_values_bytes,
        &payload_bytes));
    CHECK(payload_bytes == expected_payload_bytes);

    CHECK(!express_gpu_gl_static_values_payload_size(0u, &payload_bytes));
    CHECK(payload_bytes == 0u);
    CHECK(!express_gpu_gl_static_values_payload_size(SIZE_MAX, &payload_bytes));
    CHECK(payload_bytes == 0u);
    CHECK(!express_gpu_gl_static_values_payload_size(static_values_bytes, NULL));

    CHECK(express_gpu_gl_static_values_copy_size(128u,
        expected_payload_bytes, &copy_bytes));
    CHECK(copy_bytes == 128u);

    CHECK(express_gpu_gl_static_values_copy_size(expected_payload_bytes,
        expected_payload_bytes, &copy_bytes));
    CHECK(copy_bytes == expected_payload_bytes);

    CHECK(express_gpu_gl_static_values_copy_size(expected_payload_bytes + 1u,
        expected_payload_bytes, &copy_bytes));
    CHECK(copy_bytes == expected_payload_bytes);

    CHECK(!express_gpu_gl_static_values_copy_size(0u,
        expected_payload_bytes, &copy_bytes));
    CHECK(copy_bytes == 0u);
    CHECK(!express_gpu_gl_static_values_copy_size(1u, 0u, &copy_bytes));
    CHECK(copy_bytes == 0u);
    CHECK(!express_gpu_gl_static_values_copy_size(1u,
        expected_payload_bytes, NULL));

    if (failures != 0) {
        fprintf(stderr, "%d static-values payload contract check(s) failed\\n",
            failures);
        return 1;
    }

    puts("static-values payload contract checks passed");
    return 0;
}

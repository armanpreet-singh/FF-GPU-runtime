#include "express-gpu/express_gpu_gl_program_data_snapshot.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>

static int failures;

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL:%d: %s\n", __LINE__, #condition); \
        failures++; \
    } \
} while (0)

static void expect_invalid(int32_t uniforms, int32_t attributes,
    int32_t blocks, int32_t uniform_name, int32_t attribute_name,
    int32_t block_name)
{
    size_t name_capacity = 123u;
    size_t allocation_bytes = 456u;
    CHECK(!express_gpu_gl_program_data_snapshot_size(uniforms, attributes,
        blocks, uniform_name, attribute_name, block_name, &name_capacity,
        &allocation_bytes));
    CHECK(name_capacity == 0u);
    CHECK(allocation_bytes == 0u);
}

int main(void)
{
    size_t name_capacity = 0;
    size_t allocation_bytes = 0;

    CHECK(express_gpu_gl_program_data_snapshot_size(0, 0, 0, 0, 0, 0,
        &name_capacity, &allocation_bytes));
    CHECK(name_capacity == 1u);
    CHECK(allocation_bytes == 41u);

    CHECK(express_gpu_gl_program_data_snapshot_size(1, 1, 1, 8, 16, 4,
        &name_capacity, &allocation_bytes));
    CHECK(name_capacity == 17u);
    CHECK(allocation_bytes == 156u);

    CHECK(express_gpu_gl_program_data_snapshot_size(2, 0, 1, 0, 0, 32,
        &name_capacity, &allocation_bytes));
    CHECK(name_capacity == 33u);
    CHECK(allocation_bytes == 3u * (4u * sizeof(int32_t) + 33u) +
        10u * sizeof(int32_t) + 33u);

    expect_invalid(-1, 0, 0, 0, 0, 0);
    expect_invalid(0, -1, 0, 0, 0, 0);
    expect_invalid(0, 0, -1, 0, 0, 0);
    expect_invalid(0, 0, 0, -1, 0, 0);
    expect_invalid(0, 0, 0, 0, -1, 0);
    expect_invalid(0, 0, 0, 0, 0, -1);
    expect_invalid(INT32_MAX, INT32_MAX, INT32_MAX, 0, 0, 0);
    expect_invalid(0, 0, 0, INT_MAX, 0, 0);

    name_capacity = 12u;
    allocation_bytes = 34u;
    CHECK(!express_gpu_gl_program_data_snapshot_size(0, 0, 0, 0, 0, 0,
        NULL, &allocation_bytes));
    CHECK(allocation_bytes == 0u);
    name_capacity = 12u;
    CHECK(!express_gpu_gl_program_data_snapshot_size(0, 0, 0, 0, 0, 0,
        &name_capacity, NULL));
    CHECK(name_capacity == 0u);

    allocation_bytes = 99u;
    CHECK(express_gpu_gl_program_data_readback_bytes(100u, 99, &allocation_bytes));
    CHECK(allocation_bytes == 99u);
    CHECK(express_gpu_gl_program_data_readback_bytes(100u, 100, &allocation_bytes));
    CHECK(allocation_bytes == 100u);
    CHECK(!express_gpu_gl_program_data_readback_bytes(100u, 101, &allocation_bytes));
    CHECK(allocation_bytes == 0u);
    CHECK(!express_gpu_gl_program_data_readback_bytes(100u, 0, &allocation_bytes));
    CHECK(allocation_bytes == 0u);
    CHECK(!express_gpu_gl_program_data_readback_bytes(100u, -1, &allocation_bytes));
    CHECK(allocation_bytes == 0u);
    CHECK(!express_gpu_gl_program_data_readback_bytes(0u, 1, &allocation_bytes));
    CHECK(allocation_bytes == 0u);
    CHECK(!express_gpu_gl_program_data_readback_bytes(100u, 1, NULL));

    if (failures != 0) {
        fprintf(stderr, "%d program-data snapshot size check(s) failed\n",
            failures);
        return 1;
    }

    puts("program-data snapshot size checks passed");
    return 0;
}

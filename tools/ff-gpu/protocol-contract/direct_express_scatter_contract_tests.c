#include "direct-express/direct_express_sg.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        ++failures;
    }
}

static void check_bytes(const unsigned char *actual, const char *expected,
                        size_t length, const char *name)
{
    if (memcmp(actual, expected, length) != 0)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        ++failures;
    }
}

int main(void)
{
    unsigned char first[] = "abc";
    unsigned char second[] = "defg";
    unsigned char third[] = "h";
    unsigned char output[8] = {0};
    const unsigned char replacement[] = "WXYZ";
    size_t total = 0;
    Scatter_Data segments[] = {
        {first, 3}, {NULL, 0}, {second, 4}, {third, 1},
    };

    check(direct_express_descriptor_shape_valid(0, 1, 1),
          "header direction requires one in segment");
    check(!direct_express_descriptor_shape_valid(1, 1, 1),
          "header rejects mixed directions");
    check(!direct_express_descriptor_shape_valid(0, 2, 1),
          "header rejects multiple in segments");
    check(direct_express_descriptor_shape_valid(1, 0, 0),
          "parameter accepts one out segment");
    check(direct_express_descriptor_shape_valid(4, 0, 0),
          "parameter accepts multiple out segments");
    check(!direct_express_descriptor_shape_valid(0, 0, 0),
          "parameter rejects empty descriptor");
    check(!direct_express_descriptor_shape_valid(1, 1, 0),
          "parameter rejects mixed directions");
    check(!direct_express_descriptor_shape_valid(1, 0, 2),
          "descriptor role must be explicit");

    check(direct_express_sg_total(segments, 4, &total) == DIRECT_EXPRESS_SG_OK,
          "scatter total succeeds");
    check(total == 8, "scatter total counts every segment");
    check(direct_express_sg_copy(segments, 4, 1, output, 6, 1) ==
              DIRECT_EXPRESS_SG_OK,
          "guest-to-host copy spans segments and skips empty segments");
    check_bytes(output, "bcdefg", 6, "guest-to-host byte order");

    check(direct_express_sg_copy(segments, 4, 2, (void *)replacement, 4, 0) ==
              DIRECT_EXPRESS_SG_OK,
          "host-to-guest copy spans segments");
    check_bytes(first, "abW", 3, "host-to-guest first segment");
    check_bytes(second, "XYZg", 4, "host-to-guest second segment");

    memset(output, 0x5a, sizeof(output));
    check(direct_express_sg_copy(segments, 4, 7, output, 2, 1) ==
              DIRECT_EXPRESS_SG_ERROR_RANGE,
          "out-of-range read is rejected");
    check(output[0] == 0x5a && output[1] == 0x5a,
          "out-of-range request copies no partial bytes");
    check(direct_express_sg_copy(segments, 4, 0, output, 1, 2) ==
              DIRECT_EXPRESS_SG_ERROR_ARGUMENT,
          "invalid transfer direction is rejected");
    check(direct_express_sg_copy(segments, 4, 0, NULL, 1, 1) ==
              DIRECT_EXPRESS_SG_ERROR_ARGUMENT,
          "missing host buffer is rejected");
    check(direct_express_sg_copy(NULL, 4, 0, output, 1, 1) ==
              DIRECT_EXPRESS_SG_ERROR_ARGUMENT,
          "missing scatter list is rejected");
    check(direct_express_sg_copy(segments, 0, 0, output, 1, 1) ==
              DIRECT_EXPRESS_SG_ERROR_ARGUMENT,
          "empty scatter list is rejected");
    check(direct_express_sg_copy(segments, 4, 8, NULL, 0, 1) ==
              DIRECT_EXPRESS_SG_OK,
          "empty range at end is accepted");

    {
        Scatter_Data invalid[] = {{NULL, 1}};
        check(direct_express_sg_total(invalid, 1, &total) ==
                  DIRECT_EXPRESS_SG_ERROR_SEGMENT,
              "non-empty null segment is rejected");
    }
    {
        unsigned char byte = 0;
        Scatter_Data overflow[] = {{&byte, SIZE_MAX}, {&byte, 1}};
        check(direct_express_sg_total(overflow, 2, &total) ==
                  DIRECT_EXPRESS_SG_ERROR_OVERFLOW,
              "scatter length addition overflow is rejected");
    }
    {
        Scatter_Data null_marker[] = {{NULL, 0}};
        check(direct_express_sg_total(null_marker, 1, &total) ==
                  DIRECT_EXPRESS_SG_OK && total == 0,
              "zero-length null-pointer marker is valid");
        check(direct_express_sg_copy(null_marker, 1, 0, NULL, 0, 1) ==
                  DIRECT_EXPRESS_SG_OK,
              "zero-length null-pointer marker can be represented");
    }

    if (failures != 0)
    {
        fprintf(stderr, "%d direct-express scatter contract check(s) failed\n",
                failures);
        return 1;
    }
    puts("Direct Express host descriptor-direction and scatter/gather checks passed.");
    return 0;
}

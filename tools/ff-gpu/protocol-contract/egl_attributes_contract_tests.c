#include "express-gpu/express_gpu_egl_attributes.h"

#include <stdio.h>
#include <string.h>

#define EGL_NONE_VALUE ((int32_t)0x3038)

static int failures;
static int checks;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static int parse(const void *data, size_t available, size_t *size)
{
    return express_gpu_egl_int_attrib_list_size(
        data, available, EGL_NONE_VALUE, size);
}

int main(void)
{
    const int32_t empty[] = { EGL_NONE_VALUE };
    const int32_t one_pair[] = { 0x3057, 640, EGL_NONE_VALUE };
    const int32_t two_pairs[] = {
        0x3057, 640, 0x3056, 480, EGL_NONE_VALUE
    };
    const int32_t missing_terminator[] = { 0x3057, 640 };
    const int32_t missing_value[] = { 0x3057, EGL_NONE_VALUE };
    const int32_t terminator_as_value[] = { 0x3057, EGL_NONE_VALUE, 0x3056, 480 };
    const int32_t trailing_data[] = { 0x3057, 640, EGL_NONE_VALUE, 0x3056 };
    unsigned char unaligned[sizeof(two_pairs) + 1];
    size_t size = 99;

    check(!parse(NULL, sizeof(empty), &size),
          "NULL list is rejected");
    check(size == 0, "NULL list clears output length");

    size = 99;
    check(!parse(empty, sizeof(empty), NULL),
          "NULL output length is rejected");

    size = 99;
    check(!parse(empty, sizeof(int32_t) - 1, &size),
          "truncated first entry is rejected");
    check(size == 0, "truncated input clears output length");

    size = 0;
    check(parse(empty, sizeof(empty), &size),
          "empty attribute list is accepted");
    check(size == sizeof(empty), "empty list reports terminator size");

    size = 0;
    check(parse(one_pair, sizeof(one_pair), &size),
          "one complete attribute/value pair is accepted");
    check(size == sizeof(one_pair), "one pair reports exact byte length");

    size = 0;
    check(parse(two_pairs, sizeof(two_pairs), &size),
          "multiple complete pairs are accepted");
    check(size == sizeof(two_pairs), "multiple pairs report exact byte length");

    size = 0;
    check(!parse(missing_terminator, sizeof(missing_terminator), &size),
          "unterminated list is rejected");

    size = 0;
    check(!parse(missing_value, sizeof(missing_value), &size),
          "terminator after an unpaired attribute is rejected");

    size = 0;
    check(!parse(terminator_as_value, sizeof(terminator_as_value), &size),
          "terminator cannot occupy a value slot");

    size = 0;
    check(parse(trailing_data, sizeof(trailing_data), &size),
          "bytes after a terminator do not extend the parsed list");
    check(size == 3 * sizeof(int32_t),
          "length stops at first terminator");

    memcpy(unaligned + 1, two_pairs, sizeof(two_pairs));
    size = 0;
    check(parse(unaligned + 1, sizeof(two_pairs), &size),
          "unaligned input is parsed safely");
    check(size == sizeof(two_pairs), "unaligned input returns exact length");

    if (failures != 0) {
        fprintf(stderr, "%d/%d EGL attribute-list checks failed\n",
                failures, checks);
        return 1;
    }

    printf("bounded EGLint attribute-list contract: %d checks passed\n", checks);
    return 0;
}

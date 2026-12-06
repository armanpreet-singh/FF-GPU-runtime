#include "express-gpu/express_gpu_gl_string_payload.h"

#include <stdio.h>
#include <string.h>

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

int main(void)
{
    static const unsigned char cstrings[] = {
        'a', 'l', 'p', 'h', 'a', '\0', '\0', 'o', 'k', '\0', 'x'
    };
    static const unsigned char missing_nul[] = { 'n', 'o', 't', 'e', 'r', 'm' };
    unsigned char unaligned[sizeof(cstrings) + 1];
    const char *strings[3] = { NULL, NULL, NULL };
    size_t encoded = 99;

    check(express_gpu_gl_cstring_array_size(cstrings, sizeof(cstrings), 3, &encoded),
          "three bounded C strings are accepted");
    check(encoded == 10, "C string array stops after requested strings");
    check(!express_gpu_gl_cstring_array_size(missing_nul, sizeof(missing_nul), 1, &encoded),
          "unterminated C string is rejected");
    check(encoded == 0, "failed C string parse clears encoded size");
    check(!express_gpu_gl_cstring_array_size(cstrings, sizeof(cstrings), -1, &encoded),
          "negative C string count is rejected");
    check(express_gpu_gl_cstring_array_size(NULL, 0, 0, &encoded) && encoded == 0,
          "empty C string array accepts empty storage");
    check(express_gpu_gl_parse_cstring_array(cstrings, sizeof(cstrings), 3,
              strings, 3, &encoded), "C string pointer array is populated");
    check(strcmp(strings[0], "alpha") == 0 && strcmp(strings[1], "") == 0 &&
              strcmp(strings[2], "ok") == 0,
          "C string pointers refer to expected bounded strings");
    check(!express_gpu_gl_parse_cstring_array(cstrings, sizeof(cstrings), 3,
              strings, 2, &encoded), "short C string output capacity is rejected");

    memcpy(unaligned + 1, cstrings, sizeof(cstrings));
    check(express_gpu_gl_parse_cstring_array(unaligned + 1, sizeof(cstrings), 3,
              strings, 3, &encoded), "unaligned packed C strings are accepted");

    {
        unsigned char packed[sizeof(int32_t) * 2 + 6];
        const int32_t source_lengths[2] = { 3, -1 };
        int32_t copied_lengths[2] = { 0, 0 };
        const char *copied_strings[2] = { NULL, NULL };
        char storage[7];
        size_t storage_size = 0;

        memcpy(packed, source_lengths, sizeof(source_lengths));
        memcpy(packed + sizeof(source_lengths), "abcxy\0", 6);
        check(express_gpu_gl_length_prefixed_string_array_sizes(
                  packed, sizeof(packed), 2, &encoded, &storage_size),
              "explicit and NUL-terminated shader strings are accepted");
        check(encoded == sizeof(packed), "length-prefixed parser consumes exact payload");
        check(storage_size == sizeof(storage),
              "storage size includes one terminator per string");
        check(express_gpu_gl_copy_length_prefixed_string_array(
                  packed, sizeof(packed), 2, copied_lengths, 2,
                  copied_strings, 2, storage, sizeof(storage), &encoded),
              "length-prefixed strings are copied into safe storage");
        check(copied_lengths[0] == 3 && copied_lengths[1] == 2,
              "negative length is normalized to bounded string length");
        check(strcmp(copied_strings[0], "abc") == 0 &&
                  strcmp(copied_strings[1], "xy") == 0,
              "copied shader strings are NUL terminated");
        check(storage[3] == '\0' && storage[6] == '\0',
              "each copied shader string has its own terminator");
        check(!express_gpu_gl_copy_length_prefixed_string_array(
                  packed, sizeof(packed), 2, copied_lengths, 1,
                  copied_strings, 2, storage, sizeof(storage), &encoded),
              "short shader length output capacity is rejected");
        check(!express_gpu_gl_copy_length_prefixed_string_array(
                  packed, sizeof(packed), 2, copied_lengths, 2,
                  copied_strings, 2, storage, sizeof(storage) - 1, &encoded),
              "short shader storage is rejected");
    }

    {
        unsigned char bad_lengths[sizeof(int32_t)] = { 0 };
        int32_t length = 8;
        size_t storage_size = 0;

        memcpy(bad_lengths, &length, sizeof(length));
        check(!express_gpu_gl_length_prefixed_string_array_sizes(
                  bad_lengths, sizeof(bad_lengths), 1, &encoded, &storage_size),
              "truncated explicit-length shader data is rejected");
        length = -1;
        memcpy(bad_lengths, &length, sizeof(length));
        check(!express_gpu_gl_length_prefixed_string_array_sizes(
                  bad_lengths, sizeof(bad_lengths), 1, &encoded, &storage_size),
              "missing NUL for negative shader length is rejected");
        check(!express_gpu_gl_length_prefixed_string_array_sizes(
                  bad_lengths, sizeof(bad_lengths), -1, &encoded, &storage_size),
              "negative shader string count is rejected");
        check(express_gpu_gl_length_prefixed_string_array_sizes(
                  NULL, 0, 0, &encoded, &storage_size) &&
                  encoded == 0 && storage_size == 0,
              "empty shader string array accepts empty storage");
    }

    {
        static const unsigned char uniform_name[] = {
            'u', 'C', 'o', 'l', 'o', 'r', '\0'
        };
        static const unsigned char empty_name[] = { '\0' };
        static const unsigned char unterminated_name[] = {
            'u', 'C', 'o', 'l', 'o', 'r'
        };
        const char *single_name[1] = { NULL };

        check(express_gpu_gl_cstring_array_size(uniform_name,
                  sizeof(uniform_name), 1, &encoded) &&
                  encoded == sizeof(uniform_name),
              "single GL program lookup name accepts its exact NUL-terminated payload");
        check(express_gpu_gl_parse_cstring_array(uniform_name,
                  sizeof(uniform_name), 1, single_name, 1, &encoded) &&
                  strcmp(single_name[0], "uColor") == 0,
              "single GL program lookup name resolves to the expected string");
        check(express_gpu_gl_cstring_array_size(empty_name,
                  sizeof(empty_name), 1, &encoded) && encoded == 1,
              "empty GL program lookup name remains a valid bounded C string");
        check(!express_gpu_gl_cstring_array_size(unterminated_name,
                  sizeof(unterminated_name), 1, &encoded) && encoded == 0,
              "unterminated GL program lookup name is rejected");
        check(!express_gpu_gl_parse_cstring_array(uniform_name,
                  sizeof(uniform_name), 1, single_name, 0, &encoded),
              "GL program lookup name rejects missing pointer-array capacity");
    }

    {
        char output[16];
        size_t written = 0;

        check(express_gpu_gl_copy_cstring_result("OpenGL 4.6", output,
                  sizeof(output), &written),
              "host GL string is copied into a bounded result area");
        check(strcmp(output, "OpenGL 4.6") == 0 && written == 11,
              "bounded host GL string includes its terminating NUL");

        check(express_gpu_gl_copy_cstring_result("abcdef", output, 5, &written),
              "long host GL string is safely truncated to output capacity");
        check(strcmp(output, "abcd") == 0 && written == 5,
              "truncated host GL string remains NUL terminated");

        check(express_gpu_gl_copy_cstring_result(NULL, output, sizeof(output), &written) &&
                  output[0] == '\0' && written == 1,
              "NULL host GL string becomes an empty terminated result");

        check(!express_gpu_gl_copy_cstring_result("x", NULL, sizeof(output), &written),
              "missing destination buffer is rejected");
        check(!express_gpu_gl_copy_cstring_result("x", output, 0, &written),
              "zero destination capacity is rejected");
        check(!express_gpu_gl_copy_cstring_result("x", output, sizeof(output), NULL),
              "missing written-byte output is rejected");
    }

    if (failures != 0) {
        fprintf(stderr, "%d/%d GL string-payload checks failed\n", failures, checks);
        return 1;
    }
    printf("bounded GL string-payload contract: %d checks passed\n", checks);
    return 0;
}

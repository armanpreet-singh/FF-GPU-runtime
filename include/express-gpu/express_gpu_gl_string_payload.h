#ifndef EXPRESS_GPU_GL_STRING_PAYLOAD_H
#define EXPRESS_GPU_GL_STRING_PAYLOAD_H

#include <stddef.h>
#include <stdint.h>

/* Validate exactly count NUL-terminated strings inside a bounded byte range. */
int express_gpu_gl_cstring_array_size(
    const void *data,
    size_t available_bytes,
    int32_t count,
    size_t *encoded_size);

/* Validate and expose pointers to a bounded array of NUL-terminated strings. */
int express_gpu_gl_parse_cstring_array(
    const void *data,
    size_t available_bytes,
    int32_t count,
    const char **strings,
    size_t strings_capacity,
    size_t *encoded_size);

/*
 * Validate the packed GL shader-source layout: count int32 lengths followed by
 * each string's bytes. Negative lengths use a bounded NUL terminator and are
 * normalized to the resulting byte length for the existing host translator.
 */
int express_gpu_gl_length_prefixed_string_array_sizes(
    const void *data,
    size_t available_bytes,
    int32_t count,
    size_t *encoded_size,
    size_t *storage_size);

/*
 * Copy validated strings into caller-owned NUL-terminated storage. The lengths
 * and pointer arrays receive count entries; the caller owns all three outputs.
 */
int express_gpu_gl_copy_length_prefixed_string_array(
    const void *data,
    size_t available_bytes,
    int32_t count,
    int32_t *lengths,
    size_t lengths_capacity,
    const char **strings,
    size_t strings_capacity,
    char *storage,
    size_t storage_capacity,
    size_t *encoded_size);

/* Copy a host GL string into a fixed result area and always terminate it.
 * A NULL source is treated as an empty string. Reads stop at NUL or at
 * destination_capacity - 1, whichever comes first.
 */
int express_gpu_gl_copy_cstring_result(const char *source,
    char *destination, size_t destination_capacity, size_t *written_bytes);
#endif

#include "express-gpu/express_gpu_gl_string_payload.h"

#include <string.h>

int express_gpu_gl_cstring_array_size(
    const void *data,
    size_t available_bytes,
    int32_t count,
    size_t *encoded_size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    size_t offset = 0;

    if (encoded_size == NULL) {
        return 0;
    }
    *encoded_size = 0;

    if (count < 0) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }
    if (bytes == NULL || (size_t)count > available_bytes) {
        return 0;
    }

    for (int32_t i = 0; i < count; ++i) {
        const unsigned char *terminator = (const unsigned char *)memchr(
            bytes + offset, '\0', available_bytes - offset);
        if (terminator == NULL) {
            return 0;
        }
        offset = (size_t)(terminator - bytes) + 1;
    }

    *encoded_size = offset;
    return 1;
}

int express_gpu_gl_parse_cstring_array(
    const void *data,
    size_t available_bytes,
    int32_t count,
    const char **strings,
    size_t strings_capacity,
    size_t *encoded_size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    size_t parsed_size = 0;
    size_t offset = 0;

    if (encoded_size == NULL) {
        return 0;
    }
    *encoded_size = 0;

    if (!express_gpu_gl_cstring_array_size(
            data, available_bytes, count, &parsed_size)) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }
    if (strings == NULL || (size_t)count > strings_capacity) {
        return 0;
    }

    for (int32_t i = 0; i < count; ++i) {
        const unsigned char *terminator = (const unsigned char *)memchr(
            bytes + offset, '\0', available_bytes - offset);
        strings[i] = (const char *)(bytes + offset);
        offset = (size_t)(terminator - bytes) + 1;
    }

    *encoded_size = parsed_size;
    return 1;
}

int express_gpu_gl_length_prefixed_string_array_sizes(
    const void *data,
    size_t available_bytes,
    int32_t count,
    size_t *encoded_size,
    size_t *storage_size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    size_t offset;
    size_t output_size = 0;

    if (encoded_size == NULL || storage_size == NULL) {
        return 0;
    }
    *encoded_size = 0;
    *storage_size = 0;

    if (count < 0) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }
    if (bytes == NULL ||
        (size_t)count > available_bytes / sizeof(int32_t)) {
        return 0;
    }

    offset = (size_t)count * sizeof(int32_t);
    for (int32_t i = 0; i < count; ++i) {
        int32_t length;
        size_t source_length;

        memcpy(&length, bytes + (size_t)i * sizeof(length), sizeof(length));
        if (length >= 0) {
            source_length = (size_t)length;
            if (source_length > available_bytes - offset) {
                return 0;
            }
            offset += source_length;
        } else {
            const unsigned char *terminator = (const unsigned char *)memchr(
                bytes + offset, '\0', available_bytes - offset);
            if (terminator == NULL) {
                return 0;
            }
            source_length = (size_t)(terminator - (bytes + offset));
            offset += source_length + 1;
        }

        if (source_length > (size_t)INT32_MAX ||
            output_size > (size_t)-1 - source_length - 1) {
            return 0;
        }
        output_size += source_length + 1;
    }

    *encoded_size = offset;
    *storage_size = output_size;
    return 1;
}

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
    size_t *encoded_size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    size_t required_encoded = 0;
    size_t required_storage = 0;
    size_t input_offset;
    size_t output_offset = 0;

    if (encoded_size == NULL) {
        return 0;
    }
    *encoded_size = 0;

    if (!express_gpu_gl_length_prefixed_string_array_sizes(
            data, available_bytes, count, &required_encoded,
            &required_storage)) {
        return 0;
    }
    if (count == 0) {
        return 1;
    }
    if (lengths == NULL || strings == NULL || storage == NULL ||
        (size_t)count > lengths_capacity ||
        (size_t)count > strings_capacity ||
        required_storage > storage_capacity) {
        return 0;
    }

    input_offset = (size_t)count * sizeof(int32_t);
    for (int32_t i = 0; i < count; ++i) {
        int32_t length;
        size_t source_length;
        size_t input_advance;

        memcpy(&length, bytes + (size_t)i * sizeof(length), sizeof(length));
        if (length >= 0) {
            source_length = (size_t)length;
            input_advance = source_length;
        } else {
            const unsigned char *terminator = (const unsigned char *)memchr(
                bytes + input_offset, '\0', available_bytes - input_offset);
            source_length = (size_t)(terminator - (bytes + input_offset));
            input_advance = source_length + 1;
        }

        lengths[i] = (int32_t)source_length;
        strings[i] = storage + output_offset;
        if (source_length != 0) {
            memcpy(storage + output_offset, bytes + input_offset, source_length);
        }
        storage[output_offset + source_length] = '\0';

        input_offset += input_advance;
        output_offset += source_length + 1;
    }

    *encoded_size = required_encoded;
    return 1;
}

int express_gpu_gl_copy_cstring_result(const char *source,
    char *destination, size_t destination_capacity, size_t *written_bytes)
{
    size_t copied = 0;

    if (written_bytes == NULL) return 0;
    *written_bytes = 0;
    if (destination == NULL || destination_capacity == 0) return 0;

    destination[0] = '\0';
    if (source == NULL) {
        *written_bytes = 1;
        return 1;
    }

    while (copied < destination_capacity - 1 && source[copied] != '\0') {
        destination[copied] = source[copied];
        ++copied;
    }
    destination[copied] = '\0';
    *written_bytes = copied + 1;
    return 1;
}

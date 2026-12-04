#include "express-gpu/express_gpu_egl_attributes.h"

#include <string.h>

int express_gpu_egl_int_attrib_list_size(
    const void *data,
    size_t available_bytes,
    int32_t terminator,
    size_t *list_size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    size_t offset = 0;
    size_t value_count = 0;

    if (list_size == NULL) {
        return 0;
    }
    *list_size = 0;

    if (bytes == NULL) {
        return 0;
    }

    while (available_bytes - offset >= sizeof(int32_t)) {
        int32_t value;

        memcpy(&value, bytes + offset, sizeof(value));
        offset += sizeof(value);

        if (value == terminator) {
            if ((value_count & 1u) != 0) {
                return 0;
            }
            *list_size = offset;
            return 1;
        }

        ++value_count;
    }

    return 0;
}

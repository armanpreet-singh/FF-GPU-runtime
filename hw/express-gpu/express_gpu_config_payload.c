#include "express-gpu/express_gpu_config_payload.h"

#include <stdlib.h>
#include <string.h>

void *express_gpu_config_payload_copy(const void *source, size_t size)
{
    void *copy;

    if (source == NULL || size == 0) {
        return NULL;
    }

    copy = malloc(size);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, source, size);
    return copy;
}

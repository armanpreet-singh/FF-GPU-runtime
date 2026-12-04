#ifndef EXPRESS_GPU_CONFIG_PAYLOAD_H
#define EXPRESS_GPU_CONFIG_PAYLOAD_H

#include <stddef.h>

/*
 * Make a caller-owned copy of an opaque config payload.
 * The returned allocation uses malloc() and must be released with free().
 * Returns NULL when source is NULL, size is zero, or allocation fails.
 */
void *express_gpu_config_payload_copy(const void *source, size_t size);

#endif

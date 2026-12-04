#ifndef EXPRESS_GPU_EGL_ATTRIBUTES_H
#define EXPRESS_GPU_EGL_ATTRIBUTES_H

#include <stddef.h>
#include <stdint.h>

/*
 * Validate a bounded EGLint attribute/value list and return its byte length.
 * The list must contain complete key/value pairs followed by the terminator.
 * Reads are performed with memcpy so the source need not be naturally aligned.
 *
 * Returns 1 on success and 0 for NULL arguments, truncation, a missing
 * terminator, or a terminator that appears where an attribute value is due.
 * On failure, *list_size is reset to zero.
 */
int express_gpu_egl_int_attrib_list_size(
    const void *data,
    size_t available_bytes,
    int32_t terminator,
    size_t *list_size);

#endif

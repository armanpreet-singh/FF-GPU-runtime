#ifndef EXPRESS_GPU_GL_STRING_PAYLOAD_H
#define EXPRESS_GPU_GL_STRING_PAYLOAD_H
#include <stddef.h>
#include <stdint.h>
/* Validate and optionally expose exactly count NUL-terminated strings. */
int express_gpu_gl_cstring_array_size(const void *, size_t, int32_t, size_t *);
int express_gpu_gl_parse_cstring_array(const void *, size_t, int32_t, const char **, size_t, size_t *);
/* The shader layout is count int32 lengths followed by corresponding bytes.
 * Negative lengths are terminated within the bounded payload and normalized. */
int express_gpu_gl_length_prefixed_string_array_sizes(const void *, size_t, int32_t, size_t *, size_t *);
int express_gpu_gl_copy_length_prefixed_string_array(const void *, size_t, int32_t, int32_t *, size_t, const char **, size_t, char *, size_t, size_t *);
#endif

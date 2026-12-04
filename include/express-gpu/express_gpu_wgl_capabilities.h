#ifndef EXPRESS_GPU_WGL_CAPABILITIES_H
#define EXPRESS_GPU_WGL_CAPABILITIES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Reject NULL and the documented 1, 2, 3 and -1 WGL proc sentinels. */
int express_gpu_wgl_proc_address_is_valid(uintptr_t address);

/* Exact, case-sensitive token match in a whitespace-delimited WGL string. */
int express_gpu_wgl_extension_string_has(
    const char *extension_string,
    const char *extension_name);

#ifdef __cplusplus
}
#endif

#endif /* EXPRESS_GPU_WGL_CAPABILITIES_H */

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

/* Extension advertisement uses UNKNOWN when no WGL extension string exists. */
enum {
    EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN = -1,
    EXPRESS_GPU_WGL_CAPABILITY_ABSENT = 0,
    EXPRESS_GPU_WGL_CAPABILITY_PRESENT = 1
};

typedef struct Express_GPU_WGL_Bootstrap_Input {
    int extension_string_available;
    int pixel_format_extension_advertised;
    int pbuffer_extension_advertised;
    int create_context_extension_advertised;
    int swap_control_extension_advertised;
    int choose_pixel_format_entrypoint_available;
    int pbuffer_entrypoints_complete;
    int create_context_attribs_entrypoint_available;
    int swap_control_entrypoint_available;
} Express_GPU_WGL_Bootstrap_Input;

typedef struct Express_GPU_WGL_Bootstrap_Result {
    int pixel_format_extension_advertised;
    int pbuffer_extension_advertised;
    int create_context_extension_advertised;
    int swap_control_extension_advertised;
    int choose_pixel_format_entrypoint_available;
    int pbuffer_entrypoints_complete;
    int create_context_attribs_available;
    int legacy_context_fallback;
    int swap_control_available;
    int startup_ready;
} Express_GPU_WGL_Bootstrap_Result;

/* Pure policy evaluation; does not call WGL or load any driver functions. */
int express_gpu_wgl_evaluate_bootstrap(
    const Express_GPU_WGL_Bootstrap_Input *input,
    Express_GPU_WGL_Bootstrap_Result *result);

#ifdef __cplusplus
}
#endif

#endif /* EXPRESS_GPU_WGL_CAPABILITIES_H */

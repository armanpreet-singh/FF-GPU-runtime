#ifndef QEMU_EXPRESS_GPU_BACKEND_H
#define QEMU_EXPRESS_GPU_BACKEND_H
/* Host-only, versioned context-lifecycle interface. No graphics API or QEMU types. */
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define EXPRESS_GPU_BACKEND_ABI_VERSION 1u
typedef enum Express_GPU_Context_Mode {
    EXPRESS_GPU_CONTEXT_SHARED_PBUFFER = 0,
    EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW = 1
} Express_GPU_Context_Mode;
enum {
    EXPRESS_GPU_BACKEND_OK = 0,
    EXPRESS_GPU_BACKEND_ERROR_ARGUMENT = -1,
    EXPRESS_GPU_BACKEND_ERROR_UNAVAILABLE = -2,
    EXPRESS_GPU_BACKEND_ERROR_ABI = -3,
    EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION = -4
};
typedef struct Express_GPU_Backend {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *name;
    int (*initialize)(void *main_window, void **sync_context);
    void *(*create_context)(Express_GPU_Context_Mode mode);
    int (*make_current)(void *context, Express_GPU_Context_Mode mode);
    void (*destroy_context)(void *context, Express_GPU_Context_Mode mode);
} Express_GPU_Backend;
const Express_GPU_Backend *express_gpu_backend_current(void);
int express_gpu_backend_initialize(void *main_window, void **sync_context);
void *express_gpu_backend_create_context(Express_GPU_Context_Mode mode);
int express_gpu_backend_make_current(void *context, Express_GPU_Context_Mode mode);
void express_gpu_backend_destroy_context(void *context, Express_GPU_Context_Mode mode);
static inline Express_GPU_Context_Mode express_gpu_context_mode_from_independent(int independent_mode)
{
    return independent_mode ? EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW
                            : EXPRESS_GPU_CONTEXT_SHARED_PBUFFER;
}
#ifdef __cplusplus
}
#endif
#endif

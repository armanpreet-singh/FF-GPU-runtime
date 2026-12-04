#ifndef QEMU_EXPRESS_GPU_BACKEND_H
#define QEMU_EXPRESS_GPU_BACKEND_H

/* Host-only, versioned context-lifecycle and diagnostic interface. */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EXPRESS_GPU_BACKEND_ABI_VERSION 3u
#define EXPRESS_GPU_BACKEND_IDENTITY_STRING_CAPACITY 256u

typedef enum Express_GPU_Context_Mode {
    EXPRESS_GPU_CONTEXT_SHARED_PBUFFER = 0,
    EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW = 1
} Express_GPU_Context_Mode;

/*
 * The sync context is a hidden GLFW window in WGL mode and a shared pbuffer
 * in the alternate EGL path. Keep this policy in the shared backend contract
 * so every translation unit makes the same choice.
 */
static inline Express_GPU_Context_Mode express_gpu_sync_context_mode(void)
{
#ifdef USE_GLFW_AS_WGL
    return EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW;
#else
    return EXPRESS_GPU_CONTEXT_SHARED_PBUFFER;
#endif
}

enum {
    EXPRESS_GPU_BACKEND_OK = 0,
    EXPRESS_GPU_BACKEND_ERROR_ARGUMENT = -1,
    EXPRESS_GPU_BACKEND_ERROR_UNAVAILABLE = -2,
    EXPRESS_GPU_BACKEND_ERROR_ABI = -3,
    EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION = -4,
    EXPRESS_GPU_BACKEND_ERROR_IDENTITY = -5
};

/*
 * Optional mapping from the current WGL context's HDC to the Windows adapter
 * and VidPN source associated with that device context. This is not a
 * physical OpenGL render-adapter identity and must not populate render LUIDs.
 * Status values use fixed-width integers; UINT32_MAX means unavailable or
 * not attempted.
 */
typedef struct Express_GPU_Context_DC_Adapter {
    uint32_t api_available;
    uint32_t mapping_succeeded;
    uint32_t open_status;
    uint32_t close_status;
    uint32_t luid_high;
    uint32_t luid_low;
    uint32_t vidpn_source_id;
} Express_GPU_Context_DC_Adapter;

/* Host GL strings and optional HDC-associated adapter metadata. */
typedef struct Express_GPU_Renderer_Identity {
    char gl_vendor[EXPRESS_GPU_BACKEND_IDENTITY_STRING_CAPACITY];
    char gl_renderer[EXPRESS_GPU_BACKEND_IDENTITY_STRING_CAPACITY];
    char gl_version[EXPRESS_GPU_BACKEND_IDENTITY_STRING_CAPACITY];
    char glsl_version[EXPRESS_GPU_BACKEND_IDENTITY_STRING_CAPACITY];
    Express_GPU_Context_DC_Adapter context_dc_adapter;
} Express_GPU_Renderer_Identity;

typedef struct Express_GPU_Backend {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *name;
    int (*initialize)(void *main_window, void **sync_context);
    void *(*create_context)(Express_GPU_Context_Mode mode);
    int (*make_current)(void *context, Express_GPU_Context_Mode mode);
    void (*destroy_context)(void *context, Express_GPU_Context_Mode mode);
    int (*query_identity)(Express_GPU_Renderer_Identity *identity);
} Express_GPU_Backend;

const Express_GPU_Backend *express_gpu_backend_current(void);
int express_gpu_backend_initialize(void *main_window, void **sync_context);
void *express_gpu_backend_create_context(Express_GPU_Context_Mode mode);
int express_gpu_backend_make_current(void *context, Express_GPU_Context_Mode mode);
void express_gpu_backend_destroy_context(void *context, Express_GPU_Context_Mode mode);
int express_gpu_backend_query_identity(Express_GPU_Renderer_Identity *identity);

static inline Express_GPU_Context_Mode
express_gpu_context_mode_from_independent(int independent_mode)
{
    return independent_mode ? EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW
                            : EXPRESS_GPU_CONTEXT_SHARED_PBUFFER;
}

#ifdef __cplusplus
}
#endif

#endif

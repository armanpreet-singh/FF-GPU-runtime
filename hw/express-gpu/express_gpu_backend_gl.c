#include "qemu/osdep.h"
#include "express-gpu/express_gpu_backend.h"
#include "express-gpu/express_gpu_main_thread.h"
#include "express-gpu/egl_window.h"
#include "glad/glad.h"
#include <GLFW/glfw3.h>

/*
 * The legacy renderer consumes GLFW's native Win32 window and WGL context
 * handles. glfw3native.h exposes these declarations only when the matching
 * platform and context API macros are defined before that header is included.
 */
#ifndef GLFW_EXPOSE_NATIVE_WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#endif
#ifndef GLFW_EXPOSE_NATIVE_WGL
#define GLFW_EXPOSE_NATIVE_WGL
#endif
#include <GLFW/glfw3native.h>

static GLFWwindow *main_window;
static unsigned int child_window_count;

/*
 * Local declarations follow the documented D3DKMT_OPENADAPTERFROMHDC and
 * D3DKMT_CLOSEADAPTER layouts. Resolve the entry points dynamically so the
 * normal Windows SDK build does not require a WDK header or static import.
 */
typedef UINT FF_D3DKMT_HANDLE;
typedef UINT FF_D3DDDI_VIDEO_PRESENT_SOURCE_ID;

typedef struct FF_D3DKMT_OPENADAPTERFROMHDC {
    HDC hDc;
    FF_D3DKMT_HANDLE hAdapter;
    LUID AdapterLuid;
    FF_D3DDDI_VIDEO_PRESENT_SOURCE_ID VidPnSourceId;
} FF_D3DKMT_OPENADAPTERFROMHDC;

typedef struct FF_D3DKMT_CLOSEADAPTER {
    FF_D3DKMT_HANDLE hAdapter;
} FF_D3DKMT_CLOSEADAPTER;

typedef LONG (WINAPI *FF_PFN_D3DKMT_OPENADAPTERFROMHDC)(
    FF_D3DKMT_OPENADAPTERFROMHDC *data);
typedef LONG (WINAPI *FF_PFN_D3DKMT_CLOSEADAPTER)(
    const FF_D3DKMT_CLOSEADAPTER *data);

static void gl_query_context_dc_adapter(Express_GPU_Context_DC_Adapter *result)
{
    HMODULE gdi32;
    FF_PFN_D3DKMT_OPENADAPTERFROMHDC open_adapter;
    FF_PFN_D3DKMT_CLOSEADAPTER close_adapter;
    FF_D3DKMT_OPENADAPTERFROMHDC open_data;
    FF_D3DKMT_CLOSEADAPTER close_data;
    HDC dc;
    LONG status;

    if (result == NULL) return;
    memset(result, 0, sizeof(*result));
    result->open_status = UINT32_MAX;
    result->close_status = UINT32_MAX;

    dc = wglGetCurrentDC();
    if (dc == NULL) return;

    gdi32 = GetModuleHandleW(L"gdi32.dll");
    if (gdi32 == NULL) return;

    open_adapter = (FF_PFN_D3DKMT_OPENADAPTERFROMHDC)
        GetProcAddress(gdi32, "D3DKMTOpenAdapterFromHdc");
    close_adapter = (FF_PFN_D3DKMT_CLOSEADAPTER)
        GetProcAddress(gdi32, "D3DKMTCloseAdapter");
    if (open_adapter == NULL || close_adapter == NULL) return;

    result->api_available = 1;
    memset(&open_data, 0, sizeof(open_data));
    open_data.hDc = dc;
    status = open_adapter(&open_data);
    result->open_status = (uint32_t)status;
    if (status != 0 || open_data.hAdapter == 0) return;

    result->mapping_succeeded = 1;
    result->luid_high = (uint32_t)open_data.AdapterLuid.HighPart;
    result->luid_low = (uint32_t)open_data.AdapterLuid.LowPart;
    result->vidpn_source_id = (uint32_t)open_data.VidPnSourceId;

    close_data.hAdapter = open_data.hAdapter;
    status = close_adapter(&close_data);
    result->close_status = (uint32_t)status;
}

static int gl_initialize(void *window_ptr, void **sync_context)
{
    GLFWwindow *window = (GLFWwindow *)window_ptr;
    HDC dc;
    HGLRC context;
    if (window == NULL || sync_context == NULL) return EXPRESS_GPU_BACKEND_ERROR_ARGUMENT;
    main_window = window;
    glfwMakeContextCurrent(window);
    if (glfwGetCurrentContext() != window)
        return EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
    dc = GetDC(glfwGetWin32Window(window));
    context = glfwGetWGLContext(window);
    if (dc == NULL || context == NULL ||
        wglGetCurrentContext() != context || wglGetCurrentDC() != dc)
        return EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
    if (!egl_init(dc, context))
        return EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
#ifdef USE_GLFW_AS_WGL
    *sync_context = (void *)glfwCreateWindow(1, 1, "sync", NULL, window);
#else
    *sync_context = egl_createContext();
#endif
    if (*sync_context == NULL || !gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        return EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
    return EXPRESS_GPU_BACKEND_OK;
}

typedef struct FF_GPU_Create_Window_Request {
    GLFWwindow *window;
} FF_GPU_Create_Window_Request;

static void gl_create_child_window_on_main_thread(void *opaque)
{
    FF_GPU_Create_Window_Request *request = opaque;
    char name[96];

    g_snprintf(name, sizeof(name), "opengl-child-window%u", child_window_count++);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
    glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);
    request->window = glfwCreateWindow(1, 1, name, NULL, main_window);

    /* glfwCreateWindow makes the new context current on this thread.  Release
     * it before the guest worker that owns the EGL context attempts to bind it.
     */
    if (request->window != NULL) {
        glfwMakeContextCurrent(NULL);
    }
}

static void gl_destroy_child_window_on_main_thread(void *opaque)
{
    GLFWwindow *window = opaque;

    if (window != NULL) {
        if (glfwGetCurrentContext() == window) {
            glfwMakeContextCurrent(NULL);
        }
        glfwDestroyWindow(window);
    }
}

static void *gl_create_context(Express_GPU_Context_Mode mode)
{
    if (mode == EXPRESS_GPU_CONTEXT_SHARED_PBUFFER) {
        return egl_createContext();
    }
    if (mode == EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW) {
        FF_GPU_Create_Window_Request request = {0};

        express_gpu_run_on_main_thread(gl_create_child_window_on_main_thread,
                                       &request);
        return request.window;
    }
    return NULL;
}

static int gl_make_current(void *context, Express_GPU_Context_Mode mode)
{
    if (mode == EXPRESS_GPU_CONTEXT_SHARED_PBUFFER) {
        /* WGL pbuffer binding is performed directly by egl_makeCurrent().
         * First let GLFW release any window context it tracks on this thread,
         * otherwise GLFW's per-thread current-context bookkeeping can become
         * stale while WGL switches the native context behind its back.
         */
        if (glfwGetCurrentContext() != NULL) {
            glfwMakeContextCurrent(NULL);
        }
        return egl_makeCurrent(context) ? EXPRESS_GPU_BACKEND_OK
                                        : EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
    }
    if (mode == EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW) {
        GLFWwindow *window = (GLFWwindow *)context;

        /* A thread may be switching from a WGL pbuffer to a GLFW window.
         * Release either kind of previously-current context before binding
         * the requested window.  egl_makeCurrent(NULL) also retries deferred
         * deletion of a pbuffer context that became unbound on this thread.
         */
        if (glfwGetCurrentContext() != NULL) {
            glfwMakeContextCurrent(NULL);
        }
        if (!egl_makeCurrent(NULL)) {
            return EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
        }
        glfwMakeContextCurrent(window);
        return glfwGetCurrentContext() == window ? EXPRESS_GPU_BACKEND_OK
                                                 : EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
    }
    return EXPRESS_GPU_BACKEND_ERROR_ARGUMENT;
}

static void gl_destroy_context(void *context, Express_GPU_Context_Mode mode)
{
    if (context == NULL) return;
    if (mode == EXPRESS_GPU_CONTEXT_SHARED_PBUFFER) egl_destroyContext(context);
    else if (mode == EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW) {
        express_gpu_run_on_main_thread(gl_destroy_child_window_on_main_thread,
                                       context);
    }
}

static int copy_gl_string(char *destination, GLenum name)
{
    const GLubyte *value = glGetString(name);
    if (value == NULL || value[0] == '\0') {
        destination[0] = '\0';
        return EXPRESS_GPU_BACKEND_ERROR_IDENTITY;
    }
    g_snprintf(destination, EXPRESS_GPU_BACKEND_IDENTITY_STRING_CAPACITY,
               "%s", (const char *)value);
    return EXPRESS_GPU_BACKEND_OK;
}

static int gl_query_identity(Express_GPU_Renderer_Identity *identity)
{
    if (identity == NULL) return EXPRESS_GPU_BACKEND_ERROR_ARGUMENT;

    /*
     * Startup identity is intentionally tied to the emulator's main
     * compositor window. Do not report strings from an unrelated or stale
     * worker context if the current context has changed unexpectedly.
     */
    if (main_window == NULL ||
        glfwGetCurrentContext() != main_window ||
        wglGetCurrentContext() != glfwGetWGLContext(main_window) ||
        wglGetCurrentDC() == NULL)
        return EXPRESS_GPU_BACKEND_ERROR_IDENTITY;

    if (copy_gl_string(identity->gl_vendor, GL_VENDOR) != EXPRESS_GPU_BACKEND_OK ||
        copy_gl_string(identity->gl_renderer, GL_RENDERER) != EXPRESS_GPU_BACKEND_OK ||
        copy_gl_string(identity->gl_version, GL_VERSION) != EXPRESS_GPU_BACKEND_OK ||
        copy_gl_string(identity->glsl_version, GL_SHADING_LANGUAGE_VERSION) != EXPRESS_GPU_BACKEND_OK)
        return EXPRESS_GPU_BACKEND_ERROR_IDENTITY;

    /*
     * This is the adapter associated with the current WGL HDC, not proof of
     * which GPU executes GL work on hybrid systems. Failure is non-fatal.
     */
    gl_query_context_dc_adapter(&identity->context_dc_adapter);
    return EXPRESS_GPU_BACKEND_OK;
}

static const Express_GPU_Backend backend = {
    EXPRESS_GPU_BACKEND_ABI_VERSION, (uint32_t)sizeof(Express_GPU_Backend),
    "OpenGL/WGL (legacy Trinity renderer)", gl_initialize, gl_create_context,
    gl_make_current, gl_destroy_context, gl_query_identity
};

const Express_GPU_Backend *express_gpu_backend_gl(void) { return &backend; }

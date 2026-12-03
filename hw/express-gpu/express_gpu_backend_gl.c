#include "qemu/osdep.h"
#include "express-gpu/express_gpu_backend.h"
#include "express-gpu/egl_window.h"
#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

static GLFWwindow *main_window;
static unsigned int child_window_count;

static int gl_initialize(void *window_ptr, void **sync_context)
{
    GLFWwindow *window = (GLFWwindow *)window_ptr;
    HDC dc;
    HGLRC context;
    if (window == NULL || sync_context == NULL) return EXPRESS_GPU_BACKEND_ERROR_ARGUMENT;
    main_window = window;
    glfwMakeContextCurrent(window);
    dc = GetDC(glfwGetWin32Window(window));
    context = glfwGetWGLContext(window);
    if (dc == NULL || context == NULL) return EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
    egl_init(dc, context);
#ifdef USE_GLFW_AS_WGL
    *sync_context = (void *)glfwCreateWindow(1, 1, "sync", NULL, window);
#else
    *sync_context = egl_createContext();
#endif
    if (*sync_context == NULL || !gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        return EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
    return EXPRESS_GPU_BACKEND_OK;
}

static void *gl_create_context(Express_GPU_Context_Mode mode)
{
    if (mode == EXPRESS_GPU_CONTEXT_SHARED_PBUFFER) return egl_createContext();
    if (mode == EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW) {
        char name[96];
        g_snprintf(name, sizeof(name), "opengl-child-window%u", child_window_count++);
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
        return glfwCreateWindow(1, 1, name, NULL, main_window);
    }
    return NULL;
}

static int gl_make_current(void *context, Express_GPU_Context_Mode mode)
{
    if (mode == EXPRESS_GPU_CONTEXT_SHARED_PBUFFER) {
        egl_makeCurrent(context);
        return EXPRESS_GPU_BACKEND_OK;
    }
    if (mode == EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW) {
        GLFWwindow *window = (GLFWwindow *)context;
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
        GLFWwindow *window = (GLFWwindow *)context;
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        glfwDestroyWindow(window);
    }
}

static const Express_GPU_Backend backend = {
    EXPRESS_GPU_BACKEND_ABI_VERSION, (uint32_t)sizeof(Express_GPU_Backend),
    "OpenGL/WGL (legacy Trinity renderer)", gl_initialize, gl_create_context,
    gl_make_current, gl_destroy_context
};

const Express_GPU_Backend *express_gpu_backend_gl(void) { return &backend; }

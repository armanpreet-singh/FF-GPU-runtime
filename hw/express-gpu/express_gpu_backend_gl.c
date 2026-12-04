#include "qemu/osdep.h"
#include "express-gpu/express_gpu_backend.h"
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
        return egl_makeCurrent(context) ? EXPRESS_GPU_BACKEND_OK
                                        : EXPRESS_GPU_BACKEND_ERROR_INITIALIZATION;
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
    return EXPRESS_GPU_BACKEND_OK;
}

static const Express_GPU_Backend backend = {
    EXPRESS_GPU_BACKEND_ABI_VERSION, (uint32_t)sizeof(Express_GPU_Backend),
    "OpenGL/WGL (legacy Trinity renderer)", gl_initialize, gl_create_context,
    gl_make_current, gl_destroy_context, gl_query_identity
};

const Express_GPU_Backend *express_gpu_backend_gl(void) { return &backend; }

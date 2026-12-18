/**
 * @file egl_window_wgl.c
 * @author Di Gao
 * @brief Create lightweight surface using Windows' WGL
 * @version 0.1
 * @date 2021-11-24
 * 
 * @copyright Copyright (c) 2021
 * 
 */
#include "express-gpu/egl_window.h"
#include "express-gpu/express_gpu_wgl_capabilities.h"
#include "direct-express/express_log.h"

#include <glib.h>

#include <stdio.h>
#include <stdlib.h>

PFN_wglSwapInterval wglSwapInterval;
PFN_wglCreateContextAttribs wglCreateContextAttribs;

PFN_wglCreatePbuffer wglCreatePbuffer;
PFN_wglGetPbufferDC wglGetPbufferDC;
PFN_wglReleasePbufferDC wglReleasePbufferDC;
PFN_wglDestroyPbuffer wglDestroyPbuffer;

PFN_wglGetPixelFormatAttribiv wglGetPixelFormatAttribiv;
PFN_wglGetPixelFormatAttribfv wglGetPixelFormatAttribfv;
PFN_wglChoosePixelFormat wglChoosePixelFormat;

static HMODULE opengl_dll_moudle = NULL;

static HDC main_window_hdc;
static HGLRC main_window_context;

static GHashTable *context_pbuffer_map;
static GHashTable *context_dc_map;
static GHashTable *context_destroy_pending;
static GMutex context_maps_mutex;

static int static_pixel_format;

static int static_pbuffer_attribs[3];

static int static_context_attribs[1];

static WGLproc load_wgl_fun(const char *name);

static WGLproc load_wgl_fun(const char *name)
{
    WGLproc ret = NULL;

    if (name == NULL || name[0] == '\0')
    {
        return NULL;
    }

    if (opengl_dll_moudle == NULL)
    {
        opengl_dll_moudle = LoadLibraryA("opengl32.dll");
        if (opengl_dll_moudle == NULL)
        {
            printf("[FF-GPU] WGL loader could not load opengl32.dll; error=%lu\n",
                   (unsigned long)GetLastError());
            return NULL;
        }
    }

    /* Some ICDs return 1, 2, 3 or -1 for unsupported procedures. */
    ret = wglGetProcAddress(name);
    if (!express_gpu_wgl_proc_address_is_valid((uintptr_t)ret))
    {
        ret = NULL;
    }

    /* Core WGL exports are not required to be returned by wglGetProcAddress. */
    if (ret == NULL)
    {
        ret = GetProcAddress(opengl_dll_moudle, name);
        if (!express_gpu_wgl_proc_address_is_valid((uintptr_t)ret))
        {
            ret = NULL;
        }
    }

    return ret;
}

static const char *query_wgl_extension_string(HDC dc, const char **source)
{
    PFNWGLGETEXTENSIONSSTRINGARBPROC get_arb;
    PFNWGLGETEXTENSIONSSTRINGEXTPROC get_ext;
    const char *extensions = NULL;

    if (source != NULL)
    {
        *source = "unavailable";
    }

    get_arb = (PFNWGLGETEXTENSIONSSTRINGARBPROC)
        load_wgl_fun("wglGetExtensionsStringARB");
    if (get_arb != NULL && dc != NULL)
    {
        extensions = get_arb(dc);
        if (extensions != NULL)
        {
            if (source != NULL) *source = "WGL_ARB_extensions_string";
            return extensions;
        }
    }

    get_ext = (PFNWGLGETEXTENSIONSSTRINGEXTPROC)
        load_wgl_fun("wglGetExtensionsStringEXT");
    if (get_ext != NULL)
    {
        extensions = get_ext();
        if (extensions != NULL)
        {
            if (source != NULL) *source = "WGL_EXT_extensions_string";
            return extensions;
        }
    }

    return NULL;
}



#define LOAD_EGL_FUN(name)                        \
    name = (PFN_##name)load_wgl_fun(#name "ARB"); \
    if (name == NULL)                             \
        name = (PFN_##name)load_wgl_fun(#name);   \
    if (name == NULL)                             \
        name = (PFN_##name)load_wgl_fun(#name "EXT");

static int wgl_bootstrap_ready;

int egl_init(void *dpy, void *father_context)
{
    const char *extension_source = "unavailable";
    const char *extensions;
    Express_GPU_WGL_Bootstrap_Input bootstrap_input = {0};
    Express_GPU_WGL_Bootstrap_Result bootstrap_result;

    main_window_hdc = (HDC)dpy;
    main_window_context = (HGLRC)father_context;
    wgl_bootstrap_ready = 0;

    if (main_window_hdc == NULL || main_window_context == NULL ||
        wglGetCurrentDC() != main_window_hdc ||
        wglGetCurrentContext() != main_window_context)
    {
        printf("[FF-GPU] WGL bootstrap rejected: supplied main HDC/HGLRC is not current\n");
        fflush(stdout);
        return 0;
    }

    LOAD_EGL_FUN(wglSwapInterval);
    LOAD_EGL_FUN(wglCreateContextAttribs);
    LOAD_EGL_FUN(wglCreatePbuffer);
    LOAD_EGL_FUN(wglGetPbufferDC);
    LOAD_EGL_FUN(wglReleasePbufferDC);
    LOAD_EGL_FUN(wglDestroyPbuffer);
    LOAD_EGL_FUN(wglGetPixelFormatAttribiv);
    LOAD_EGL_FUN(wglGetPixelFormatAttribfv);
    LOAD_EGL_FUN(wglChoosePixelFormat);

    extensions = query_wgl_extension_string(main_window_hdc, &extension_source);
    bootstrap_input.extension_string_available = extensions != NULL;
    bootstrap_input.pixel_format_extension_advertised =
        extensions != NULL
            ? (express_gpu_wgl_extension_string_has(extensions, "WGL_ARB_pixel_format") ||
               express_gpu_wgl_extension_string_has(extensions, "WGL_EXT_pixel_format"))
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
    bootstrap_input.pbuffer_extension_advertised =
        extensions != NULL
            ? (express_gpu_wgl_extension_string_has(extensions, "WGL_ARB_pbuffer") ||
               express_gpu_wgl_extension_string_has(extensions, "WGL_EXT_pbuffer"))
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
    bootstrap_input.create_context_extension_advertised =
        extensions != NULL
            ? express_gpu_wgl_extension_string_has(extensions, "WGL_ARB_create_context")
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
    bootstrap_input.swap_control_extension_advertised =
        extensions != NULL
            ? express_gpu_wgl_extension_string_has(extensions, "WGL_EXT_swap_control")
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
    bootstrap_input.choose_pixel_format_entrypoint_available =
        wglChoosePixelFormat != NULL;
    bootstrap_input.pbuffer_entrypoints_complete =
        wglCreatePbuffer != NULL &&
        wglGetPbufferDC != NULL &&
        wglReleasePbufferDC != NULL &&
        wglDestroyPbuffer != NULL;
    bootstrap_input.create_context_attribs_entrypoint_available =
        wglCreateContextAttribs != NULL;
    bootstrap_input.swap_control_entrypoint_available =
        wglSwapInterval != NULL;

    if (!express_gpu_wgl_evaluate_bootstrap(&bootstrap_input, &bootstrap_result))
    {
        return 0;
    }

    if (!bootstrap_result.create_context_attribs_available)
    {
        wglCreateContextAttribs = NULL;
    }
    if (!bootstrap_result.swap_control_available)
    {
        wglSwapInterval = NULL;
    }

    printf("[FF-GPU] WGL runtime capabilities: extension_source=%s "
           "extension_string_available=%d pixel_format_advertised=%d "
           "pbuffer_advertised=%d create_context_advertised=%d "
           "swap_control_advertised=%d choose_pixel_format_entrypoint=%d "
           "pbuffer_entrypoints_complete=%d create_context_attribs_available=%d "
           "legacy_context_fallback=%d swap_control_available=%d startup_ready=%d\n",
           extension_source,
           bootstrap_input.extension_string_available,
           bootstrap_result.pixel_format_extension_advertised,
           bootstrap_result.pbuffer_extension_advertised,
           bootstrap_result.create_context_extension_advertised,
           bootstrap_result.swap_control_extension_advertised,
           bootstrap_result.choose_pixel_format_entrypoint_available,
           bootstrap_result.pbuffer_entrypoints_complete,
           bootstrap_result.create_context_attribs_available,
           bootstrap_result.legacy_context_fallback,
           bootstrap_result.swap_control_available,
           bootstrap_result.startup_ready);
    fflush(stdout);

    if (!bootstrap_result.startup_ready)
    {
        printf("[FF-GPU] WGL bootstrap unavailable: exact pixel-format/pbuffer "
               "extensions and all required entry points are mandatory\n");
        fflush(stdout);
        return 0;
    }

    context_dc_map = g_hash_table_new_full(g_direct_hash, g_direct_equal, NULL, NULL);
    context_pbuffer_map = g_hash_table_new_full(g_direct_hash, g_direct_equal, NULL, NULL);
    context_destroy_pending = g_hash_table_new(g_direct_hash, g_direct_equal);

    {
        int iattribs[12] = {
            WGL_DRAW_TO_PBUFFER_ARB, 1,
            WGL_RED_BITS_ARB, 8,
            WGL_GREEN_BITS_ARB, 8,
            WGL_BLUE_BITS_ARB, 8,
            WGL_ALPHA_BITS_ARB, 8,
            0, 0
        };
        float fattribs[2] = {0, 0};
        int pFormats[1] = {0};
        UINT format_count = 0;

        if (!wglChoosePixelFormat(
                main_window_hdc, iattribs, fattribs, 1,
                pFormats, &format_count) ||
            format_count == 0 || pFormats[0] <= 0)
        {
            printf("[FF-GPU] WGL bootstrap failed: no pbuffer pixel format; error=%lu\n",
                   (unsigned long)GetLastError());
            fflush(stdout);
            g_hash_table_destroy(context_dc_map);
            g_hash_table_destroy(context_pbuffer_map);
            g_hash_table_destroy(context_destroy_pending);
            context_dc_map = NULL;
            context_pbuffer_map = NULL;
            context_destroy_pending = NULL;
            return 0;
        }
        static_pixel_format = pFormats[0];
    }

    static_pbuffer_attribs[0] = WGL_PBUFFER_LARGEST_ARB;
    static_pbuffer_attribs[1] = 1;
    static_pbuffer_attribs[2] = 0;
    static_context_attribs[0] = 0;

    wgl_bootstrap_ready = 1;
    return 1;
}

void *egl_createContext(void)
{
    HPBUFFERARB pbuffer;
    HDC pbuffer_dc;
    HGLRC context = NULL;

    g_mutex_lock(&context_maps_mutex);
    if (!wgl_bootstrap_ready ||
        wglCreatePbuffer == NULL ||
        wglGetPbufferDC == NULL ||
        wglReleasePbufferDC == NULL ||
        wglDestroyPbuffer == NULL ||
        context_dc_map == NULL || context_pbuffer_map == NULL ||
        context_destroy_pending == NULL) {
        g_mutex_unlock(&context_maps_mutex);
        printf("[FF-GPU] WGL shared context creation rejected: bootstrap is not ready\n");
        return NULL;
    }

    pbuffer = wglCreatePbuffer(
        main_window_hdc, static_pixel_format, 1, 1, static_pbuffer_attribs);
    if (pbuffer == NULL) {
        DWORD error = GetLastError();
        g_mutex_unlock(&context_maps_mutex);
        printf("[FF-GPU] WGL pbuffer creation failed; error=%lu\n",
               (unsigned long)error);
        return NULL;
    }

    pbuffer_dc = wglGetPbufferDC(pbuffer);
    if (pbuffer_dc == NULL) {
        DWORD error = GetLastError();
        (void)wglDestroyPbuffer(pbuffer);
        g_mutex_unlock(&context_maps_mutex);
        printf("[FF-GPU] WGL pbuffer DC acquisition failed; error=%lu\n",
               (unsigned long)error);
        return NULL;
    }

    if (wglCreateContextAttribs != NULL) {
        context = wglCreateContextAttribs(
            pbuffer_dc, main_window_context, static_context_attribs);
    }

    /* Legacy WGL context creation is the explicit optional fallback when
     * ARB_create_context is absent or its entry point/context creation fails. */
    if (context == NULL) {
        context = wglCreateContext(pbuffer_dc);
        if (context != NULL && !wglShareLists(main_window_context, context)) {
            DWORD error = GetLastError();
            if (!wglDeleteContext(context)) {
                DWORD delete_error = GetLastError();
                /* Do not free the pbuffer/DC if Windows did not delete the
                 * context.  Keep the resources tracked for diagnosis. */
                g_hash_table_insert(context_dc_map, (gpointer)context,
                                    pbuffer_dc);
                g_hash_table_insert(context_pbuffer_map, (gpointer)context,
                                    pbuffer);
                g_hash_table_add(context_destroy_pending, (gpointer)context);
                g_mutex_unlock(&context_maps_mutex);
                printf("[FF-GPU] WGL fallback context cleanup deferred; context=%p error=%lu\n",
                       context, (unsigned long)delete_error);
                return NULL;
            }
            context = NULL;
            (void)wglReleasePbufferDC(pbuffer, pbuffer_dc);
            (void)wglDestroyPbuffer(pbuffer);
            g_mutex_unlock(&context_maps_mutex);
            printf("[FF-GPU] WGL context sharing failed; error=%lu\n",
                   (unsigned long)error);
            return NULL;
        }
    }

    if (context != NULL) {
        g_hash_table_insert(context_dc_map, (gpointer)context, pbuffer_dc);
        g_hash_table_insert(context_pbuffer_map, (gpointer)context, pbuffer);
    } else {
        DWORD error = GetLastError();
        (void)wglReleasePbufferDC(pbuffer, pbuffer_dc);
        (void)wglDestroyPbuffer(pbuffer);
        printf("[FF-GPU] WGL context creation failed, including legacy fallback; error=%lu\n",
               (unsigned long)error);
    }

    g_mutex_unlock(&context_maps_mutex);
    return context;
}

static gboolean egl_destroyContext_locked(HGLRC context)
{
    HDC pbuffer_dc;
    HPBUFFERARB pbuffer;

    pbuffer_dc = g_hash_table_lookup(context_dc_map, (gpointer)context);
    pbuffer = g_hash_table_lookup(context_pbuffer_map, (gpointer)context);
    if (pbuffer_dc == NULL || pbuffer == NULL) {
        printf("[FF-GPU] WGL context destroy rejected: resource mapping missing; context=%p\n",
               context);
        return FALSE;
    }

    if (!wglDeleteContext(context)) {
        DWORD error = GetLastError();
        g_hash_table_add(context_destroy_pending, (gpointer)context);
        printf("[FF-GPU] WGL context destroy deferred: context is still current or deletion failed; context=%p error=%lu\n",
               context, (unsigned long)error);
        return FALSE;
    }

    if (!wglReleasePbufferDC(pbuffer, pbuffer_dc)) {
        printf("[FF-GPU] WGL pbuffer DC release failed after context deletion; context=%p error=%lu\n",
               context, (unsigned long)GetLastError());
    }
    if (!wglDestroyPbuffer(pbuffer)) {
        printf("[FF-GPU] WGL pbuffer destruction failed after context deletion; context=%p error=%lu\n",
               context, (unsigned long)GetLastError());
    }

    g_hash_table_remove(context_dc_map, (gpointer)context);
    g_hash_table_remove(context_pbuffer_map, (gpointer)context);
    g_hash_table_remove(context_destroy_pending, (gpointer)context);
    return TRUE;
}

int egl_makeCurrent(void *context)
{
    HGLRC previous_context;
    gboolean result;

    g_mutex_lock(&context_maps_mutex);
    previous_context = wglGetCurrentContext();

    if (context != NULL) {
        HDC pbuffer_dc;

        if (context_dc_map == NULL || context_destroy_pending == NULL) {
            g_mutex_unlock(&context_maps_mutex);
            printf("error! makecurrent rejected before WGL bootstrap completed\n");
            return 0;
        }
        if (g_hash_table_contains(context_destroy_pending, context)) {
            g_mutex_unlock(&context_maps_mutex);
            printf("error! makecurrent rejected for context pending destruction %p\n",
                   context);
            return 0;
        }
        pbuffer_dc = g_hash_table_lookup(context_dc_map, (gpointer)context);
        if (pbuffer_dc == NULL) {
            g_mutex_unlock(&context_maps_mutex);
            printf("error! makecurrent context %p has no pbuffer DC\n", context);
            return 0;
        }
        if (!wglMakeCurrent(pbuffer_dc, (HGLRC)context)) {
            DWORD error = GetLastError();
            g_mutex_unlock(&context_maps_mutex);
            printf("error! makecurrent window %p failed error %lu\n",
                   context, (unsigned long)error);
            return 0;
        }
        result = wglGetCurrentContext() == (HGLRC)context &&
                 wglGetCurrentDC() == pbuffer_dc;
        if (result && previous_context != NULL && previous_context != context &&
            context_destroy_pending != NULL &&
            g_hash_table_contains(context_destroy_pending, previous_context)) {
            (void)egl_destroyContext_locked(previous_context);
        }
        g_mutex_unlock(&context_maps_mutex);
        if (!result) {
            printf("error! makecurrent context %p did not become the current WGL context/DC\n",
                   context);
        }
        return result;
    }

    if (previous_context == NULL && wglGetCurrentDC() == NULL) {
        g_mutex_unlock(&context_maps_mutex);
        return 1;
    }
    if (!wglMakeCurrent(NULL, NULL)) {
        DWORD error = GetLastError();
        g_mutex_unlock(&context_maps_mutex);
        printf("error! WGL context unbind failed error %lu\n",
               (unsigned long)error);
        return 0;
    }
    result = wglGetCurrentContext() == NULL && wglGetCurrentDC() == NULL;
    if (result && previous_context != NULL &&
        context_destroy_pending != NULL &&
        g_hash_table_contains(context_destroy_pending, previous_context)) {
        (void)egl_destroyContext_locked(previous_context);
    }
    g_mutex_unlock(&context_maps_mutex);
    return result;
}

void egl_destroyContext(void *context)
{
    gint64 start_time;
    gboolean destroyed;

    if (context == NULL) {
        return;
    }

    start_time = g_get_real_time();
    express_printf("destroy WGL context %p\n", context);

    g_mutex_lock(&context_maps_mutex);
    destroyed = egl_destroyContext_locked((HGLRC)context);
    g_mutex_unlock(&context_maps_mutex);

    if (destroyed) {
        express_printf("destroy WGL context complete %lldus\n",
                       g_get_real_time() - start_time);
    }
}

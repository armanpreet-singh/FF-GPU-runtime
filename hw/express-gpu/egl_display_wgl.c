/**
 * @file egl_display.c
 * @author Hao Lin
 * @brief Basic utilities for handling display-related operations
 * @version 0.1
 * @date 2021-08-13
 *
 * @copyright Copyright (c) 2021
 *
 */
#include "express-gpu/egl_display_wgl.h"
#include "express-gpu/express_gpu_wgl_capabilities.h"
#include "express-gpu/express_gpu_config_payload.h"
#include "direct-express/express_log.h"
#include <wingdi.h>

Egl_Display_WGL default_wgl_display;

static void release_wgl_extension(Egl_Display_WGL *wgl_display)
{
    if (wgl_display == NULL || wgl_display->wgl_ext == NULL) {
        return;
    }

    if (wgl_display->wgl_ext->instance != NULL) {
        FreeLibrary(wgl_display->wgl_ext->instance);
    }
    free(wgl_display->wgl_ext);
    wgl_display->wgl_ext = NULL;
}

static void release_display_configs(Egl_Display *display)
{
    GHashTableIter iter;
    gpointer value;

    if (display == NULL || display->egl_config_set == NULL) {
        return;
    }

    g_hash_table_iter_init(&iter, display->egl_config_set);
    while (g_hash_table_iter_next(&iter, NULL, &value)) {
        eglConfig *config = (eglConfig *)value;
        if (config != NULL) {
            free(config->pixel_format);
            g_free(config);
        }
    }
    g_hash_table_destroy(display->egl_config_set);
    display->egl_config_set = NULL;
}

int init_display(Egl_Display **display_point)
{
    Egl_Display *display = &default_wgl_display.display;
    Egl_Display_WGL *wgl_display = &default_wgl_display;

    if (display_point == NULL) {
        return 0;
    }
    *display_point = NULL;

    ZeroMemory(wgl_display, sizeof(Egl_Display_WGL));
    *display_point = display;

    express_printf("init display\n");
    if (!init_wgl_extension(display) || !init_configs(display)) {
        express_printf("WGL display initialization failed\n");
        release_display_configs(display);
        release_wgl_extension(wgl_display);
        ZeroMemory(wgl_display, sizeof(Egl_Display_WGL));
        *display_point = NULL;
        return 0;
    }

    display->guest_ver_major = 1;
    display->guest_ver_minor = 5;
    display->is_init = TRUE;
    return 1;
}

int init_configs(Egl_Display *display)
{
    HWND dummy_window = NULL;
    HDC dummy_ctx = NULL;
    PIXELFORMATDESCRIPTOR pfd;
    int num_formats;
    int success = 0;

    if (display == NULL) {
        return 0;
    }
    if (display->egl_config_set == NULL) {
        display->egl_config_set = g_hash_table_new(g_direct_hash, g_direct_equal);
    }
    if (display->egl_config_set == NULL) {
        return 0;
    }

    dummy_window = create_dummy_window();
    if (dummy_window == NULL) {
        express_printf("Cannot create WGL config enumeration window\n");
        goto cleanup;
    }

    dummy_ctx = GetDC(dummy_window);
    if (dummy_ctx == NULL) {
        express_printf("Cannot acquire WGL config enumeration DC\n");
        goto cleanup;
    }

    ZeroMemory(&pfd, sizeof(pfd));
    num_formats = DescribePixelFormat(
        dummy_ctx, 1, sizeof(PIXELFORMATDESCRIPTOR), &pfd);
    if (num_formats <= 0) {
        express_printf("No Windows pixel formats are available\n");
        goto cleanup;
    }

    for (int idx = 1; idx <= num_formats; ++idx) {
        if (DescribePixelFormat(
                dummy_ctx, idx, sizeof(PIXELFORMATDESCRIPTOR), &pfd) <= 0) {
            express_printf("DescribePixelFormat failed for format %d\n", idx);
            continue;
        }
        parse_pixel_format(display, dummy_ctx, &pfd, idx);
    }

    add_simple_config(display);
    add_window_independent_config(
        display, EGL_DEPTH_SIZE, depth_vals, NUM_DEPTH_VAL, sizeof(PIXELFORMATDESCRIPTOR));
    add_window_independent_config(
        display, EGL_STENCIL_SIZE, stencil_vals, NUM_STENCILE_VAL, sizeof(PIXELFORMATDESCRIPTOR));
    add_window_independent_config(
        display, EGL_SAMPLES, sample_vals, NUM_SAMPLE_VAL, sizeof(PIXELFORMATDESCRIPTOR));

    success = g_hash_table_size(display->egl_config_set) > 0;

cleanup:
    if (dummy_ctx != NULL) {
        ReleaseDC(dummy_window, dummy_ctx);
    }
    if (dummy_window != NULL) {
        DestroyWindow(dummy_window);
    }
    return success;
}

int init_wgl_extension(Egl_Display *display)
{
    Egl_Display_WGL *wgl_display = (Egl_Display_WGL *)display;
    WGL_Extension *wgl_ext;
    HWND dummy_window = NULL;
    HDC dummy_ctx = NULL;
    HDC previous_dc = NULL;
    HGLRC previous_context = NULL;
    HGLRC dummy_context = NULL;
    PIXELFORMATDESCRIPTOR pfd;
    int pixel_format;
    int dummy_context_current = 0;
    int success = 0;

    if (wgl_display == NULL) {
        return 0;
    }

    wgl_ext = (WGL_Extension *)calloc(1, sizeof(WGL_Extension));
    if (wgl_ext == NULL) {
        return 0;
    }
    wgl_display->wgl_ext = wgl_ext;

    wgl_ext->instance = LoadLibraryA("opengl32.dll");
    if (wgl_ext->instance == NULL) {
        express_printf("Cannot initialize opengl32.dll\n");
        goto cleanup;
    }

#define LOAD_WGL_FUNCS(return_type, func_name, param) \
    wgl_ext->func_name = (return_type(WINAPI *) param)GetProcAddress( \
        wgl_ext->instance, #func_name); \
    if (wgl_ext->func_name == NULL) { \
        express_printf("Fail to load %s\n", #func_name); \
    }
    LIST_WGL_FUNCTIONS(LOAD_WGL_FUNCS);

    if (wgl_ext->wglCreateContext == NULL ||
        wgl_ext->wglDeleteContext == NULL ||
        wgl_ext->wglMakeCurrent == NULL ||
        wgl_ext->wglGetCurrentContext == NULL ||
        wgl_ext->wglGetCurrentDC == NULL ||
        wgl_ext->wglGetProcAddress == NULL) {
        express_printf("Required base WGL entry points are unavailable\n");
        goto cleanup;
    }

    dummy_window = create_dummy_window();
    if (dummy_window == NULL) {
        express_printf("Cannot create WGL extension bootstrap window\n");
        goto cleanup;
    }

    dummy_ctx = GetDC(dummy_window);
    if (dummy_ctx == NULL) {
        express_printf("Cannot acquire WGL extension bootstrap DC\n");
        goto cleanup;
    }

    ZeroMemory(&pfd, sizeof(pfd));
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 24;

    pixel_format = ChoosePixelFormat(dummy_ctx, &pfd);
    if (pixel_format == 0 || !SetPixelFormat(dummy_ctx, pixel_format, &pfd)) {
        express_printf("Cannot set WGL extension bootstrap pixel format\n");
        goto cleanup;
    }

    previous_dc = wgl_ext->wglGetCurrentDC();
    previous_context = wgl_ext->wglGetCurrentContext();
    if ((previous_dc == NULL) != (previous_context == NULL)) {
        express_printf("Current WGL context/DC pair is inconsistent\n");
        goto cleanup;
    }

    dummy_context = wgl_ext->wglCreateContext(dummy_ctx);
    if (dummy_context == NULL) {
        express_printf("Cannot create WGL extension bootstrap context\n");
        goto cleanup;
    }

    if (!wgl_ext->wglMakeCurrent(dummy_ctx, dummy_context)) {
        express_printf("Cannot make WGL extension bootstrap context current\n");
        goto cleanup;
    }
    dummy_context_current = 1;

#define LOAD_WGL_EXT_FUNCS(return_type, func_name, param) \
    do { \
        PROC resolved_proc = wgl_ext->wglGetProcAddress(#func_name); \
        if (express_gpu_wgl_proc_address_is_valid((uintptr_t)resolved_proc)) { \
            wgl_ext->func_name = (return_type(WINAPI *) param)resolved_proc; \
        } else { \
            wgl_ext->func_name = NULL; \
            express_printf("Unavailable WGL extension procedure %s\n", #func_name); \
        } \
    } while (0)
    LIST_WGL_EXT_FUNCTIONS(LOAD_WGL_EXT_FUNCS);

    if (!wgl_ext->wglMakeCurrent(previous_dc, previous_context)) {
        express_printf("Cannot restore previous WGL context after extension query\n");
        goto cleanup;
    }
    dummy_context_current = 0;
    success = 1;

cleanup:
    if (dummy_context_current) {
        if (!wgl_ext->wglMakeCurrent(previous_dc, previous_context)) {
            (void)wgl_ext->wglMakeCurrent(NULL, NULL);
        }
    }
    if (dummy_context != NULL) {
        if (wgl_ext->wglGetCurrentContext() == dummy_context) {
            (void)wgl_ext->wglMakeCurrent(NULL, NULL);
        }
        (void)wgl_ext->wglDeleteContext(dummy_context);
    }
    if (dummy_ctx != NULL) {
        ReleaseDC(dummy_window, dummy_ctx);
    }
    if (dummy_window != NULL) {
        DestroyWindow(dummy_window);
    }
    if (!success) {
        release_wgl_extension(wgl_display);
    }
    return success;
}

void parse_pixel_format(Egl_Display *display, HDC dummy_ctx, PIXELFORMATDESCRIPTOR *pfd, int id)
{
    eglConfig *config = (eglConfig *)malloc(sizeof(eglConfig));
    PIXELFORMATDESCRIPTOR *format_copy = NULL;
    Egl_Display_WGL *wgl_display = (Egl_Display_WGL *)display;

    if (config == NULL) {
        return;
    }
    ZeroMemory(config, sizeof(eglConfig));

    if (wgl_display == NULL || wgl_display->wgl_ext == NULL ||
        wgl_display->wgl_ext->wglGetPixelFormatAttribivARB == NULL) {
        express_printf("No available wglGetPixelFormatAttribivARB\n");
        goto fail;
    }

    int pbuffer = 0, pbuffer_attrib = WGL_DRAW_TO_PBUFFER_ARB;
    if (!wgl_display->wgl_ext->wglGetPixelFormatAttribivARB(
            dummy_ctx, id, 0, 1, &pbuffer_attrib, &pbuffer)) goto fail;

    config->surface_type = EGL_WINDOW_BIT;
    if (pbuffer)
        config->surface_type |= EGL_PBUFFER_BIT;

    config->bind_to_tex_rgb = EGL_FALSE;
    config->bind_to_tex_rgba = EGL_FALSE;
    config->native_visual_id = 0;
    config->native_visual_type = EGL_NONE;
    config->caveat = EGL_NONE;
    config->native_renderable = EGL_FALSE;
    config->min_swap_interval = MIN_SWAP_INTERVAL;
    config->max_swap_interval = MAX_SWAP_INTERVAL;
    config->renderable_type = RENDERABLE_SUPPORT;
    config->max_pbuffer_width = PBUFFER_MAX_WIDTH;
    config->max_pbuffer_height = PBUFFER_MAX_HEIGHT;
    config->max_pbuffer_size = PBUFFER_MAX_PIXELS;
    config->samples_per_pixel = 0;
    config->sample_buffers_num = config->samples_per_pixel > 0 ? 1 : 0;
    config->luminance_size = 0;
    config->buffer_size = 0;
    config->frame_buffer_level = 0;
    config->color_buffer_type = EGL_RGB_BUFFER;

    int transparent = 0, transparent_attrib = WGL_TRANSPARENT_ARB;
    if (!wgl_display->wgl_ext->wglGetPixelFormatAttribivARB(
            dummy_ctx, id, 0, 1, &transparent_attrib, &transparent)) goto fail;
    if (transparent)
    {
        config->transparent_type = EGL_TRANSPARENT_RGB;
        int transparent_red_attrib = WGL_TRANSPARENT_RED_VALUE_ARB;
        if (!wgl_display->wgl_ext->wglGetPixelFormatAttribivARB(
                dummy_ctx, id, 0, 1, &transparent_red_attrib,
                &config->trans_red_val)) goto fail;

        int transparent_green_attrib = WGL_TRANSPARENT_GREEN_VALUE_ARB;
        if (!wgl_display->wgl_ext->wglGetPixelFormatAttribivARB(
                dummy_ctx, id, 0, 1, &transparent_green_attrib,
                &config->trans_green_val)) goto fail;

        int transparent_blue_attrib = WGL_TRANSPARENT_BLUE_VALUE_ARB;
        if (!wgl_display->wgl_ext->wglGetPixelFormatAttribivARB(
                dummy_ctx, id, 0, 1, &transparent_blue_attrib,
                &config->trans_blue_val)) goto fail;
    }
    else
    {
        config->transparent_type = EGL_NONE;
    }

    config->red_size = pfd->cRedBits;
    config->green_size = pfd->cGreenBits;
    config->blue_size = pfd->cBlueBits;
    config->alpha_size = pfd->cAlphaBits;
    config->depth_size = pfd->cDepthBits;
    config->stencil_size = pfd->cStencilBits;

    config->buffer_size = config->red_size + config->green_size + config->blue_size + config->alpha_size;
    config->conformant = ((config->buffer_size > 0) && (config->caveat != EGL_NON_CONFORMANT_CONFIG)) ? config->renderable_type : 0;
    format_copy = (PIXELFORMATDESCRIPTOR *)malloc(sizeof(*format_copy));
    if (format_copy == NULL) {
        goto fail;
    }
    *format_copy = *pfd;
    config->pixel_format = format_copy;
    config->framebuffer_target_android = (config->buffer_size == 16 || config->buffer_size == 32) ? EGL_TRUE : EGL_FALSE;

    if (!add_config(display, config)) {
        free(format_copy);
        free(config);
    }
    return;

fail:
    free(format_copy);
    free(config);
}

HWND create_dummy_window()
{
    WNDCLASSEX wcx;
    HINSTANCE instance = GetModuleHandleA(NULL);
    ATOM class_atom;

    if (instance == NULL) {
        express_printf("Cannot resolve module instance for WGL dummy window\n");
        return NULL;
    }

    ZeroMemory(&wcx, sizeof(wcx));
    wcx.cbSize = sizeof(wcx);
    wcx.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wcx.lpfnWndProc = dummy_window_proc;
    wcx.cbWndExtra = sizeof(void *);
    wcx.hInstance = instance;
    wcx.lpszClassName = "DummyWin";

    class_atom = RegisterClassEx(&wcx);
    if (class_atom == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        express_printf("RegisterClassEx for WGL dummy window failed: %lu\n",
                       (unsigned long)GetLastError());
        return NULL;
    }

    HWND hwnd = CreateWindowEx(WS_EX_CLIENTEDGE,
                               "DummyWin",
                               "Dummy",
                               WS_POPUP,
                               0,
                               0,
                               1,
                               1,
                               NULL,
                               NULL,
                               instance,
                               NULL);
    if (hwnd == NULL) {
        express_printf("CreateWindowEx for WGL dummy window failed: %lu\n",
                       (unsigned long)GetLastError());
    }
    return hwnd;
}

LRESULT CALLBACK dummy_window_proc(HWND hwnd, UINT u_msg, WPARAM w_param, LPARAM l_param)
{
    return DefWindowProc(hwnd, u_msg, w_param, l_param);
}

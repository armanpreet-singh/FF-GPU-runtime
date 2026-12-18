/**
 * @file egl_sync.c
 * @author Di Gao
 * @brief Create and handling sync objects
 * @version 0.1
 * @date 2022-08-02
 *
 * @copyright Copyright (c) 2021
 *
 */
#include <stdint.h>
#include "express-gpu/egl_sync.h"
#include "express-gpu/express_gpu_backend.h"

#include "express-gpu/glv3_resource.h"

EGLBoolean d_eglWaitGL(void *context)
{

    glFinish();
    return EGL_TRUE;
}

EGLBoolean d_eglWaitNative(void *context, EGLint engine)
{

    glFinish();
    return EGL_TRUE;
}

EGLBoolean d_eglWaitClient(void *context)
{

    glFinish();
    return EGL_TRUE;
}

EGLBoolean d_eglGetSyncAttrib(void *context, EGLDisplay dpy, EGLSync sync, EGLint attribute, EGLAttrib *value)
{
    unsigned int guest_sync_int = (unsigned int)(uint64_t)sync;
    Render_Thread_Context *thread_context = (Render_Thread_Context *)context;
    Process_Context *process_context = thread_context->process_context;
    Resource_Map_Status *status = process_context->egl_sync_resource;
    GLsync host_sync;

    g_mutex_lock(&process_context->egl_sync_lock);
    host_sync = (GLsync)get_host_resource_id(status, guest_sync_int);
    if (host_sync == NULL || attribute != EGL_SYNC_STATUS)
    {
        g_mutex_unlock(&process_context->egl_sync_lock);
        printf("error! eglGetSyncAttrib guest sync %u host sync %p, opengl_context %p, attribute %x\n",
            guest_sync_int, (void *)host_sync,
            (void *)thread_context->opengl_context, attribute);
        if (attribute == EGL_SYNC_STATUS && value != NULL)
        {
            *value = EGL_UNSIGNALED;
        }
        return EGL_TRUE;
    }

    if (thread_context->opengl_context == NULL)
    {
        printf("eglGetSyncAttrib with null opengl context\n");
        express_gpu_backend_make_current(
            dummy_window_for_sync, express_gpu_sync_context_mode());
    }

    GLint now_status = 0;
    GLsizei len = 0;
    glGetSynciv(host_sync, GL_SYNC_STATUS, (GLsizei)sizeof(GLint), &len, &now_status);

    if (thread_context->opengl_context == NULL)
    {
        express_gpu_backend_make_current(NULL, express_gpu_sync_context_mode());
    }
    g_mutex_unlock(&process_context->egl_sync_lock);

    if (now_status == GL_SIGNALED)
    {
        *value = EGL_SIGNALED;
    }
    else if (now_status == GL_UNSIGNALED)
    {
        *value = EGL_UNSIGNALED;
    }

    return EGL_TRUE;
}

void d_eglCreateSync(void *context, EGLDisplay dpy, EGLenum type, const EGLAttrib *attrib_list, EGLSync guest_sync)
{
    Render_Thread_Context *thread_context = (Render_Thread_Context *)context;
    Process_Context *process_context = thread_context->process_context;
    Resource_Map_Status *status = process_context->egl_sync_resource;
    unsigned int guest_sync_int = (unsigned int)(uintptr_t)guest_sync;
    GLsync host_sync;
    unsigned long long host_sync_long;
    int map_result = 0;

    (void)dpy;
    (void)type;
    (void)attrib_list;

    if (thread_context->opengl_context == NULL)
    {
        printf("eglCreateSync with null opengl context\n");
        express_gpu_backend_make_current(
            dummy_window_for_sync, express_gpu_sync_context_mode());
    }

    host_sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

    host_sync_long = (unsigned long long)(uintptr_t)host_sync;
    if (guest_sync_int != 0 && host_sync != NULL)
    {
        g_mutex_lock(&process_context->egl_sync_lock);
        map_result = create_host_map_ids(status, 1, &guest_sync_int, &host_sync_long);
        g_mutex_unlock(&process_context->egl_sync_lock);
    }

    printf("[FF-TRACE] SYNC_CREATE process=%p thread=%p guest=%u host=%p type=%x mapped=%d\n",
        (void *)process_context, (void *)thread_context,
        guest_sync_int, (void *)host_sync, type, map_result);
    fflush(stdout);

    if (map_result == 0 && host_sync != NULL)
    {
        glDeleteSync(host_sync);
    }

    if (thread_context->opengl_context == NULL)
    {
        express_gpu_backend_make_current(NULL, express_gpu_sync_context_mode());
    }
}

EGLBoolean d_eglDestroySync(void *context, EGLDisplay dpy, EGLSync sync)
{
    unsigned int guest_sync_int = (unsigned int)(uintptr_t)sync;
    Render_Thread_Context *thread_context = (Render_Thread_Context *)context;
    Process_Context *process_context = thread_context->process_context;
    Resource_Map_Status *status = process_context->egl_sync_resource;
    GLsync host_sync;

    (void)dpy;
    g_mutex_lock(&process_context->egl_sync_lock);
    if (!guest_has_resource_id(status, guest_sync_int))
    {
        g_mutex_unlock(&process_context->egl_sync_lock);
        return EGL_FALSE;
    }

    host_sync = (GLsync)get_host_resource_id(status, guest_sync_int);
    remove_host_map_ids(status, 1, &guest_sync_int);
    if (host_sync != NULL)
    {
        if (thread_context->opengl_context == NULL)
        {
            send_message_to_main_window(MAIN_DESTROY_ONE_SYNC, host_sync);
        }
        else
        {
            glDeleteSync(host_sync);
        }
    }
    g_mutex_unlock(&process_context->egl_sync_lock);

    return EGL_TRUE;
}

EGLBoolean d_eglWaitSync(void *context, EGLDisplay dpy, EGLSync sync, EGLint flags)
{
    unsigned int guest_sync_int = (unsigned int)(uintptr_t)sync;
    Render_Thread_Context *thread_context = (Render_Thread_Context *)context;
    Process_Context *process_context = thread_context->process_context;
    Resource_Map_Status *status = process_context->egl_sync_resource;
    GLsync host_sync;

    (void)dpy;
    (void)flags;
    g_mutex_lock(&process_context->egl_sync_lock);
    host_sync = (GLsync)get_host_resource_id(status, guest_sync_int);
    if (host_sync != NULL)
    {
        if (thread_context->opengl_context == NULL)
        {
            express_gpu_backend_make_current(
                dummy_window_for_sync, express_gpu_sync_context_mode());
        }
        glWaitSync(host_sync, 0, GL_TIMEOUT_IGNORED);
        if (thread_context->opengl_context == NULL)
        {
            express_gpu_backend_make_current(NULL, express_gpu_sync_context_mode());
        }
    }
    g_mutex_unlock(&process_context->egl_sync_lock);

    return host_sync != NULL ? EGL_TRUE : EGL_FALSE;
}

EGLint d_eglClientWaitSync(void *context, EGLDisplay dpy, EGLSync sync, EGLint flags, EGLTime timeout)
{
    unsigned int guest_sync_int = (unsigned int)(uintptr_t)sync;
    GLenum ret = 0;
    Render_Thread_Context *thread_context = (Render_Thread_Context *)context;
    Process_Context *process_context = thread_context->process_context;
    Resource_Map_Status *status = process_context->egl_sync_resource;
    GLsync host_sync;

    (void)dpy;
    g_mutex_lock(&process_context->egl_sync_lock);
    host_sync = (GLsync)get_host_resource_id(status, guest_sync_int);
    if (host_sync != NULL)
    {
        if (thread_context->opengl_context == NULL)
        {
            printf("eglClientWaitSync with null opengl context\n");
            express_gpu_backend_make_current(
                dummy_window_for_sync, express_gpu_sync_context_mode());
        }
        if ((flags & EGL_SYNC_FLUSH_COMMANDS_BIT) != 0)
        {
            glFlush();
        }
        ret = glClientWaitSync(host_sync, 0, (GLuint64)timeout);
        if (thread_context->opengl_context == NULL)
        {
            express_gpu_backend_make_current(NULL, express_gpu_sync_context_mode());
        }
        g_mutex_unlock(&process_context->egl_sync_lock);

        if (ret == GL_TIMEOUT_EXPIRED)
        {
            return EGL_TIMEOUT_EXPIRED;
        }
        if (ret == GL_CONDITION_SATISFIED || ret == GL_ALREADY_SIGNALED)
        {
            return EGL_CONDITION_SATISFIED;
        }
        return EGL_FALSE;
    }
    g_mutex_unlock(&process_context->egl_sync_lock);

    printf("[FF-TRACE] SYNC_MISSING process=%p thread=%p guest=%u\n",
        (void *)process_context, (void *)thread_context, guest_sync_int);
    fflush(stdout);
    return EGL_FALSE;
}

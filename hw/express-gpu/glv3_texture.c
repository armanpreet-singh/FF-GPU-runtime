/**
 * @file glv3_context.c
 * @author Di Gao
 * @brief Translation of OpenGL v3 texture-related functions
 * @version 0.1
 * @date 2022-05-14
 * 
 * @copyright Copyright (c) 2021
 * 
 */

#include <stdint.h>
#include "express-gpu/glv3_texture.h"
#include "express-gpu/express_gpu_backend.h"
#include "express-gpu/glv3_status.h"
#include "express-gpu/glv3_resource.h"

#include "express-gpu/offscreen_render_thread.h"

#include "direct-express/express_log.h"

/* Test-only override to compare EXT DSA image definitions with the
 * bind-to-edit fallback on drivers that expose both paths.
 * Set FF_GPU_FORCE_LEGACY_TEXTURE_IMAGE=1 in the QEMU environment.
 */
static int ff_use_ext_texture_image(void)
{
    static volatile gint ff_logged_override = 0;
    const char *force_legacy = g_getenv("FF_GPU_FORCE_LEGACY_TEXTURE_IMAGE");
    if (force_legacy != NULL && force_legacy[0] != '\0')
    {
        if (g_atomic_int_compare_and_exchange(&ff_logged_override, 0, 1))
        {
            printf("[FF-TRACE] FORCE_LEGACY_TEXTURE_IMAGE enabled; "
                   "EXT DSA image definitions bypassed\n");
            fflush(stdout);
        }
        return 0;
    }
    return DSA_EXT_enable == 1;
}

static void ff_trace_pixel_unpack_state(const char *stage, GLenum target,
                                        GLsizei width, GLsizei height,
                                        GLenum format, GLenum type,
                                        GLint guest_bytes, GLint64 guest_all_len)
{
    static volatile gint trace_count = 0;
    gint call_no = g_atomic_int_add(&trace_count, 1) + 1;
    if (call_no <= 128 || call_no % 1000 == 0)
    {
        GLint alignment = 4;
        GLint row_length = 0;
        GLint skip_pixels = 0;
        GLint skip_rows = 0;
        GLint unpack_buffer = 0;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
        glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row_length);
        glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &skip_pixels);
        glGetIntegerv(GL_UNPACK_SKIP_ROWS, &skip_rows);
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &unpack_buffer);
        printf("[FF-TRACE] PIXEL_UNPACK_STATE call=%d stage=%s target=0x%x "
               "size=%dx%d format=0x%x type=0x%x guest_bytes=%d "
               "guest_all_len=%lld alignment=%d row_length=%d "
               "skip_pixels=%d skip_rows=%d pbo=%d\\n",
               call_no, stage, target, width, height, format, type,
               guest_bytes, (long long)guest_all_len, alignment,
               row_length, skip_pixels, skip_rows, unpack_buffer);
        fflush(stdout);
    }
}

void prepare_unpack_texture(void *context, Guest_Mem *guest_mem, int start_loc, int end_loc);

void prepare_unpack_texture(void *context, Guest_Mem *guest_mem, int start_loc, int end_loc)
{
    static volatile gint ff_unpack_trace_count = 0;
    gint ff_unpack_trace_no =
        g_atomic_int_add(&ff_unpack_trace_count, 1) + 1;

    if (ff_unpack_trace_no <= 96 ||
        ff_unpack_trace_no % 1000 == 0)
    {
        printf("[FF-TRACE] TEXTURE_UNPACK_TRACE "
               "call=%d context=%p guest_mem=%p "
               "start=%d end=%d bytes=%d\n",
               ff_unpack_trace_no, context, (void *)guest_mem,
               start_loc, end_loc, end_loc - start_loc);
        fflush(stdout);
    }

    Opengl_Context *opengl_context = (Opengl_Context *)context;
    Bound_Buffer *bound_buffer = &(opengl_context->bound_buffer_status);
    Buffer_Status *status = &(bound_buffer->buffer_status);
    GLint asyn_texture = bound_buffer->asyn_unpack_texture_buffer;

    if (DSA_enable == 1)
    {
        glNamedBufferData(asyn_texture, end_loc, NULL, GL_STREAM_DRAW);

        GLubyte *map_pointer = glMapNamedBufferRange(asyn_texture, start_loc, end_loc - start_loc, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT);

        if (ff_unpack_trace_no <= 96 ||
            ff_unpack_trace_no % 1000 == 0)
        {
            printf("[FF-TRACE] TEXTURE_UNPACK_MAP_RESULT "
                   "branch=DSA call=%d guest_all_len=%lld "
                   "mapped=%p start=%d end=%d bytes=%d\n",
                   ff_unpack_trace_no,
                   (long long)guest_mem->all_len,
                   (void *)map_pointer,
                   start_loc, end_loc, end_loc - start_loc);
            fflush(stdout);
        }

        guest_write(guest_mem, map_pointer, start_loc, end_loc - start_loc);

        if (map_pointer != NULL && ff_unpack_trace_no <= 96)
        {
            int ff_sample_len = end_loc - start_loc;
            if (ff_sample_len > 16)
                ff_sample_len = 16;

            if (ff_sample_len > 0)
            {
                printf("[FF-TRACE] TEXTURE_UNPACK_COPY_SAMPLE "
                       "branch=DSA call=%d bytes=",
                       ff_unpack_trace_no);
                for (int ff_i = 0; ff_i < ff_sample_len; ff_i++)
                    printf("%02x", (unsigned int)map_pointer[ff_i]);
                printf("\n");
                fflush(stdout);
            }
        }

        glUnmapNamedBuffer(asyn_texture);

        if (status->host_pixel_unpack_buffer != asyn_texture)
        {
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, asyn_texture);
            status->host_pixel_unpack_buffer = asyn_texture;
        }
    }
    else
    {
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, asyn_texture);
        status->host_pixel_unpack_buffer = asyn_texture;

        glBufferData(GL_PIXEL_UNPACK_BUFFER, end_loc, NULL, GL_STREAM_DRAW);

        GLubyte *map_pointer = glMapBufferRange(GL_PIXEL_UNPACK_BUFFER, start_loc, end_loc - start_loc, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT);

        if (ff_unpack_trace_no <= 96 ||
            ff_unpack_trace_no % 1000 == 0)
        {
            printf("[FF-TRACE] TEXTURE_UNPACK_MAP_RESULT "
                   "branch=BOUND call=%d guest_all_len=%lld "
                   "mapped=%p start=%d end=%d bytes=%d\n",
                   ff_unpack_trace_no,
                   (long long)guest_mem->all_len,
                   (void *)map_pointer,
                   start_loc, end_loc, end_loc - start_loc);
            fflush(stdout);
        }

        guest_write(guest_mem, map_pointer, start_loc, end_loc - start_loc);

        if (map_pointer != NULL && ff_unpack_trace_no <= 96)
        {
            int ff_sample_len = end_loc - start_loc;
            if (ff_sample_len > 16)
                ff_sample_len = 16;

            if (ff_sample_len > 0)
            {
                printf("[FF-TRACE] TEXTURE_UNPACK_COPY_SAMPLE "
                       "branch=BOUND call=%d bytes=",
                       ff_unpack_trace_no);
                for (int ff_i = 0; ff_i < ff_sample_len; ff_i++)
                    printf("%02x", (unsigned int)map_pointer[ff_i]);
                printf("\n");
                fflush(stdout);
            }
        }

        glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
    }
    express_printf("unpack texture start %d end %d\n", start_loc, end_loc);
}

void d_glTexImage2D_without_bound(void *context, GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, GLint buf_len, const void *pixels)
{
    static volatile gint ff_teximage_memory_count = 0;
    gint ff_teximage_memory_no =
        g_atomic_int_add(&ff_teximage_memory_count, 1) + 1;

    if (ff_teximage_memory_no <= 96 ||
        ff_teximage_memory_no % 1000 == 0)
    {
        printf("[FF-TRACE] TEXIMAGE2D_MEMORY_TRACE "
               "call=%d context=%p target=0x%x level=%d "
               "internal=0x%x size=%dx%d format=0x%x "
               "type=0x%x buf_len=%d pixels=%p\n",
               ff_teximage_memory_no, context, target, level,
               internalformat, width, height, format, type,
               buf_len, pixels);
        fflush(stdout);
    }


    Guest_Mem *guest_mem = (Guest_Mem *)pixels;

    if (ff_teximage_memory_no <= 128 ||
        ff_teximage_memory_no % 1000 == 0)
    {
        printf("[FF-TRACE] TEXIMAGE2D_PAYLOAD_DETAIL "
               "call=%d guest_all_len=%lld buf_len=%d "
               "size=%dx%d internal=0x%x format=0x%x "
               "type=0x%x pixels=%p\n",
               ff_teximage_memory_no,
               (long long)guest_mem->all_len,
               buf_len, width, height,
               internalformat, format, type, pixels);
        fflush(stdout);
    }

    Opengl_Context *opengl_context = (Opengl_Context *)context;
    Buffer_Status *status = &(opengl_context->bound_buffer_status.buffer_status);

    GLuint bind_texture = get_guest_binding_texture(context, target);

    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (guest_mem->all_len == 0)
    {

        if (ff_teximage_memory_no <= 128 ||
            ff_teximage_memory_no % 1000 == 0)
        {
            printf("[FF-TRACE] TEXTURE_UPLOAD_STORAGE_ONLY "
                   "call=%d size=%dx%d guest_all_len=0 "
                   "buf_len=%d format=0x%x type=0x%x\n",
                   ff_teximage_memory_no,
                   width, height, buf_len, format, type);
            fflush(stdout);
        }

        if (status->host_pixel_unpack_buffer != 0)
        {
            status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }

        if (ff_use_ext_texture_image())
        {
            glTextureImage2DEXT(bind_texture, target, level, internalformat, width, height, border, format, type, NULL);
        }
        else
        {
            /* Core DSA does not provide EXT image-definition entry points. */
            texture_binding_status_sync(context, target);
            glTexImage2D(target, level, internalformat, width, height, border, format, type, NULL);
        }

        return;
    }

    int start_loc = 0, end_loc = buf_len;

    prepare_unpack_texture(context, guest_mem, start_loc, end_loc);

    if (ff_use_ext_texture_image())
    {
        glTextureImage2DEXT(bind_texture, target, level, internalformat, width, height, border, format, type, NULL);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glTexImage2D(target, level, internalformat, width, height, border, format, type, NULL);
    }
}

void d_glTexImage2D_with_bound(void *context, GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, GLintptr pixels)
{
    static volatile gint ff_teximage_pbo_count = 0;
    gint ff_teximage_pbo_no =
        g_atomic_int_add(&ff_teximage_pbo_count, 1) + 1;

    if (ff_teximage_pbo_no <= 96 ||
        ff_teximage_pbo_no % 1000 == 0)
    {
        printf("[FF-TRACE] TEXIMAGE2D_PBO_TRACE "
               "call=%d context=%p target=0x%x level=%d "
               "internal=0x%x size=%dx%d format=0x%x "
               "type=0x%x offset=%lld\n",
               ff_teximage_pbo_no, context, target, level,
               internalformat, width, height, format, type,
               (long long)pixels);
        fflush(stdout);
    }

    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);

    GLuint bind_texture = get_guest_binding_texture(context, target);

    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (ff_use_ext_texture_image())
    {
        glTextureImage2DEXT(bind_texture, target, level, internalformat, width, height, border, format, type, (void *)pixels);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glTexImage2D(target, level, internalformat, width, height, border, format, type, (void *)pixels);
    }
}

void d_glTexSubImage2D_without_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, GLint buf_len, const void *pixels)
{
    static volatile gint ff_texsub_memory_count = 0;
    gint ff_texsub_memory_no =
        g_atomic_int_add(&ff_texsub_memory_count, 1) + 1;

    if (ff_texsub_memory_no <= 96 ||
        ff_texsub_memory_no % 1000 == 0)
    {
        printf("[FF-TRACE] TEXSUBIMAGE2D_MEMORY_TRACE "
               "call=%d context=%p target=0x%x level=%d "
               "offset=%d,%d size=%dx%d format=0x%x "
               "type=0x%x buf_len=%d pixels=%p\n",
               ff_texsub_memory_no, context, target, level,
               xoffset, yoffset, width, height, format, type,
               buf_len, pixels);
        fflush(stdout);
    }


    Guest_Mem *guest_mem = (Guest_Mem *)pixels;

    Opengl_Context *opengl_context = (Opengl_Context *)context;
    GLuint bind_texture = get_guest_binding_texture(context, target);

    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    Texture_Binding_Status *texture_status = &(opengl_context->texture_binding_status);
    Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);

    ff_trace_pixel_unpack_state("memory-subimage", target, width, height,
                                format, type, buf_len, guest_mem->all_len);

    if (guest_mem->all_len == 0)
    {
        if (buffer_status->host_pixel_unpack_buffer != 0)
        {
            buffer_status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }
        printf("error! glTexSubImage2D get NULL data! target %x level %d xoffset %d yoffset %d width %d height %d format %x type %x buf_len %d",
               target, level, xoffset, yoffset, (int)width, (int)height, format, type, buf_len);
        if (DSA_enable == 1)
        {

            glTextureSubImage2D(bind_texture, level, xoffset, yoffset, width, height, format, type, NULL);
            return;
        }
        else
        {

            glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, NULL);
            return;
        }
    }

    int start_loc = 0, end_loc = buf_len;

    prepare_unpack_texture(context, guest_mem, start_loc, end_loc);

    if (DSA_enable == 1)
    {
        if (target == GL_TEXTURE_CUBE_MAP_POSITIVE_X ||
            target == GL_TEXTURE_CUBE_MAP_POSITIVE_Y ||
            target == GL_TEXTURE_CUBE_MAP_POSITIVE_Z ||
            target == GL_TEXTURE_CUBE_MAP_NEGATIVE_X ||
            target == GL_TEXTURE_CUBE_MAP_NEGATIVE_Y ||
            target == GL_TEXTURE_CUBE_MAP_NEGATIVE_Z)
        {
            texture_binding_status_sync(context, target);
            glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, 0);
        }
        else
        {
            glTextureSubImage2D(bind_texture, level, xoffset, yoffset, width, height, format, type, 0);
        }
    }
    else
    {
        if (target == GL_TEXTURE_EXTERNAL_OES)
        {
            if (texture_status->host_current_active_texture != 0)
            {
                glActiveTexture(GL_TEXTURE0);
            }
            glBindTexture(GL_TEXTURE_2D, texture_status->current_texture_external);

            glTexSubImage2D(GL_TEXTURE_2D, level, xoffset, yoffset, width, height, format, type, 0);
            glBindTexture(GL_TEXTURE_2D, texture_status->host_current_texture_2D[0]);
            if (texture_status->host_current_active_texture != 0)
            {
                glActiveTexture(texture_status->host_current_active_texture + GL_TEXTURE0);
            }
        }
        else
        {
            glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, 0);
        }
    }

    Graphic_Buffer *gbuffer = NULL;
    if (target == GL_TEXTURE_2D)
    {
        gbuffer = texture_status->current_2D_gbuffer;
    }
    else if (target == GL_TEXTURE_EXTERNAL_OES)
    {
        gbuffer = texture_status->current_external_gbuffer;
    }
    if (gbuffer != NULL && gbuffer->usage_type == GBUFFER_TYPE_NATIVE)
    {
        set_global_gbuffer_type(gbuffer->gbuffer_id, GBUFFER_TYPE_BITMAP);
        gbuffer->usage_type = GBUFFER_TYPE_BITMAP;
        gbuffer->remain_life_time = MAX_BITMAP_LIFE_TIME;
    }
}

void d_glTexSubImage2D_with_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, GLintptr pixels)
{
    static volatile gint ff_texsub_pbo_count = 0;
    gint ff_texsub_pbo_no =
        g_atomic_int_add(&ff_texsub_pbo_count, 1) + 1;

    if (ff_texsub_pbo_no <= 96 ||
        ff_texsub_pbo_no % 1000 == 0)
    {
        printf("[FF-TRACE] TEXSUBIMAGE2D_PBO_TRACE "
               "call=%d context=%p target=0x%x level=%d "
               "offset=%d,%d size=%dx%d format=0x%x "
               "type=0x%x pixels_offset=%lld\n",
               ff_texsub_pbo_no, context, target, level,
               xoffset, yoffset, width, height, format, type,
               (long long)pixels);
        fflush(stdout);
    }

    Opengl_Context *opengl_context = (Opengl_Context *)context;

    Texture_Binding_Status *texture_status = &(opengl_context->texture_binding_status);
    GLuint bind_texture = get_guest_binding_texture(context, target);

    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);

    ff_trace_pixel_unpack_state("pbo-subimage", target, width, height,
                                format, type, 0, 0);

    if (DSA_enable == 1)
    {
        glTextureSubImage2D(bind_texture, level, xoffset, yoffset, width, height, format, type, (void *)pixels);
    }
    else
    {
        if (target == GL_TEXTURE_EXTERNAL_OES)
        {
            if (texture_status->host_current_active_texture != 0)
            {
                glActiveTexture(GL_TEXTURE0);
            }
            glBindTexture(GL_TEXTURE_2D, texture_status->current_texture_external);

            glTexSubImage2D(GL_TEXTURE_2D, level, xoffset, yoffset, width, height, format, type, (void *)pixels);
            glBindTexture(GL_TEXTURE_2D, texture_status->host_current_texture_2D[0]);
            if (texture_status->host_current_active_texture != 0)
            {
                glActiveTexture(texture_status->host_current_active_texture + GL_TEXTURE0);
            }
        }
        else
        {
            glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, (void *)pixels);
        }
    }

    Graphic_Buffer *gbuffer = NULL;
    if (target == GL_TEXTURE_2D)
    {
        gbuffer = texture_status->current_2D_gbuffer;
    }
    else if (target == GL_TEXTURE_EXTERNAL_OES)
    {
        gbuffer = texture_status->current_external_gbuffer;
    }
    if (gbuffer != NULL && gbuffer->usage_type == GBUFFER_TYPE_NATIVE)
    {
        set_global_gbuffer_type(gbuffer->gbuffer_id, GBUFFER_TYPE_BITMAP);
        gbuffer->usage_type = GBUFFER_TYPE_BITMAP;
    }
}

void d_glTexImage3D_without_bound(void *context, GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, GLint buf_len, const void *pixels)
{

    Guest_Mem *guest_mem = (Guest_Mem *)pixels;

    Opengl_Context *opengl_context = (Opengl_Context *)context;

    GLuint bind_texture = get_guest_binding_texture(context, target);

    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (guest_mem->all_len == 0)
    {

        Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);

        if (buffer_status->host_pixel_unpack_buffer != 0)
        {
            buffer_status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }

        if (ff_use_ext_texture_image())
        {
            glTextureImage3DEXT(bind_texture, target, level, internalformat, width, height, depth, border, format, type, NULL);
        }
        else
        {
            /* Core DSA does not provide EXT image-definition entry points. */
            texture_binding_status_sync(context, target);
            glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, NULL);
        }
        return;
    }

    int start_loc = 0, end_loc = buf_len;

    express_printf("pixel start loc %d end loc %d\n", start_loc, end_loc);

    prepare_unpack_texture(context, guest_mem, start_loc, end_loc);

    if (ff_use_ext_texture_image())
    {
        glTextureImage3DEXT(bind_texture, target, level, internalformat, width, height, depth, border, format, type, 0);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, 0);
    }
}

void d_glTexImage3D_with_bound(void *context, GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, GLintptr pixels)
{
    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);

    GLuint bind_texture = get_guest_binding_texture(context, target);
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (ff_use_ext_texture_image())
    {
        glTextureImage3DEXT(bind_texture, target, level, internalformat, width, height, depth, border, format, type, (void *)pixels);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glTexImage3D(target, level, internalformat, width, height, depth, border, format, type, (void *)pixels);
    }
}

void d_glTexSubImage3D_without_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, GLint buf_len, const void *pixels)
{

    Guest_Mem *guest_mem = (Guest_Mem *)pixels;

    GLuint bind_texture = get_guest_binding_texture(context, target);
    Opengl_Context *opengl_context = (Opengl_Context *)context;
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (guest_mem->all_len == 0)
    {

        Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);
        if (buffer_status->host_pixel_unpack_buffer != 0)
        {
            buffer_status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }

        if (DSA_enable == 1)
        {
            glTextureSubImage3D(bind_texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, NULL);
        }
        else
        {
            glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, NULL);
        }
        return;
    }

    int start_loc = 0, end_loc = buf_len;

    prepare_unpack_texture(context, guest_mem, start_loc, end_loc);

    if (DSA_enable == 1)
    {
        glTextureSubImage3D(bind_texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, 0);
    }
    else
    {
        glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, 0);
    }
}

void d_glTexSubImage3D_with_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, GLintptr pixels)
{
    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);
    if (DSA_enable == 1)
    {
        GLuint bind_texture = get_guest_binding_texture(context, target);
        if (bind_texture == 0)
        {
            printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
            return;
        }
        glTextureSubImage3D(bind_texture, level, xoffset, yoffset, zoffset, width, height, depth, format, type, (void *)pixels);
    }
    else
    {
        glTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, (void *)pixels);
    }
}

void d_glCompressedTexImage3D_without_bound(void *context, GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, const void *data)
{

    Guest_Mem *guest_mem = (Guest_Mem *)data;

    Opengl_Context *opengl_context = (Opengl_Context *)context;

    GLuint bind_texture = get_guest_binding_texture(context, target);
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (guest_mem->all_len == 0)
    {
        Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);

        if (buffer_status->host_pixel_unpack_buffer != 0)
        {
            buffer_status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }

        if (ff_use_ext_texture_image())
        {
            glCompressedTextureImage3DEXT(bind_texture, target, level, internalformat, width, height, depth, border, imageSize, NULL);
        }
        else
        {
            /* Core DSA does not provide EXT image-definition entry points. */
            texture_binding_status_sync(context, target);
            glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, NULL);
        }
        return;
    }

    prepare_unpack_texture(context, guest_mem, 0, imageSize);

    if (ff_use_ext_texture_image())
    {
        glCompressedTextureImage3DEXT(bind_texture, target, level, internalformat, width, height, depth, border, imageSize, 0);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, 0);
    }
}

void d_glCompressedTexImage3D_with_bound(void *context, GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, GLintptr data)
{

    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);

    GLuint bind_texture = get_guest_binding_texture(context, target);
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (ff_use_ext_texture_image())
    {
        glCompressedTextureImage3DEXT(bind_texture, target, level, internalformat, width, height, depth, border, imageSize, (void *)data);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glCompressedTexImage3D(target, level, internalformat, width, height, depth, border, imageSize, (void *)data);
    }
}

void d_glCompressedTexSubImage3D_without_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, const void *data)
{
    Guest_Mem *guest_mem = (Guest_Mem *)data;

    GLuint bind_texture = get_guest_binding_texture(context, target);
    Opengl_Context *opengl_context = (Opengl_Context *)context;
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (guest_mem->all_len == 0)
    {
        Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);

        if (buffer_status->host_pixel_unpack_buffer != 0)
        {
            buffer_status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }
        if (DSA_enable == 1)
        {
            glCompressedTextureSubImage3D(bind_texture, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, NULL);
        }
        else
        {
            glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, NULL);
        }
        return;
    }

    prepare_unpack_texture(context, guest_mem, 0, imageSize);

    if (DSA_enable == 1)
    {
        glCompressedTextureSubImage3D(bind_texture, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, 0);
    }
    else
    {
        glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, 0);
    }
}

void d_glCompressedTexSubImage3D_with_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, GLintptr data)
{

    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);
    if (DSA_enable == 1)
    {
        GLuint bind_texture = get_guest_binding_texture(context, target);
        if (bind_texture == 0)
        {
            printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
            return;
        }
        glCompressedTextureSubImage3D(bind_texture, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, (void *)data);
    }
    else
    {
        glCompressedTexSubImage3D(target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, (void *)data);
    }
}

void d_glCompressedTexImage2D_without_bound(void *context, GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void *data)
{
    Guest_Mem *guest_mem = (Guest_Mem *)data;

    Opengl_Context *opengl_context = (Opengl_Context *)context;

    GLuint bind_texture = get_guest_binding_texture(context, target);
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (guest_mem->all_len == 0)
    {
        Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);

        if (buffer_status->host_pixel_unpack_buffer != 0)
        {
            buffer_status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }

        if (ff_use_ext_texture_image())
        {
            glCompressedTextureImage2DEXT(bind_texture, target, level, internalformat, width, height, border, imageSize, NULL);
        }
        else
        {
            /* Core DSA does not provide EXT image-definition entry points. */
            texture_binding_status_sync(context, target);
            glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, NULL);
        }

        return;
    }

    prepare_unpack_texture(context, guest_mem, 0, imageSize);

    if (ff_use_ext_texture_image())
    {
        glCompressedTextureImage2DEXT(bind_texture, target, level, internalformat, width, height, border, imageSize, 0);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, 0);
    }
}

void d_glCompressedTexImage2D_with_bound(void *context, GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, GLintptr data)
{

    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);

    GLuint bind_texture = get_guest_binding_texture(context, target);
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (ff_use_ext_texture_image())
    {
        glCompressedTextureImage2DEXT(bind_texture, target, level, internalformat, width, height, border, imageSize, (void *)data);
    }
    else
    {
        /* Core DSA does not provide EXT image-definition entry points. */
        texture_binding_status_sync(context, target);
        glCompressedTexImage2D(target, level, internalformat, width, height, border, imageSize, (void *)data);
    }
}

void d_glCompressedTexSubImage2D_without_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void *data)
{
    Guest_Mem *guest_mem = (Guest_Mem *)data;

    GLuint bind_texture = get_guest_binding_texture(context, target);
    Opengl_Context *opengl_context = (Opengl_Context *)context;
    if (bind_texture == 0)
    {
        printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
        return;
    }

    if (guest_mem->all_len == 0)
    {

        Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);
        if (buffer_status->host_pixel_unpack_buffer != 0)
        {
            buffer_status->host_pixel_unpack_buffer = 0;
            glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        }
        if (DSA_enable == 1)
        {
            glCompressedTextureSubImage2D(bind_texture, level, xoffset, yoffset, width, height, format, imageSize, NULL);
        }
        else
        {
            glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, NULL);
        }
        return;
    }

    prepare_unpack_texture(context, guest_mem, 0, imageSize);

    if (DSA_enable == 1)
    {
        if (target == GL_TEXTURE_CUBE_MAP_POSITIVE_X ||
            target == GL_TEXTURE_CUBE_MAP_POSITIVE_Y ||
            target == GL_TEXTURE_CUBE_MAP_POSITIVE_Z ||
            target == GL_TEXTURE_CUBE_MAP_NEGATIVE_X ||
            target == GL_TEXTURE_CUBE_MAP_NEGATIVE_Y ||
            target == GL_TEXTURE_CUBE_MAP_NEGATIVE_Z)
        {
            texture_binding_status_sync(context, target);
            glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, 0);
        }
        else
        {
            glCompressedTextureSubImage2D(bind_texture, level, xoffset, yoffset, width, height, format, imageSize, 0);
        }
    }
    else
    {
        glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, 0);
    }
}

void d_glCompressedTexSubImage2D_with_bound(void *context, GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, GLintptr data)
{
    buffer_binding_status_sync(context, GL_PIXEL_UNPACK_BUFFER);
    if (DSA_enable == 1)
    {
        GLuint bind_texture = get_guest_binding_texture(context, target);
        if (bind_texture == 0)
        {
            printf("error! %s with texture 0 target %x\n", __FUNCTION__, context);
            return;
        }

        glCompressedTextureSubImage2D(bind_texture, level, xoffset, yoffset, width, height, format, imageSize, (void *)data);
    }
    else
    {
        glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, (void *)data);
    }
}

void d_glReadPixels_without_bound(void *context, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLint buf_len, void *pixels)
{

    Guest_Mem *guest_mem = (Guest_Mem *)pixels;

    if (guest_mem->all_len == 0)
    {

        return;
    }

    int start_loc = 0, end_loc = buf_len;

    Opengl_Context *opengl_context = (Opengl_Context *)context;

    Bound_Buffer *bound_buffer = &(opengl_context->bound_buffer_status);

    Buffer_Status *status = &(bound_buffer->buffer_status);

    GLint asyn_texture = bound_buffer->asyn_pack_texture_buffer;
    glBindBuffer(GL_PIXEL_PACK_BUFFER, asyn_texture);
    status->host_pixel_pack_buffer = asyn_texture;

    if (DSA_enable == 1)
    {
        glNamedBufferData(asyn_texture, end_loc, NULL, GL_STREAM_READ);
    }
    else
    {
        glBufferData(GL_PIXEL_PACK_BUFFER, end_loc, NULL, GL_STREAM_READ);
    }
    glReadPixels(x, y, width, height, format, type, 0);

    GLubyte *map_pointer = NULL;
    if (DSA_enable == 1)
    {
        map_pointer = glMapNamedBufferRange(asyn_texture, start_loc, end_loc - start_loc, GL_MAP_READ_BIT);
    }
    else
    {
        map_pointer = glMapBufferRange(GL_PIXEL_PACK_BUFFER, start_loc, end_loc - start_loc, GL_MAP_READ_BIT);
    }

    guest_read(guest_mem, map_pointer, 0, end_loc - start_loc);

    if (DSA_enable == 1)
    {
        glUnmapNamedBuffer(asyn_texture);
    }
    else
    {
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    }
}

void d_glReadPixels_with_bound(void *context, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLintptr pixels)
{
    buffer_binding_status_sync(context, GL_PIXEL_PACK_BUFFER);
    GLuint pack = 0;

    glReadPixels(x, y, width, height, format, type, (void *)pixels);
}

void d_glReadBuffer_special(void *context, GLenum src)
{
    glReadBuffer(src);
}

void d_glGraphicBufferData(void *t_context, EGLContext ctx, uint64_t gbuffer_id, int width, int height, int buf_len, int row_byte_len, int stride, const void *real_buffer)
{
    static volatile gint ff_gbdata_trace_count = 0;
    gint ff_gbdata_trace_no =
        g_atomic_int_add(&ff_gbdata_trace_count, 1) + 1;

    if (ff_gbdata_trace_no <= 128 ||
        ff_gbdata_trace_no % 500 == 0)
    {
        printf("[FF-TRACE] GRAPHIC_BUFFER_DATA_TRACE "
               "call=%d thread_context=%p egl_context=%p "
               "gbuffer=%016llx size=%dx%d buf_len=%d "
               "row_bytes=%d stride=%d guest_data=%p\n",
               ff_gbdata_trace_no, t_context, (void *)ctx,
               (unsigned long long)gbuffer_id,
               width, height, buf_len, row_byte_len, stride,
               real_buffer);
        fflush(stdout);
    }


    Render_Thread_Context *thread_context = (Render_Thread_Context *)t_context;

    Process_Context *process_context = thread_context->process_context;
    Guest_Mem *guest_mem = (Guest_Mem *)real_buffer;

    Graphic_Buffer *gbuffer;
    int made_current = (thread_context->opengl_context == NULL);

    g_mutex_lock(&process_context->gbuffer_map_lock);
    gbuffer = (Graphic_Buffer *)g_hash_table_lookup(
        process_context->gbuffer_map, (gpointer)(uintptr_t)gbuffer_id);
    if (gbuffer != NULL)
    {
        ATOMIC_LOCK(gbuffer->is_lock);
        if (gbuffer->usage_type != GBUFFER_TYPE_TEXTURE)
        {
            gbuffer->remain_life_time =
                (gbuffer->usage_type == GBUFFER_TYPE_BITMAP
                    ? MAX_BITMAP_LIFE_TIME : MAX_WINDOW_LIFE_TIME);
            if (gbuffer->is_dying == 1)
            {
                gbuffer->is_dying = 0;
                send_message_to_main_window(MAIN_CANCEL_GBUFFER, gbuffer);
            }
        }
    }
    g_mutex_unlock(&process_context->gbuffer_map_lock);

    if (gbuffer == NULL)
    {
        gbuffer = get_gbuffer_from_global_map_locked(gbuffer_id);
    }

    if (gbuffer == NULL)
    {
        return;
    }
    if (width <= 0 || height <= 0 || stride <= 0 ||
        width != gbuffer->width || height != gbuffer->height)
    {
        ATOMIC_UNLOCK(gbuffer->is_lock);
        return;
    }

    Opengl_Context *opengl_context = (Opengl_Context *)thread_context->opengl_context;
    if (opengl_context == NULL)
    {
        opengl_context = (Opengl_Context *)g_hash_table_lookup(process_context->context_map, GUINT_TO_POINTER(ctx));
        if (opengl_context == NULL)
        {
            printf("error! GraphicBufferData get null context!\n");
            ATOMIC_UNLOCK(gbuffer->is_lock);
            return;
        }
        express_gpu_backend_make_current(
            opengl_context->window,
            express_gpu_context_mode_from_independent(opengl_context->independ_mode));
    }

    int real_width = width;
    if (real_width % (stride) != 0)
    {
        real_width = (real_width / stride + 1) * stride;
    }

    int guest_row_byte_len = row_byte_len / width * real_width;

    if (row_byte_len <= 0 || row_byte_len > buf_len / height)
    {
        printf("error! GraphicBuffer Data len error! width %d height %d row_byte_len %d stride %d get len %d\n", width, height, row_byte_len, stride, buf_len);
        if (made_current)
        {
            express_gpu_backend_make_current(NULL,
                express_gpu_context_mode_from_independent(opengl_context->independ_mode));
        }
        ATOMIC_UNLOCK(gbuffer->is_lock);
        return;
    }

    Bound_Buffer *bound_buffer = &(opengl_context->bound_buffer_status);
    GLint asyn_texture = bound_buffer->asyn_unpack_texture_buffer;
    Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);

    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, asyn_texture);

    buffer_status->host_pixel_unpack_buffer = asyn_texture;

    if (DSA_enable == 1)
    {

        glNamedBufferData(asyn_texture, row_byte_len * height, NULL, GL_STREAM_DRAW);
    }
    else
    {

        glBufferData(GL_PIXEL_UNPACK_BUFFER, row_byte_len * height, NULL, GL_STREAM_DRAW);
    }

    GLubyte *map_pointer = NULL;
    if (DSA_enable == 1)
    {
        map_pointer = glMapNamedBufferRange(asyn_texture, 0, row_byte_len * height, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT);
    }
    else
    {
        map_pointer = glMapBufferRange(GL_PIXEL_UNPACK_BUFFER, 0, row_byte_len * height, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_BUFFER_BIT);
    }

    if (ff_gbdata_trace_no <= 128 ||
        ff_gbdata_trace_no % 500 == 0)
    {
        printf("[FF-TRACE] GRAPHIC_BUFFER_MAP_RESULT "
               "call=%d mapped=%p row_bytes=%d height=%d "
               "mapped_extent=%lld guest_row_bytes=%d real_width=%d\n",
               ff_gbdata_trace_no, (void *)map_pointer,
               row_byte_len, height,
               (long long)row_byte_len * (long long)height,
               guest_row_byte_len, real_width);
        fflush(stdout);
    }

    express_printf("glGraphicBufferData id %llx width %d height %d internal_format %x format %x row_byte_len %d buf_len %d\n", gbuffer->gbuffer_id, width, height, gbuffer->internal_format, gbuffer->format, row_byte_len, buf_len);

    if (guest_row_byte_len != row_byte_len)
    {
        for (int i = 0; i < height; i++)
        {

            guest_write(guest_mem, map_pointer + i * row_byte_len, i * guest_row_byte_len, row_byte_len);
        }
    }
    else
    {
        guest_write(guest_mem, map_pointer, 0, row_byte_len * height);
    }

    if (DSA_enable == 1)
    {
        glUnmapNamedBuffer(asyn_texture);

        glTextureSubImage2D(gbuffer->data_texture, 0, 0, 0, gbuffer->width, gbuffer->height, gbuffer->format, gbuffer->pixel_type, NULL);
    }
    else
    {
        glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
        glBindTexture(GL_TEXTURE_2D, gbuffer->data_texture);

        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, gbuffer->width, gbuffer->height, gbuffer->format, gbuffer->pixel_type, NULL);

        Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);
        Texture_Binding_Status *texture_status = &(opengl_context->texture_binding_status);

        glBindTexture(GL_TEXTURE_2D, texture_status->host_current_texture_2D[texture_status->host_current_active_texture]);
    }

    if (gbuffer->data_sync != 0)
    {
        if (gbuffer->delete_sync != 0)
        {
            glDeleteSync(gbuffer->delete_sync);
        }

        gbuffer->delete_sync = gbuffer->data_sync;
        gbuffer->data_sync = 0;
    }

    gbuffer->data_sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

    if (made_current)
    {
        express_gpu_backend_make_current(NULL,
            express_gpu_context_mode_from_independent(opengl_context->independ_mode));
    }
    ATOMIC_UNLOCK(gbuffer->is_lock);
}

void d_glReadGraphicBuffer(void *r_context, EGLContext ctx, uint64_t gbuffer_id, int width, int height, int buf_len, int row_byte_len, int stride, void *real_buffer)
{

    Render_Thread_Context *thread_context = (Render_Thread_Context *)r_context;

    Process_Context *process_context = thread_context->process_context;
    Guest_Mem *guest_mem = (Guest_Mem *)real_buffer;

    Graphic_Buffer *gbuffer;
    int made_current = (thread_context->opengl_context == NULL);

    g_mutex_lock(&process_context->gbuffer_map_lock);
    gbuffer = (Graphic_Buffer *)g_hash_table_lookup(
        process_context->gbuffer_map, (gpointer)(uintptr_t)gbuffer_id);
    if (gbuffer != NULL)
    {
        ATOMIC_LOCK(gbuffer->is_lock);
        if (gbuffer->usage_type != GBUFFER_TYPE_TEXTURE)
        {
            gbuffer->remain_life_time =
                (gbuffer->usage_type == GBUFFER_TYPE_BITMAP
                    ? MAX_BITMAP_LIFE_TIME : MAX_WINDOW_LIFE_TIME);
            if (gbuffer->is_dying == 1)
            {
                gbuffer->is_dying = 0;
                send_message_to_main_window(MAIN_CANCEL_GBUFFER, gbuffer);
            }
        }
    }
    g_mutex_unlock(&process_context->gbuffer_map_lock);

    if (gbuffer == NULL)
    {
        gbuffer = get_gbuffer_from_global_map_locked(gbuffer_id);
    }

    if (gbuffer == NULL)
    {
        printf("error! guest require missing gbuffer %llx\n", (unsigned long long)gbuffer_id);
        return;
    }
    if (width <= 0 || height <= 0 || stride <= 0 ||
        width != gbuffer->width || height != gbuffer->height)
    {
        printf("error! guest require gbuffer data size error %d %d origin %d %d", width, height, gbuffer->width, gbuffer->height);
        ATOMIC_UNLOCK(gbuffer->is_lock);
        return;
    }

    Opengl_Context *opengl_context = (Opengl_Context *)thread_context->opengl_context;
    if (opengl_context == NULL)
    {
        opengl_context = (Opengl_Context *)g_hash_table_lookup(process_context->context_map, GUINT_TO_POINTER(ctx));
        if (opengl_context == NULL)
        {
            printf("error! GraphicBuffer read get null context!\n");
            ATOMIC_UNLOCK(gbuffer->is_lock);
            return;
        }
        express_gpu_backend_make_current(
            opengl_context->window,
            express_gpu_context_mode_from_independent(opengl_context->independ_mode));
    }

    int real_width = width;
    if (real_width % (stride) != 0)
    {
        real_width = (real_width / stride + 1) * stride;
    }

    int guest_row_byte_len = row_byte_len / width * real_width;

    if (row_byte_len <= 0 || row_byte_len > buf_len / height)
    {
        printf("error! GraphicBuffer read Data len error! row %d height %d get len %d\n", row_byte_len, height, buf_len);
        if (made_current)
        {
            express_gpu_backend_make_current(NULL,
                express_gpu_context_mode_from_independent(opengl_context->independ_mode));
        }
        ATOMIC_UNLOCK(gbuffer->is_lock);
        return;
    }

    GLuint temp_buffer;
    glGenBuffers(1, &temp_buffer);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, temp_buffer);
    glBufferData(GL_PIXEL_PACK_BUFFER, row_byte_len * height, NULL, GL_STREAM_READ);

    if (DSA_enable == 1)
    {
        glGetTextureImage(gbuffer->data_texture, 0, gbuffer->format, gbuffer->pixel_type, row_byte_len * gbuffer->height, 0);
    }
    else
    {
        GLint pre_texture = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &pre_texture);

        glBindTexture(GL_TEXTURE_2D, gbuffer->data_texture);

        glGetTexImage(GL_TEXTURE_2D, 0, gbuffer->format, gbuffer->pixel_type, 0);

        if ((GLuint)pre_texture != gbuffer->data_texture)
        {
            glBindTexture(GL_TEXTURE_2D, (GLuint)pre_texture);
        }
    }

    GLint error = glGetError();
    if (error != 0)
    {
        printf("error %x when d_glReadGraphicBuffer width %d height %d internal_format %x format %x row_byte_len %d buf_len %d\n", error, width, height, gbuffer->internal_format, gbuffer->format, row_byte_len, buf_len);
    }

    express_printf("glReadGraphicBuffer id %llx width %d height %d internal_format %x format %x row_byte_len %d buf_len %d\n", gbuffer->gbuffer_id, width, height, gbuffer->internal_format, gbuffer->format, row_byte_len, buf_len);
    GLubyte *map_pointer = NULL;
    if (DSA_enable == 1)
    {
        map_pointer = glMapNamedBufferRange(temp_buffer, 0, row_byte_len * height, GL_MAP_READ_BIT);
    }
    else
    {
        map_pointer = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, row_byte_len * height, GL_MAP_READ_BIT);
    }

    if (guest_row_byte_len != row_byte_len)
    {
        for (int i = 0; i < height; i++)
        {

            guest_read(guest_mem, map_pointer + i * row_byte_len, i * guest_row_byte_len, row_byte_len);
        }
    }
    else
    {
        guest_read(guest_mem, map_pointer, 0, row_byte_len * height);
    }

    glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    glDeleteBuffers(1, &temp_buffer);

    Buffer_Status *buffer_status = &(opengl_context->bound_buffer_status.buffer_status);
    buffer_status->host_pixel_pack_buffer = 0;

    if (made_current)
    {
        express_gpu_backend_make_current(NULL,
            express_gpu_context_mode_from_independent(opengl_context->independ_mode));
    }
    ATOMIC_UNLOCK(gbuffer->is_lock);
}

void d_glFramebufferTexture2D_special(void *context, GLenum target, GLenum attachment, GLenum textarget, GLuint guest_texture, GLint level)
{
    Opengl_Context *opengl_context = (Opengl_Context *)context;
    GLuint host_texture = (GLuint)get_host_texture_id(opengl_context, guest_texture);

    char is_init = set_host_texture_init(opengl_context, guest_texture);

    if (is_init == 2)
    {
        Graphic_Buffer *gbuffer = get_texture_gbuffer_ptr(context, guest_texture);
        if (gbuffer != NULL)
        {
            set_global_gbuffer_type(gbuffer->gbuffer_id, GBUFFER_TYPE_FBO);
        }
        if (textarget == GL_TEXTURE_EXTERNAL_OES)
        {
            textarget = GL_TEXTURE_2D;
        }
    }

    glFramebufferTexture2D(target, attachment, textarget, host_texture, level);
}
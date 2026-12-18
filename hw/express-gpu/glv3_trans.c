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

#include "express-gpu/glv3_trans.h"

#include <string.h>
#include <stdint.h>
#include "express-gpu/express_gpu_gl_string_payload.h"
#include "express-gpu/express_gpu_gl_uniform_payload.h"
#include "express-gpu/express_gpu_gl_draw_tex_payload.h"
#include "express-gpu/express_gpu_gl_flush_mapped_range_payload.h"
#include "express-gpu/express_gpu_gl_unmap_buffer_payload.h"
#include "express-gpu/express_gpu_gl_map_buffer_range_payload.h"
#include "express-gpu/express_gpu_gl_buffer_data_payload.h"
#include "express-gpu/express_gpu_gl_buffer_sub_data_payload.h"
#include "express-gpu/express_gpu_gl_compressed_tex_image_2d_payload.h"
#include "express-gpu/express_gpu_gl_compressed_tex_sub_image_2d_payload.h"
#include "express-gpu/express_gpu_gl_compressed_tex_image_3d_payload.h"
#include "express-gpu/express_gpu_gl_compressed_tex_sub_image_3d_payload.h"
#include "express-gpu/express_gpu_gl_tex_image_2d_payload.h"
#include "express-gpu/express_gpu_gl_tex_image_3d_payload.h"
#include "express-gpu/express_gpu_gl_tex_sub_image_2d_payload.h"
#include "express-gpu/express_gpu_gl_tex_sub_image_3d_payload.h"
#include "express-gpu/express_gpu_gl_printf_payload.h"
#include "express-gpu/express_gpu_gl_bind_egl_image_payload.h"
#include "express-gpu/express_gpu_gl_graphic_buffer_data_payload.h"
#include "express-gpu/express_gpu_gl_query_output.h"
#include "express-gpu/express_gpu_gl_fixed_query.h"
#include "express-gpu/express_gpu_gl_static_values_payload.h"
#include "express-gpu/express_gpu_gl_program_data_payload.h"
#include "express-gpu/express_gpu_gl_bind_image_texture_payload.h"
#include "express-gpu/express_gpu_gl_dispatch_compute_payload.h"
#include "express-gpu/express_gpu_gl_dispatch_compute_indirect_payload.h"
#include "express-gpu/express_gpu_gl_tex_buffer_payload.h"
#include "express-gpu/express_gpu_gl_tex_buffer_range_payload.h"
#include "direct-express/direct_express_sg.h"
#include "express-gpu/offscreen_render_thread.h"

#include "express-gpu/glv3_mem.h"
#include "express-gpu/glv3_texture.h"
#include "express-gpu/glv3_vertex.h"
#include "express-gpu/glv3_resource.h"
#include "express-gpu/glv3_program.h"
#include "express-gpu/glv3_status.h"

#include "express-gpu/glv3_context.h"
#include "express-gpu/gl_helper.h"

#include "express-gpu/glv1.h"


static int glv3_guest_payload_capacity(const Call_Para *para, size_t required_size)
{
    size_t scatter_size = 0;
    if (para == NULL || para->data == NULL || para->data->scatter_data == NULL ||
        para->data->num == 0 || para->data_len < required_size ||
        para->data->all_len < required_size) return 0;
    return direct_express_sg_total(para->data->scatter_data, para->data->num,
        &scatter_size) == DIRECT_EXPRESS_SG_OK && scatter_size >= required_size;
}

static void *glv3_get_guest_payload(const Call_Para *para, size_t required_size,
                                    int *allocated)
{
    int direct_flag = 0;
    void *payload;
    if (allocated == NULL) return NULL;
    *allocated = 0;
    if (!glv3_guest_payload_capacity(para, required_size)) return NULL;
    payload = get_direct_ptr(para->data, &direct_flag);
    if (payload != NULL) return payload;
    if (direct_flag != 0 || required_size == 0) return NULL;
    payload = g_try_malloc(required_size);
    if (payload == NULL) return NULL;
    if (host_guest_buffer_exchange(para->data->scatter_data, para->data->num,
            (unsigned char *)payload, 0, required_size, 1) != DIRECT_EXPRESS_SG_OK) {
        g_free(payload);
        return NULL;
    }
    *allocated = 1;
    return payload;
}

/* Keep texture-command dispatch failures observable without dumping pixel data. */
static int glv3_is_texture_dispatch_command(uint64_t call_id)
{
    return call_id == FUNID_glTexImage2D_with_bound ||
        call_id == FUNID_glTexSubImage2D_with_bound ||
        call_id == FUNID_glTexImage2D_without_bound ||
        call_id == FUNID_glTexSubImage2D_without_bound;
}

static void glv3_trace_texture_dispatch(const char *stage,
    const Direct_Express_Call *call, Opengl_Context *context,
    int returned_params, const Call_Para *params)
{
    printf("[FF-TRACE] TEXTURE_DISPATCH stage=%s raw_id=%llu function_id=%llu "
           "context=%p process=%llu thread=%llu declared_params=%llu "
           "returned_params=%d\n",
           stage, (unsigned long long)call->id,
           (unsigned long long)GET_FUN_ID(call->id), (void *)context,
           (unsigned long long)call->process_id,
           (unsigned long long)call->thread_id,
           (unsigned long long)call->para_num, returned_params);

    if (params != NULL && returned_params > 0) {
        for (int i = 0; i < returned_params; ++i) {
            const Guest_Mem *mem = params[i].data;
            printf("[FF-TRACE] TEXTURE_DISPATCH_PARAM stage=%s index=%d "
                   "descriptor_len=%zu segments=%zu guest_all_len=%zu "
                   "scatter=%p guest_mem=%p\n",
                   stage, i, params[i].data_len,
                   mem != NULL ? mem->num : 0,
                   mem != NULL ? mem->all_len : 0,
                   mem != NULL ? (void *)mem->scatter_data : NULL,
                   (void *)mem);
        }
    }
    fflush(stdout);
}


/* Materialize the fixed FlushMappedBufferRange header into aligned values. */
static int glv3_get_flush_mapped_buffer_range_params(const Call_Para *input,
    GLenum *target, GLintptr *offset, GLsizeiptr *length)
{
    const size_t payload_bytes =
        EXPRESS_GPU_GL_FLUSH_MAPPED_RANGE_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int64_t offset_value = 0;
    int64_t length_value = 0;
    int decoded;

    if (input == NULL || target == NULL || offset == NULL || length == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*offset) != sizeof(offset_value) ||
        sizeof(*length) != sizeof(length_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_flush_mapped_range_payload_layout(payload,
        payload_bytes, &target_value, &offset_value, &length_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *offset = (GLintptr)offset_value;
    *length = (GLsizeiptr)length_value;
    return 1;
}

/* Materialize the fixed BufferData header into aligned GL values. */
static int glv3_get_buffer_data_params(const Call_Para *input, GLenum *target,
    GLsizeiptr *size, GLenum *usage)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_BUFFER_DATA_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int64_t size_value = 0;
    uint32_t usage_value = 0;
    int decoded;

    if (input == NULL || target == NULL || size == NULL || usage == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*size) != sizeof(size_value) ||
        sizeof(*usage) != sizeof(usage_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_buffer_data_payload_layout(payload, payload_bytes,
        &target_value, &size_value, &usage_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *size = (GLsizeiptr)size_value;
    *usage = (GLenum)usage_value;
    return 1;
}

/* Materialize the fixed CompressedTexSubImage2D header into aligned GL values. */
static int glv3_get_compressed_tex_sub_image_2d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLint *xoffset, GLint *yoffset,
    GLsizei *width, GLsizei *height, GLenum *format, GLsizei *image_size)
{
    const size_t payload_bytes =
        EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int32_t level_value = 0;
    int32_t xoffset_value = 0;
    int32_t yoffset_value = 0;
    int32_t width_value = 0;
    int32_t height_value = 0;
    uint32_t format_value = 0;
    int32_t image_size_value = 0;
    int decoded;

    if (input == NULL || target == NULL || level == NULL ||
        xoffset == NULL || yoffset == NULL || width == NULL ||
        height == NULL || format == NULL || image_size == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*xoffset) != sizeof(xoffset_value) ||
        sizeof(*yoffset) != sizeof(yoffset_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*format) != sizeof(format_value) ||
        sizeof(*image_size) != sizeof(image_size_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_compressed_tex_sub_image_2d_payload_layout(
        payload, payload_bytes, &target_value, &level_value, &xoffset_value,
        &yoffset_value, &width_value, &height_value, &format_value,
        &image_size_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *xoffset = (GLint)xoffset_value;
    *yoffset = (GLint)yoffset_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *format = (GLenum)format_value;
    *image_size = (GLsizei)image_size_value;
    return 1;
}

/* Materialize the fixed CompressedTexImage2D header into aligned GL values. */
static int glv3_get_compressed_tex_image_2d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLenum *internalformat, GLsizei *width,
    GLsizei *height, GLint *border, GLsizei *image_size)
{
    const size_t payload_bytes =
        EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_2D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int32_t level_value = 0;
    uint32_t internalformat_value = 0;
    int32_t width_value = 0;
    int32_t height_value = 0;
    int32_t border_value = 0;
    int32_t image_size_value = 0;
    int decoded;

    if (input == NULL || target == NULL || level == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        border == NULL || image_size == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*internalformat) != sizeof(internalformat_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*border) != sizeof(border_value) ||
        sizeof(*image_size) != sizeof(image_size_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_compressed_tex_image_2d_payload_layout(payload,
        payload_bytes, &target_value, &level_value, &internalformat_value,
        &width_value, &height_value, &border_value, &image_size_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *internalformat = (GLenum)internalformat_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *border = (GLint)border_value;
    *image_size = (GLsizei)image_size_value;
    return 1;
}


/* Materialize the fixed CompressedTexImage3D header into aligned GL values. */
static int glv3_get_compressed_tex_image_3d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLenum *internalformat, GLsizei *width,
    GLsizei *height, GLsizei *depth, GLint *border, GLsizei *image_size)
{
    const size_t payload_bytes =
        EXPRESS_GPU_GL_COMPRESSED_TEX_IMAGE_3D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int32_t level_value = 0;
    uint32_t internalformat_value = 0;
    int32_t width_value = 0;
    int32_t height_value = 0;
    int32_t depth_value = 0;
    int32_t border_value = 0;
    int32_t image_size_value = 0;
    int decoded;

    if (input == NULL || target == NULL || level == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        depth == NULL || border == NULL || image_size == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*internalformat) != sizeof(internalformat_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*depth) != sizeof(depth_value) ||
        sizeof(*border) != sizeof(border_value) ||
        sizeof(*image_size) != sizeof(image_size_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_compressed_tex_image_3d_payload_layout(payload,
        payload_bytes, &target_value, &level_value, &internalformat_value,
        &width_value, &height_value, &depth_value, &border_value,
        &image_size_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *internalformat = (GLenum)internalformat_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *depth = (GLsizei)depth_value;
    *border = (GLint)border_value;
    *image_size = (GLsizei)image_size_value;
    return 1;
}


/* Materialize the fixed CompressedTexSubImage3D header into aligned GL values. */
static int glv3_get_compressed_tex_sub_image_3d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLint *xoffset, GLint *yoffset,
    GLint *zoffset, GLsizei *width, GLsizei *height, GLsizei *depth,
    GLenum *format, GLsizei *image_size)
{
    const size_t payload_bytes =
        EXPRESS_GPU_GL_COMPRESSED_TEX_SUB_IMAGE_3D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int32_t level_value = 0;
    int32_t xoffset_value = 0;
    int32_t yoffset_value = 0;
    int32_t zoffset_value = 0;
    int32_t width_value = 0;
    int32_t height_value = 0;
    int32_t depth_value = 0;
    uint32_t format_value = 0;
    int32_t image_size_value = 0;
    int decoded;

    if (input == NULL || target == NULL || level == NULL ||
        xoffset == NULL || yoffset == NULL || zoffset == NULL ||
        width == NULL || height == NULL || depth == NULL ||
        format == NULL || image_size == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*xoffset) != sizeof(xoffset_value) ||
        sizeof(*yoffset) != sizeof(yoffset_value) ||
        sizeof(*zoffset) != sizeof(zoffset_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*depth) != sizeof(depth_value) ||
        sizeof(*format) != sizeof(format_value) ||
        sizeof(*image_size) != sizeof(image_size_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_compressed_tex_sub_image_3d_payload_layout(
        payload, payload_bytes, &target_value, &level_value, &xoffset_value,
        &yoffset_value, &zoffset_value, &width_value, &height_value,
        &depth_value, &format_value, &image_size_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *xoffset = (GLint)xoffset_value;
    *yoffset = (GLint)yoffset_value;
    *zoffset = (GLint)zoffset_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *depth = (GLsizei)depth_value;
    *format = (GLenum)format_value;
    *image_size = (GLsizei)image_size_value;
    return 1;
}

/* Materialize the fixed TexImage2D header into aligned GL values. */
static int glv3_get_tex_image_2d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLint *internalformat, GLsizei *width,
    GLsizei *height, GLint *border, GLenum *format, GLenum *type,
    GLint *buf_len)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0, format_value = 0, type_value = 0;
    int32_t level_value = 0, internalformat_value = 0, width_value = 0;
    int32_t height_value = 0, border_value = 0, buf_len_value = 0;
    int decoded;
    if (input == NULL || target == NULL || level == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        border == NULL || format == NULL || type == NULL || buf_len == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*internalformat) != sizeof(internalformat_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*border) != sizeof(border_value) ||
        sizeof(*format) != sizeof(format_value) ||
        sizeof(*type) != sizeof(type_value) ||
        sizeof(*buf_len) != sizeof(buf_len_value)) return 0;
    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;
    decoded = express_gpu_gl_tex_image_2d_payload_layout(payload, payload_bytes,
        &target_value, &level_value, &internalformat_value, &width_value,
        &height_value, &border_value, &format_value, &type_value,
        &buf_len_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;
    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *internalformat = (GLint)internalformat_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *border = (GLint)border_value;
    *format = (GLenum)format_value;
    *type = (GLenum)type_value;
    *buf_len = (GLint)buf_len_value;
    return 1;
}


/* Materialize the fixed TexImage3D header into aligned GL values. */
static int glv3_get_tex_image_3d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLint *internalformat, GLsizei *width,
    GLsizei *height, GLsizei *depth, GLint *border, GLenum *format,
    GLenum *type, GLint *buf_len)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_TEX_IMAGE_3D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0, format_value = 0, type_value = 0;
    int32_t level_value = 0, internalformat_value = 0, width_value = 0;
    int32_t height_value = 0, depth_value = 0, border_value = 0;
    int32_t buf_len_value = 0;
    int decoded;

    if (input == NULL || target == NULL || level == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        depth == NULL || border == NULL || format == NULL || type == NULL ||
        buf_len == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*internalformat) != sizeof(internalformat_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*depth) != sizeof(depth_value) ||
        sizeof(*border) != sizeof(border_value) ||
        sizeof(*format) != sizeof(format_value) ||
        sizeof(*type) != sizeof(type_value) ||
        sizeof(*buf_len) != sizeof(buf_len_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_tex_image_3d_payload_layout(payload, payload_bytes,
        &target_value, &level_value, &internalformat_value, &width_value,
        &height_value, &depth_value, &border_value, &format_value, &type_value,
        &buf_len_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *internalformat = (GLint)internalformat_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *depth = (GLsizei)depth_value;
    *border = (GLint)border_value;
    *format = (GLenum)format_value;
    *type = (GLenum)type_value;
    *buf_len = (GLint)buf_len_value;
    return 1;
}


/* Materialize the fixed TexSubImage2D header into aligned GL values. */
static int glv3_get_tex_sub_image_2d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLint *xoffset, GLint *yoffset,
    GLsizei *width, GLsizei *height, GLenum *format, GLenum *type,
    GLint *buf_len)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0, format_value = 0, type_value = 0;
    int32_t level_value = 0, xoffset_value = 0, yoffset_value = 0;
    int32_t width_value = 0, height_value = 0, buf_len_value = 0;
    int decoded;

    if (input == NULL || target == NULL || level == NULL ||
        xoffset == NULL || yoffset == NULL || width == NULL ||
        height == NULL || format == NULL || type == NULL || buf_len == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*xoffset) != sizeof(xoffset_value) ||
        sizeof(*yoffset) != sizeof(yoffset_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*format) != sizeof(format_value) ||
        sizeof(*type) != sizeof(type_value) ||
        sizeof(*buf_len) != sizeof(buf_len_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_tex_sub_image_2d_payload_layout(payload,
        payload_bytes, &target_value, &level_value, &xoffset_value,
        &yoffset_value, &width_value, &height_value, &format_value,
        &type_value, &buf_len_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *xoffset = (GLint)xoffset_value;
    *yoffset = (GLint)yoffset_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *format = (GLenum)format_value;
    *type = (GLenum)type_value;
    *buf_len = (GLint)buf_len_value;
    return 1;
}


/* Materialize the fixed TexSubImage3D header into aligned GL values. */
static int glv3_get_tex_sub_image_3d_params(const Call_Para *input,
    GLenum *target, GLint *level, GLint *xoffset, GLint *yoffset,
    GLint *zoffset, GLsizei *width, GLsizei *height, GLsizei *depth,
    GLenum *format, GLenum *type, GLint *buf_len)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_TEX_SUB_IMAGE_3D_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0, format_value = 0, type_value = 0;
    int32_t level_value = 0, xoffset_value = 0, yoffset_value = 0;
    int32_t zoffset_value = 0, width_value = 0, height_value = 0;
    int32_t depth_value = 0, buf_len_value = 0;
    int decoded;

    if (input == NULL || target == NULL || level == NULL ||
        xoffset == NULL || yoffset == NULL || zoffset == NULL ||
        width == NULL || height == NULL || depth == NULL ||
        format == NULL || type == NULL || buf_len == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*level) != sizeof(level_value) ||
        sizeof(*xoffset) != sizeof(xoffset_value) ||
        sizeof(*yoffset) != sizeof(yoffset_value) ||
        sizeof(*zoffset) != sizeof(zoffset_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*depth) != sizeof(depth_value) ||
        sizeof(*format) != sizeof(format_value) ||
        sizeof(*type) != sizeof(type_value) ||
        sizeof(*buf_len) != sizeof(buf_len_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_tex_sub_image_3d_payload_layout(payload,
        payload_bytes, &target_value, &level_value, &xoffset_value,
        &yoffset_value, &zoffset_value, &width_value, &height_value,
        &depth_value, &format_value, &type_value, &buf_len_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *level = (GLint)level_value;
    *xoffset = (GLint)xoffset_value;
    *yoffset = (GLint)yoffset_value;
    *zoffset = (GLint)zoffset_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *depth = (GLsizei)depth_value;
    *format = (GLenum)format_value;
    *type = (GLenum)type_value;
    *buf_len = (GLint)buf_len_value;
    return 1;
}


/* Materialize the fixed glPrintf length header into an aligned GL value. */
static int glv3_get_printf_params(const Call_Para *input, GLint *buf_len)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_PRINTF_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    int32_t buf_len_value = 0;
    int decoded;

    if (input == NULL || buf_len == NULL ||
        sizeof(*buf_len) != sizeof(buf_len_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_printf_payload_layout(payload, payload_bytes,
        &buf_len_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *buf_len = (GLint)buf_len_value;
    return 1;
}


/* Materialize the fixed glGraphicBufferData header into aligned values. */
static int glv3_get_graphic_buffer_data_params(const Call_Para *input,
    EGLContext *context, uint64_t *graphic_buffer_id, int *width,
    int *height, int *buffer_length, int *row_byte_length, int *stride)
{
    const size_t payload_bytes =
        EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint64_t context_value = 0;
    uint64_t buffer_id_value = 0;
    int32_t width_value = 0;
    int32_t height_value = 0;
    int32_t buffer_length_value = 0;
    int32_t row_byte_length_value = 0;
    int32_t stride_value = 0;
    int decoded;

    if (input == NULL || context == NULL || graphic_buffer_id == NULL ||
        width == NULL || height == NULL || buffer_length == NULL ||
        row_byte_length == NULL || stride == NULL ||
        sizeof(*context) != sizeof(context_value) ||
        sizeof(uintptr_t) != sizeof(context_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*buffer_length) != sizeof(buffer_length_value) ||
        sizeof(*row_byte_length) != sizeof(row_byte_length_value) ||
        sizeof(*stride) != sizeof(stride_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_graphic_buffer_data_payload_layout(payload,
        payload_bytes, &context_value, &buffer_id_value, &width_value,
        &height_value, &buffer_length_value, &row_byte_length_value,
        &stride_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *context = (EGLContext)(uintptr_t)context_value;
    *graphic_buffer_id = buffer_id_value;
    *width = (int)width_value;
    *height = (int)height_value;
    *buffer_length = (int)buffer_length_value;
    *row_byte_length = (int)row_byte_length_value;
    *stride = (int)stride_value;
    return 1;
}


/* Materialize the fixed glBindEGLImage header into aligned values. */
static int glv3_get_bind_egl_image_params(const Call_Para *input,
    GLenum *target, uint64_t *image, GLuint *texture,
    GLuint *share_texture, EGLContext *share_ctx)
{
    const size_t payload_bytes =
        EXPRESS_GPU_GL_BIND_EGL_IMAGE_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    uint64_t image_value = 0;
    uint32_t texture_value = 0;
    uint32_t share_texture_value = 0;
    uint64_t share_context_value = 0;
    int decoded;

    if (input == NULL || target == NULL || image == NULL ||
        texture == NULL || share_texture == NULL || share_ctx == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*image) != sizeof(image_value) ||
        sizeof(*texture) != sizeof(texture_value) ||
        sizeof(*share_texture) != sizeof(share_texture_value) ||
        sizeof(*share_ctx) != sizeof(share_context_value) ||
        sizeof(uintptr_t) != sizeof(share_context_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_bind_egl_image_payload_layout(payload,
        payload_bytes, &target_value, &image_value, &texture_value,
        &share_texture_value, &share_context_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *image = image_value;
    *texture = (GLuint)texture_value;
    *share_texture = (GLuint)share_texture_value;
    *share_ctx = (EGLContext)(uintptr_t)share_context_value;
    return 1;
}


/* Materialize the fixed BufferSubData header into aligned GL values. */
static int glv3_get_buffer_sub_data_params(const Call_Para *input,
    GLenum *target, GLintptr *offset, GLsizeiptr *size)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_BUFFER_SUB_DATA_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int64_t offset_value = 0;
    int64_t size_value = 0;
    int decoded;

    if (input == NULL || target == NULL || offset == NULL || size == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*offset) != sizeof(offset_value) ||
        sizeof(*size) != sizeof(size_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_buffer_sub_data_payload_layout(payload,
        payload_bytes, &target_value, &offset_value, &size_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *offset = (GLintptr)offset_value;
    *size = (GLsizeiptr)size_value;
    return 1;
}

/* Materialize the fixed MapBufferRange write header into aligned GL values. */
static int glv3_get_map_buffer_range_write_params(const Call_Para *input,
    GLenum *target, GLintptr *offset, GLsizeiptr *length, GLbitfield *access)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_MAP_BUFFER_RANGE_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int64_t offset_value = 0;
    int64_t length_value = 0;
    uint32_t access_value = 0;
    int decoded;

    if (input == NULL || target == NULL || offset == NULL || length == NULL ||
        access == NULL || sizeof(*target) != sizeof(target_value) ||
        sizeof(*offset) != sizeof(offset_value) ||
        sizeof(*length) != sizeof(length_value) ||
        sizeof(*access) != sizeof(access_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_map_buffer_range_payload_layout(payload,
        payload_bytes, &target_value, &offset_value, &length_value,
        &access_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *offset = (GLintptr)offset_value;
    *length = (GLsizeiptr)length_value;
    *access = (GLbitfield)access_value;
    return 1;
}

/* Materialize the fixed UnmapBuffer target into an aligned host value. */
static int glv3_get_unmap_buffer_target(const Call_Para *input, GLenum *target)
{
    const size_t payload_bytes = EXPRESS_GPU_GL_UNMAP_BUFFER_PAYLOAD_BYTES;
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int decoded;

    if (input == NULL || target == NULL ||
        sizeof(*target) != sizeof(target_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_unmap_buffer_payload_layout(payload,
        payload_bytes, &target_value);
    if (payload_allocated) g_free(payload);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    return 1;
}

/* Materialize the fixed DrawTexiOES record into aligned host values. */
static int glv3_get_draw_tex_i_params(const Call_Para *input,
    GLint *x, GLint *y, GLint *z, GLint *width, GLint *height,
    GLfloat *left_x, GLfloat *right_x, GLfloat *bottom_y, GLfloat *top_y)
{
    const size_t payload_bytes = 9 * sizeof(uint32_t);
    unsigned char *payload = NULL;
    int payload_allocated = 0;
    int32_t coordinates[5] = {0};
    uint32_t texture_coordinate_bits[4] = {0};
    int decoded;

    if (input == NULL || x == NULL || y == NULL || z == NULL ||
        width == NULL || height == NULL || left_x == NULL ||
        right_x == NULL || bottom_y == NULL || top_y == NULL ||
        sizeof(*x) != sizeof(int32_t) || sizeof(*y) != sizeof(int32_t) ||
        sizeof(*z) != sizeof(int32_t) || sizeof(*width) != sizeof(int32_t) ||
        sizeof(*height) != sizeof(int32_t) ||
        sizeof(*left_x) != sizeof(uint32_t) ||
        sizeof(*right_x) != sizeof(uint32_t) ||
        sizeof(*bottom_y) != sizeof(uint32_t) ||
        sizeof(*top_y) != sizeof(uint32_t)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, payload_bytes, &payload_allocated);
    if (payload == NULL) {
        return 0;
    }

    decoded = express_gpu_gl_draw_tex_i_payload_layout(payload, payload_bytes,
        coordinates, texture_coordinate_bits);
    if (payload_allocated) {
        g_free(payload);
    }
    if (!decoded) {
        return 0;
    }

    *x = (GLint)coordinates[0];
    *y = (GLint)coordinates[1];
    *z = (GLint)coordinates[2];
    *width = (GLint)coordinates[3];
    *height = (GLint)coordinates[4];
    memcpy(left_x, &texture_coordinate_bits[0], sizeof(*left_x));
    memcpy(right_x, &texture_coordinate_bits[1], sizeof(*right_x));
    memcpy(bottom_y, &texture_coordinate_bits[2], sizeof(*bottom_y));
    memcpy(top_y, &texture_coordinate_bits[3], sizeof(*top_y));
    return 1;
}

/* Decode the packed renderbuffer multisample record into aligned GL values. */
static int glv3_get_renderbuffer_storage_multisample_params(
    const Call_Para *input, GLenum *target, GLsizei *samples,
    GLenum *internalformat, GLsizei *width, GLsizei *height)
{
    const size_t header_bytes = 5 * sizeof(uint32_t);
    unsigned char *payload;
    int payload_allocated = 0;
    uint32_t target_value = 0;
    int32_t samples_value = 0;
    uint32_t internalformat_value = 0;
    int32_t width_value = 0;
    int32_t height_value = 0;
    int decoded;

    if (input == NULL || target == NULL || samples == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*samples) != sizeof(samples_value) ||
        sizeof(*internalformat) != sizeof(internalformat_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value)) {
        return 0;
    }

    payload = glv3_get_guest_payload(input, header_bytes, &payload_allocated);
    if (payload == NULL) {
        return 0;
    }

    decoded = express_gpu_gl_renderbuffer_storage_multisample_header_decode(
        payload, header_bytes, &target_value, &samples_value,
        &internalformat_value, &width_value, &height_value);
    if (payload_allocated) {
        g_free(payload);
    }
    if (!decoded) {
        return 0;
    }

    *target = (GLenum)target_value;
    *samples = (GLsizei)samples_value;
    *internalformat = (GLenum)internalformat_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    return 1;
}

/* Materialize a counted program-uniform float vector into aligned storage.
 * The guest record begins with GLuint program, GLint location and GLsizei
 * count, followed by count * components tightly packed 32-bit GLfloat values.
 */
static int glv3_get_program_uniform_fv_params(const Call_Para *input,
    size_t components, GLuint *program, GLint *location, GLsizei *count,
    GLfloat **values)
{
    const size_t header_bytes = 3 * sizeof(uint32_t);
    unsigned char *header_payload = NULL;
    unsigned char *payload = NULL;
    GLfloat *aligned_values = NULL;
    int header_allocated = 0;
    int payload_allocated = 0;
    uint32_t program_value = 0;
    int32_t location_value = 0;
    int32_t count_value = 0;
    size_t required_bytes = 0;
    size_t validated_bytes = 0;
    size_t value_bytes = 0;
    int decoded;

    if (program != NULL) *program = 0;
    if (location != NULL) *location = 0;
    if (count != NULL) *count = 0;
    if (values != NULL) *values = NULL;

    if (input == NULL || program == NULL || location == NULL ||
        count == NULL || values == NULL || components == 0 || components > 4 ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*count) != sizeof(count_value) ||
        sizeof(GLfloat) != sizeof(uint32_t)) {
        return 0;
    }

    header_payload = glv3_get_guest_payload(input, header_bytes,
        &header_allocated);
    if (header_payload == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_fv_payload_required_bytes(
        header_payload, header_bytes, components, &required_bytes);
    if (header_allocated) g_free(header_payload);
    if (!decoded || required_bytes < header_bytes ||
        input->data_len < required_bytes) return 0;

    payload = glv3_get_guest_payload(input, required_bytes,
        &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_fv_payload_layout(payload,
        required_bytes, components, &program_value, &location_value,
        &count_value, &validated_bytes);
    if (!decoded || validated_bytes != required_bytes) {
        if (payload_allocated) g_free(payload);
        return 0;
    }

    value_bytes = required_bytes - header_bytes;
    aligned_values = (GLfloat *)g_try_malloc(
        value_bytes != 0 ? value_bytes : sizeof(GLfloat));
    if (aligned_values == NULL) {
        if (payload_allocated) g_free(payload);
        return 0;
    }
    if (value_bytes != 0) {
        memcpy(aligned_values, payload + header_bytes, value_bytes);
    }
    if (payload_allocated) g_free(payload);

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *count = (GLsizei)count_value;
    *values = aligned_values;
    return 1;
}

/* Materialize a counted matrix record into bounded, aligned float storage. */
static int glv3_get_program_uniform_matrix_fv_params(
    const Call_Para *input, size_t components, GLuint *program,
    GLint *location, GLsizei *count, GLboolean *transpose, GLfloat **values)
{
    const size_t header_bytes = 4 * sizeof(uint32_t);
    unsigned char *header_payload = NULL;
    unsigned char *payload = NULL;
    GLfloat *aligned_values = NULL;
    int header_allocated = 0;
    int payload_allocated = 0;
    uint32_t program_value = 0;
    int32_t location_value = 0;
    int32_t count_value = 0;
    uint8_t transpose_value = 0;
    size_t required_bytes = 0;
    size_t validated_bytes = 0;
    size_t value_bytes = 0;
    int decoded;

    if (program != NULL) *program = 0;
    if (location != NULL) *location = 0;
    if (count != NULL) *count = 0;
    if (transpose != NULL) *transpose = 0;
    if (values != NULL) *values = NULL;

    if (input == NULL || program == NULL || location == NULL ||
        count == NULL || transpose == NULL || values == NULL ||
        components == 0 || components > 16 ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*count) != sizeof(count_value) ||
        sizeof(*transpose) != sizeof(transpose_value) ||
        sizeof(GLfloat) != sizeof(uint32_t)) {
        return 0;
    }

    header_payload = glv3_get_guest_payload(input, header_bytes,
        &header_allocated);
    if (header_payload == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_matrix_fv_payload_required_bytes(
        header_payload, header_bytes, components, &required_bytes);
    if (header_allocated) g_free(header_payload);
    if (!decoded || required_bytes < header_bytes ||
        input->data_len < required_bytes) return 0;

    payload = glv3_get_guest_payload(input, required_bytes,
        &payload_allocated);
    if (payload == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_matrix_fv_payload_layout(
        payload, required_bytes, components, &program_value, &location_value,
        &count_value, &transpose_value, &validated_bytes);
    if (!decoded || validated_bytes != required_bytes) {
        if (payload_allocated) g_free(payload);
        return 0;
    }

    value_bytes = required_bytes - header_bytes;
    aligned_values = (GLfloat *)g_try_malloc(
        value_bytes != 0 ? value_bytes : sizeof(GLfloat));
    if (aligned_values == NULL) {
        if (payload_allocated) g_free(payload);
        return 0;
    }
    if (value_bytes != 0) {
        memcpy(aligned_values, payload + header_bytes, value_bytes);
    }
    if (payload_allocated) g_free(payload);

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *count = (GLsizei)count_value;
    *transpose = (GLboolean)transpose_value;
    *values = aligned_values;
    return 1;
}

/* Copy a packed 4x4 GLfixed matrix into aligned host storage. */
static int glv3_copy_fixed_vector_payload(const Call_Para *para,
                                          GLfixed *values,
                                          size_t value_count)
{
    size_t required_bytes;
    size_t validated_bytes = 0;
    int payload_allocated = 0;
    unsigned char *payload;

    if (para == NULL || values == NULL ||
        sizeof(GLfixed) != sizeof(uint32_t) ||
        value_count == 0 || value_count > SIZE_MAX / sizeof(GLfixed)) {
        return 0;
    }

    required_bytes = value_count * sizeof(GLfixed);
    payload = glv3_get_guest_payload(para, required_bytes, &payload_allocated);
    if (payload == NULL) {
        return 0;
    }

    if (!express_gpu_gl_fixed_vector_payload_layout(payload, required_bytes,
            sizeof(GLfixed), value_count, &validated_bytes) ||
        validated_bytes != required_bytes) {
        if (payload_allocated) g_free(payload);
        return 0;
    }

    memcpy(values, payload, validated_bytes);
    if (payload_allocated) g_free(payload);
    return 1;
}

/* Copy an unprefixed packed GLfloat vector into aligned host storage. */
static int glv3_copy_float_vector_payload(const Call_Para *para,
                                          GLfloat *values,
                                          size_t value_count)
{
    size_t required_bytes;
    size_t validated_bytes = 0;
    int payload_allocated = 0;
    unsigned char *payload;

    if (para == NULL || values == NULL ||
        sizeof(GLfloat) != sizeof(uint32_t) ||
        value_count == 0 || value_count > SIZE_MAX / sizeof(GLfloat)) {
        return 0;
    }

    required_bytes = value_count * sizeof(GLfloat);
    payload = glv3_get_guest_payload(para, required_bytes, &payload_allocated);
    if (payload == NULL) {
        return 0;
    }

    if (!express_gpu_gl_fixed_vector_payload_layout(payload, required_bytes,
            sizeof(GLfloat), value_count, &validated_bytes) ||
        validated_bytes != required_bytes) {
        if (payload_allocated) g_free(payload);
        return 0;
    }

    memcpy(values, payload, validated_bytes);
    if (payload_allocated) g_free(payload);
    return 1;
}

/* Materialize a packed GLenum prefix and a fixed-count GLfixed vector. */
static int glv3_get_enum_fixed_vector_payload(const Call_Para *input,
                                              GLenum *enum_value,
                                              GLfixed *values,
                                              size_t value_count)
{
    unsigned char *payload;
    int payload_allocated = 0;
    uint32_t decoded_enum;
    size_t values_offset = 0;
    size_t required_bytes = 0;
    size_t validated_bytes = 0;
    size_t vector_bytes;

    if (input == NULL || enum_value == NULL || values == NULL ||
        sizeof(*enum_value) != sizeof(uint32_t) ||
        sizeof(GLfixed) != sizeof(uint32_t) || value_count == 0 ||
        value_count > (SIZE_MAX - sizeof(uint32_t)) / sizeof(GLfixed)) {
        return 0;
    }

    vector_bytes = value_count * sizeof(GLfixed);
    required_bytes = sizeof(uint32_t) + vector_bytes;
    payload = glv3_get_guest_payload(input, required_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    if (!express_gpu_gl_enum_fixed_vector_payload_layout(payload,
            required_bytes, value_count, &decoded_enum, &values_offset,
            &validated_bytes) ||
        values_offset != sizeof(uint32_t) ||
        validated_bytes != required_bytes) {
        if (payload_allocated) g_free(payload);
        return 0;
    }

    memcpy(values, payload + values_offset, vector_bytes);
    if (payload_allocated) g_free(payload);
    *enum_value = (GLenum)decoded_enum;
    return 1;
}

/* Decode a single GLuint header from bounded guest payload memory. */
static int glv3_get_uint_param(const Call_Para *input, GLuint *value)
{
    unsigned char *temp;
    int temp_allocated = 0;

    if (input == NULL || value == NULL ||
        sizeof(*value) != sizeof(uint32_t) ||
        input->data_len < sizeof(*value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, sizeof(*value), &temp_allocated);
    if (temp == NULL) return 0;

    {
        uint32_t decoded_value;
        int decoded = express_gpu_gl_uint_header_decode(
            temp, sizeof(decoded_value), &decoded_value);
        if (temp_allocated) g_free(temp);
        if (!decoded) return 0;
        *value = (GLuint)decoded_value;
        return 1;
    }
}

/* Decode two GLuint values from a bounded guest payload header. */
static int glv3_get_uint_uint_params(const Call_Para *input,
                                     GLuint *first_uint, GLuint *second_uint)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*first_uint) + sizeof(*second_uint);

    if (first_uint == NULL || second_uint == NULL || input == NULL ||
        input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    {
        uint32_t first_value;
        uint32_t second_value;
        int decoded = express_gpu_gl_two_uint_header_decode(
            temp, header_bytes, &first_value, &second_value);
        if (temp_allocated) g_free(temp);
        if (!decoded) return 0;
        *first_uint = (GLuint)first_value;
        *second_uint = (GLuint)second_value;
        return 1;
    }
}

/* Decode the fixed GLclampx + padded GLboolean sample-coverage record. */
static int glv3_get_fixed_boolean_params(const Call_Para *input,
                                         GLclampx *value,
                                         GLboolean *invert)
{
    unsigned char *temp;
    int temp_allocated = 0;
    int32_t value_bits;
    uint8_t invert_value;
    GLclampx decoded_value;
    int decoded;
    const size_t header_bytes = 2 * sizeof(uint32_t);

    if (input == NULL || value == NULL || invert == NULL ||
        input->data_len < header_bytes ||
        sizeof(*value) != sizeof(value_bits) ||
        sizeof(*invert) != sizeof(invert_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_fixed_boolean_header_decode(temp, header_bytes,
        &value_bits, &invert_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    memcpy(&decoded_value, &value_bits, sizeof(decoded_value));
    *value = decoded_value;
    *invert = (GLboolean)invert_value;
    return 1;
}

/* Decode the fixed GLenum target + GLenum pname + signed GLint parameter header. */
static int glv3_get_enum_enum_glint_params(const Call_Para *input,
                                                  GLenum *target,
                                                  GLenum *pname,
                                                  GLint *param)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 3 * sizeof(uint32_t);
    uint32_t target_value;
    uint32_t pname_value;
    uint32_t param_bits;
    GLint param_value;
    int decoded;

    if (input == NULL || target == NULL || pname == NULL || param == NULL ||
        input->data_len < header_bytes ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*pname) != sizeof(pname_value) ||
        sizeof(*param) != sizeof(param_bits)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_three_uint_header_decode(temp, header_bytes,
        &target_value, &pname_value, &param_bits);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    memcpy(&param_value, &param_bits, sizeof(param_value));
    *target = (GLenum)target_value;
    *pname = (GLenum)pname_value;
    *param = param_value;
    return 1;
}

/* Decode the packed GLenum/GLsizei/GLenum/GLsizei/GLsizei/GLboolean header. */
static int glv3_get_tex_storage_2d_multisample_params(
    const Call_Para *input, GLenum *target, GLsizei *samples,
    GLenum *internalformat, GLsizei *width, GLsizei *height,
    GLboolean *fixedsamplelocations)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 5 * sizeof(uint32_t) + sizeof(uint8_t);
    uint32_t target_value;
    int32_t samples_value;
    uint32_t internalformat_value;
    int32_t width_value;
    int32_t height_value;
    uint8_t fixedsamplelocations_value;
    int decoded;

    if (input == NULL || target == NULL || samples == NULL ||
        internalformat == NULL || width == NULL || height == NULL ||
        fixedsamplelocations == NULL ||
        input->data_len < header_bytes ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*samples) != sizeof(samples_value) ||
        sizeof(*internalformat) != sizeof(internalformat_value) ||
        sizeof(*width) != sizeof(width_value) ||
        sizeof(*height) != sizeof(height_value) ||
        sizeof(*fixedsamplelocations) != sizeof(fixedsamplelocations_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_tex_storage_2d_multisample_header_decode(
        temp, header_bytes, &target_value, &samples_value,
        &internalformat_value, &width_value, &height_value,
        &fixedsamplelocations_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *samples = (GLsizei)samples_value;
    *internalformat = (GLenum)internalformat_value;
    *width = (GLsizei)width_value;
    *height = (GLsizei)height_value;
    *fixedsamplelocations = (GLboolean)fixedsamplelocations_value;
    return 1;
}

/* Materialize a bounded two-enum prefix and pname-sized value vector.
 * A zero fixed_value_count selects gl_pname_size(pname). The first enum is
 * operation-specific (target, coord, light, face, etc.).
 */
static unsigned char *glv3_get_enum_enum_vector_payload(
    const Call_Para *input, size_t element_size, size_t fixed_value_count,
    GLenum *first_enum, GLenum *pname, size_t *value_count,
    size_t *values_offset, int *payload_allocated)
{
    const size_t prefix_bytes = 2 * sizeof(uint32_t);
    unsigned char *header;
    unsigned char *payload;
    int header_allocated = 0;
    size_t required_bytes = 0;
    size_t count;
    size_t offset = 0;
    uint32_t first_enum_value;
    uint32_t pname_value;
    int decoded;

    if (input == NULL || first_enum == NULL || pname == NULL ||
        value_count == NULL || values_offset == NULL ||
        payload_allocated == NULL ||
        sizeof(*first_enum) != sizeof(uint32_t) ||
        sizeof(*pname) != sizeof(uint32_t) ||
        sizeof(GLint) != sizeof(uint32_t) ||
        sizeof(GLfloat) != sizeof(float) ||
        (element_size != sizeof(uint32_t) && element_size != sizeof(float))) {
        return NULL;
    }
    *first_enum = 0;
    *pname = 0;
    *value_count = 0;
    *values_offset = 0;
    *payload_allocated = 0;

    if (input->data_len < prefix_bytes) return NULL;
    header = glv3_get_guest_payload(input, prefix_bytes, &header_allocated);
    if (header == NULL) return NULL;

    decoded = express_gpu_gl_enum_enum_vector_payload_layout(
        header, prefix_bytes, element_size, 0, &first_enum_value, &pname_value,
        &offset, &required_bytes);
    if (header_allocated) g_free(header);
    if (!decoded) return NULL;

    count = fixed_value_count != 0 ? fixed_value_count :
        gl_pname_size((GLenum)pname_value);
    if (count == 0 || count > (SIZE_MAX - prefix_bytes) / element_size) {
        return NULL;
    }
    required_bytes = prefix_bytes + count * element_size;
    if (!glv3_guest_payload_capacity(input, required_bytes)) return NULL;

    payload = glv3_get_guest_payload(input, required_bytes, payload_allocated);
    if (payload == NULL) return NULL;

    {
        uint32_t checked_first_enum;
        uint32_t checked_pname;
        size_t checked_offset = 0;
        size_t checked_bytes = 0;
        decoded = express_gpu_gl_enum_enum_vector_payload_layout(
            payload, required_bytes, element_size, count, &checked_first_enum,
            &checked_pname, &checked_offset, &checked_bytes);
        if (!decoded || checked_bytes != required_bytes ||
            checked_first_enum != first_enum_value ||
            checked_pname != pname_value) {
            if (*payload_allocated) g_free(payload);
            *payload_allocated = 0;
            return NULL;
        }
        *first_enum = (GLenum)checked_first_enum;
        *pname = (GLenum)checked_pname;
        *value_count = count;
        *values_offset = checked_offset;
    }

    return payload;
}

/* Materialize a bounded GLenum prefix followed by a pname-sized value vector. */
static unsigned char *glv3_get_enum_vector_payload(
    const Call_Para *input, size_t element_size, GLenum *pname,
    size_t *value_count, size_t *values_offset, int *payload_allocated)
{
    const size_t prefix_bytes = sizeof(uint32_t);
    unsigned char *header;
    unsigned char *payload;
    int header_allocated = 0;
    size_t count;
    size_t required_bytes;
    uint32_t pname_value;
    uint32_t checked_pname;
    size_t checked_offset = 0;
    size_t checked_bytes = 0;
    int decoded;

    if (input == NULL || pname == NULL || value_count == NULL ||
        values_offset == NULL || payload_allocated == NULL ||
        sizeof(*pname) != sizeof(uint32_t) ||
        (element_size != sizeof(uint32_t) && element_size != sizeof(float))) {
        return NULL;
    }
    *pname = 0;
    *value_count = 0;
    *values_offset = 0;
    *payload_allocated = 0;

    if (input->data_len < prefix_bytes) return NULL;
    header = glv3_get_guest_payload(input, prefix_bytes, &header_allocated);
    if (header == NULL) return NULL;

    decoded = express_gpu_gl_uint_header_decode(header, prefix_bytes,
        &pname_value);
    if (header_allocated) g_free(header);
    if (!decoded) return NULL;

    count = gl_pname_size((GLenum)pname_value);
    if (count == 0 || count > (SIZE_MAX - prefix_bytes) / element_size) {
        return NULL;
    }
    required_bytes = prefix_bytes + count * element_size;
    if (!glv3_guest_payload_capacity(input, required_bytes)) return NULL;

    payload = glv3_get_guest_payload(input, required_bytes, payload_allocated);
    if (payload == NULL) return NULL;

    decoded = express_gpu_gl_enum_vector_payload_layout(payload,
        required_bytes, element_size, count, &checked_pname,
        &checked_offset, &checked_bytes);
    if (!decoded || checked_bytes != required_bytes ||
        checked_pname != pname_value) {
        if (*payload_allocated) g_free(payload);
        *payload_allocated = 0;
        return NULL;
    }

    *pname = (GLenum)checked_pname;
    *value_count = count;
    *values_offset = checked_offset;
    return payload;
}

/* Decode and own a bounded glDiscardFramebufferEXT target/count/attachment list. */
static int glv3_get_discard_framebuffer_params(const Call_Para *input,
                                                GLenum *target,
                                                GLsizei *num_attachments,
                                                GLenum **attachments,
                                                int *attachments_allocated)
{
    const size_t prefix_bytes = 2 * sizeof(uint32_t);
    unsigned char *header = NULL;
    unsigned char *payload = NULL;
    int header_allocated = 0;
    int payload_allocated = 0;
    int32_t count_value;
    uint32_t decoded_target;
    int32_t decoded_count;
    uint32_t *decoded_attachments = NULL;
    GLenum *host_attachments = NULL;
    size_t required_bytes = 0;
    size_t i;
    int decoded;

    if (input == NULL || target == NULL || num_attachments == NULL ||
        attachments == NULL || attachments_allocated == NULL) return 0;
    *target = 0;
    *num_attachments = 0;
    *attachments = NULL;
    *attachments_allocated = 0;

    if (sizeof(*target) != sizeof(uint32_t) ||
        sizeof(*num_attachments) != sizeof(int32_t) ||
        sizeof(GLenum) != sizeof(uint32_t) ||
        input->data_len < prefix_bytes) return 0;

    header = glv3_get_guest_payload(input, prefix_bytes, &header_allocated);
    if (header == NULL) return 0;
    memcpy(&count_value, header + sizeof(uint32_t), sizeof(count_value));

    if (count_value <= 0) {
        decoded = express_gpu_gl_discard_framebuffer_header_decode(
            header, prefix_bytes, &decoded_target, &decoded_count, NULL, 0);
        if (header_allocated) g_free(header);
        if (!decoded) return 0;
        *target = (GLenum)decoded_target;
        *num_attachments = (GLsizei)decoded_count;
        return 1;
    }

    if (!express_gpu_gl_counted_array_bytes_with_prefix(count_value,
            sizeof(uint32_t), prefix_bytes, input->data_len, &required_bytes)) {
        if (header_allocated) g_free(header);
        return 0;
    }
    if (header_allocated) g_free(header);

    payload = glv3_get_guest_payload(input, required_bytes, &payload_allocated);
    if (payload == NULL) return 0;

    decoded_attachments = g_try_malloc((size_t)count_value * sizeof(uint32_t));
    host_attachments = g_try_malloc((size_t)count_value * sizeof(GLenum));
    if (decoded_attachments == NULL || host_attachments == NULL) {
        if (decoded_attachments != NULL) g_free(decoded_attachments);
        if (host_attachments != NULL) g_free(host_attachments);
        if (payload_allocated) g_free(payload);
        return 0;
    }

    decoded = express_gpu_gl_discard_framebuffer_header_decode(
        payload, required_bytes, &decoded_target, &decoded_count,
        decoded_attachments, (size_t)count_value);
    if (payload_allocated) g_free(payload);
    if (!decoded || decoded_count != count_value) {
        g_free(decoded_attachments);
        g_free(host_attachments);
        return 0;
    }

    for (i = 0; i < (size_t)count_value; ++i)
        host_attachments[i] = (GLenum)decoded_attachments[i];
    g_free(decoded_attachments);

    *target = (GLenum)decoded_target;
    *num_attachments = (GLsizei)decoded_count;
    *attachments = host_attachments;
    *attachments_allocated = 1;
    return 1;
}

/* Decode the fixed GLenum target + GLuint guest framebuffer binding header. */
static int glv3_get_bind_framebuffer_params(const Call_Para *input,
                                             GLenum *target,
                                             GLuint *framebuffer)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 2 * sizeof(uint32_t);
    uint32_t target_value;
    uint32_t framebuffer_value;
    int decoded;

    if (input == NULL || target == NULL || framebuffer == NULL ||
        input->data_len < header_bytes ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*framebuffer) != sizeof(framebuffer_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_bind_framebuffer_header_decode(temp, header_bytes,
        &target_value, &framebuffer_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *framebuffer = (GLuint)framebuffer_value;
    return 1;
}

/* Decode the fixed GLuint unit + GLuint guest sampler binding header. */
static int glv3_get_bind_sampler_params(const Call_Para *input,
                                        GLuint *unit, GLuint *sampler)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 2 * sizeof(uint32_t);
    uint32_t unit_value;
    uint32_t sampler_value;
    int decoded;

    if (input == NULL || unit == NULL || sampler == NULL ||
        input->data_len < header_bytes ||
        sizeof(*unit) != sizeof(unit_value) ||
        sizeof(*sampler) != sizeof(sampler_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_bind_sampler_header_decode(temp, header_bytes,
        &unit_value, &sampler_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *unit = (GLuint)unit_value;
    *sampler = (GLuint)sampler_value;
    return 1;
}

/* Decode the fixed GLenum target + GLuint renderbuffer binding header. */
static int glv3_get_bind_renderbuffer_params(const Call_Para *input,
                                             GLenum *target,
                                             GLuint *renderbuffer)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 2 * sizeof(uint32_t);
    uint32_t target_value;
    uint32_t renderbuffer_value;
    int decoded;

    if (input == NULL || target == NULL || renderbuffer == NULL ||
        input->data_len < header_bytes ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*renderbuffer) != sizeof(renderbuffer_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_bind_renderbuffer_header_decode(temp, header_bytes,
        &target_value, &renderbuffer_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *renderbuffer = (GLuint)renderbuffer_value;
    return 1;
}

/* Decode the fixed GLenum target + GLuint texture binding header. */
static int glv3_get_bind_texture_params(const Call_Para *input,
                                        GLenum *target, GLuint *texture)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 2 * sizeof(uint32_t);
    uint32_t target_value;
    uint32_t texture_value;
    int decoded;

    if (input == NULL || target == NULL || texture == NULL ||
        input->data_len < header_bytes ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*texture) != sizeof(texture_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_bind_texture_header_decode(temp, header_bytes,
        &target_value, &texture_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *texture = (GLuint)texture_value;
    return 1;
}

/* Decode the fixed GLenum target + GLuint index + GLuint buffer header. */
static int glv3_get_three_uint_params(const Call_Para *input, GLenum *target,
                                      GLuint *index, GLuint *buffer)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 3 * sizeof(uint32_t);
    uint32_t target_value;
    uint32_t index_value;
    uint32_t buffer_value;
    int decoded;

    if (input == NULL || target == NULL || index == NULL || buffer == NULL ||
        input->data_len < header_bytes ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*index) != sizeof(index_value) ||
        sizeof(*buffer) != sizeof(buffer_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_three_uint_header_decode(temp, header_bytes,
        &target_value, &index_value, &buffer_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *index = (GLuint)index_value;
    *buffer = (GLuint)buffer_value;
    return 1;
}

/* Decode glActiveShaderProgram's packed pipeline/program header. */
static int glv3_get_active_shader_program_params(const Call_Para *input,
    GLuint *pipeline, GLuint *program)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 2 * sizeof(uint32_t);
    uint32_t pipeline_value;
    uint32_t program_value;
    int decoded;

    if (input == NULL || pipeline == NULL || program == NULL ||
        input->data_len < header_bytes ||
        sizeof(*pipeline) != sizeof(pipeline_value) ||
        sizeof(*program) != sizeof(program_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_two_uint_header_decode(temp, header_bytes,
        &pipeline_value, &program_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *pipeline = (GLuint)pipeline_value;
    *program = (GLuint)program_value;
    return 1;
}

/* Decode glProgramUniform1ui's packed program/location/value header. */
static int glv3_get_program_uniform_1ui_params(const Call_Para *input,
    GLuint *program, GLint *location, GLuint *value)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 3 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value;
    int decoded;

    if (input == NULL || program == NULL || location == NULL || value == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value) != sizeof(uniform_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_1ui_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value = (GLuint)uniform_value;
    return 1;
}

/* Decode glProgramUniform3ui's packed program/location/value header. */
static int glv3_get_program_uniform_3ui_params(const Call_Para *input,
    GLuint *program, GLint *location, GLuint *value0, GLuint *value1,
    GLuint *value2)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 5 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0;
    uint32_t uniform_value1;
    uint32_t uniform_value2;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL || value2 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0) ||
        sizeof(*value1) != sizeof(uniform_value1) ||
        sizeof(*value2) != sizeof(uniform_value2)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_3ui_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0,
        &uniform_value1, &uniform_value2);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value0 = (GLuint)uniform_value0;
    *value1 = (GLuint)uniform_value1;
    *value2 = (GLuint)uniform_value2;
    return 1;
}

/* Decode glProgramUniform4ui's packed program/location/value header. */
static int glv3_get_program_uniform_4ui_params(const Call_Para *input,
    GLuint *program, GLint *location, GLuint *value0, GLuint *value1,
    GLuint *value2, GLuint *value3)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 6 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0;
    uint32_t uniform_value1;
    uint32_t uniform_value2;
    uint32_t uniform_value3;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL || value2 == NULL || value3 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0) ||
        sizeof(*value1) != sizeof(uniform_value1) ||
        sizeof(*value2) != sizeof(uniform_value2) ||
        sizeof(*value3) != sizeof(uniform_value3)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_4ui_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0,
        &uniform_value1, &uniform_value2, &uniform_value3);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value0 = (GLuint)uniform_value0;
    *value1 = (GLuint)uniform_value1;
    *value2 = (GLuint)uniform_value2;
    *value3 = (GLuint)uniform_value3;
    return 1;
}

/* Decode glProgramUniform1f's packed program/location/value header. */
static int glv3_get_program_uniform_1f_params(const Call_Para *input,
    GLuint *program, GLint *location, GLfloat *value)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 3 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value_bits;
    int decoded;

    if (input == NULL || program == NULL || location == NULL || value == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value) != sizeof(uniform_value_bits)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_1f_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value_bits);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    memcpy(value, &uniform_value_bits, sizeof(*value));
    return 1;
}

/* Decode glProgramUniform2f's packed program/location/value header. */
static int glv3_get_program_uniform_2f_params(const Call_Para *input,
    GLuint *program, GLint *location, GLfloat *value0, GLfloat *value1)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 4 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0_bits;
    uint32_t uniform_value1_bits;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0_bits) ||
        sizeof(*value1) != sizeof(uniform_value1_bits)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_2f_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0_bits,
        &uniform_value1_bits);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    memcpy(value0, &uniform_value0_bits, sizeof(*value0));
    memcpy(value1, &uniform_value1_bits, sizeof(*value1));
    return 1;
}

/* Decode glProgramUniform3f's packed program/location/value header. */
static int glv3_get_program_uniform_3f_params(const Call_Para *input,
    GLuint *program, GLint *location, GLfloat *value0, GLfloat *value1,
    GLfloat *value2)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 5 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0_bits;
    uint32_t uniform_value1_bits;
    uint32_t uniform_value2_bits;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL || value2 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0_bits) ||
        sizeof(*value1) != sizeof(uniform_value1_bits) ||
        sizeof(*value2) != sizeof(uniform_value2_bits)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_3f_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0_bits,
        &uniform_value1_bits, &uniform_value2_bits);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    memcpy(value0, &uniform_value0_bits, sizeof(*value0));
    memcpy(value1, &uniform_value1_bits, sizeof(*value1));
    memcpy(value2, &uniform_value2_bits, sizeof(*value2));
    return 1;
}


static int glv3_get_program_uniform_4f_params(const Call_Para *input,
    GLuint *program, GLint *location, GLfloat *value0, GLfloat *value1,
    GLfloat *value2, GLfloat *value3)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 6 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0_bits;
    uint32_t uniform_value1_bits;
    uint32_t uniform_value2_bits;
    uint32_t uniform_value3_bits;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL || value2 == NULL ||
        value3 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0_bits) ||
        sizeof(*value1) != sizeof(uniform_value1_bits) ||
        sizeof(*value2) != sizeof(uniform_value2_bits) ||
        sizeof(*value3) != sizeof(uniform_value3_bits)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_4f_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0_bits,
        &uniform_value1_bits, &uniform_value2_bits,
        &uniform_value3_bits);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    memcpy(value0, &uniform_value0_bits, sizeof(*value0));
    memcpy(value1, &uniform_value1_bits, sizeof(*value1));
    memcpy(value2, &uniform_value2_bits, sizeof(*value2));
    memcpy(value3, &uniform_value3_bits, sizeof(*value3));
    return 1;
}

/* Decode glProgramUniform2ui's packed program/location/value header. */
static int glv3_get_program_uniform_2ui_params(const Call_Para *input,
    GLuint *program, GLint *location, GLuint *value0, GLuint *value1)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 4 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    uint32_t uniform_value0;
    uint32_t uniform_value1;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0) ||
        sizeof(*value1) != sizeof(uniform_value1)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_2ui_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0,
        &uniform_value1);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value0 = (GLuint)uniform_value0;
    *value1 = (GLuint)uniform_value1;
    return 1;
}

/* Decode glProgramUniform3i's packed program/location/value header. */
static int glv3_get_program_uniform_3i_params(const Call_Para *input,
    GLuint *program, GLint *location, GLint *value0, GLint *value1,
    GLint *value2)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 5 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value0;
    int32_t uniform_value1;
    int32_t uniform_value2;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL || value2 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0) ||
        sizeof(*value1) != sizeof(uniform_value1) ||
        sizeof(*value2) != sizeof(uniform_value2)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_3i_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0,
        &uniform_value1, &uniform_value2);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value0 = (GLint)uniform_value0;
    *value1 = (GLint)uniform_value1;
    *value2 = (GLint)uniform_value2;
    return 1;
}

/* Decode glProgramUniform4i's packed program/location/value header. */
static int glv3_get_program_uniform_4i_params(const Call_Para *input,
    GLuint *program, GLint *location, GLint *value0, GLint *value1,
    GLint *value2, GLint *value3)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 6 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value0;
    int32_t uniform_value1;
    int32_t uniform_value2;
    int32_t uniform_value3;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL || value2 == NULL || value3 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0) ||
        sizeof(*value1) != sizeof(uniform_value1) ||
        sizeof(*value2) != sizeof(uniform_value2) ||
        sizeof(*value3) != sizeof(uniform_value3)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_4i_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0,
        &uniform_value1, &uniform_value2, &uniform_value3);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value0 = (GLint)uniform_value0;
    *value1 = (GLint)uniform_value1;
    *value2 = (GLint)uniform_value2;
    *value3 = (GLint)uniform_value3;
    return 1;
}

/* Decode glProgramUniform2i's packed program/location/value header. */
static int glv3_get_program_uniform_2i_params(const Call_Para *input,
    GLuint *program, GLint *location, GLint *value0, GLint *value1)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 4 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value0;
    int32_t uniform_value1;
    int decoded;

    if (input == NULL || program == NULL || location == NULL ||
        value0 == NULL || value1 == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value0) != sizeof(uniform_value0) ||
        sizeof(*value1) != sizeof(uniform_value1)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_2i_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value0,
        &uniform_value1);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value0 = (GLint)uniform_value0;
    *value1 = (GLint)uniform_value1;
    return 1;
}

/* Decode glProgramUniform1i's packed program/location/value header. */
static int glv3_get_program_uniform_1i_params(const Call_Para *input,
    GLuint *program, GLint *location, GLint *value)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 3 * sizeof(uint32_t);
    uint32_t program_value;
    int32_t location_value;
    int32_t uniform_value;
    int decoded;

    if (input == NULL || program == NULL || location == NULL || value == NULL ||
        input->data_len < header_bytes ||
        sizeof(*program) != sizeof(program_value) ||
        sizeof(*location) != sizeof(location_value) ||
        sizeof(*value) != sizeof(uniform_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_program_uniform_1i_header_decode(temp,
        header_bytes, &program_value, &location_value, &uniform_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *program = (GLuint)program_value;
    *location = (GLint)location_value;
    *value = (GLint)uniform_value;
    return 1;
}

/* Decode glUseProgramStages' packed pipeline/stages/program header. */
static int glv3_get_program_stages_params(const Call_Para *input,
    GLuint *pipeline, GLbitfield *stages, GLuint *program)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 3 * sizeof(uint32_t);
    uint32_t pipeline_value;
    uint32_t stages_value;
    uint32_t program_value;
    int decoded;

    if (input == NULL || pipeline == NULL || stages == NULL || program == NULL ||
        input->data_len < header_bytes ||
        sizeof(*pipeline) != sizeof(pipeline_value) ||
        sizeof(*stages) != sizeof(stages_value) ||
        sizeof(*program) != sizeof(program_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_three_uint_header_decode(temp, header_bytes,
        &pipeline_value, &stages_value, &program_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *pipeline = (GLuint)pipeline_value;
    *stages = (GLbitfield)stages_value;
    *program = (GLuint)program_value;
    return 1;
}

/* Decode the fixed glBindBufferRange header from bounded guest bytes. */
static int glv3_get_bind_buffer_range_params(const Call_Para *input,
    GLenum *target, GLuint *index, GLuint *buffer,
    GLintptr *offset, GLsizeiptr *size)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 3 * sizeof(uint32_t) + 2 * sizeof(int64_t);
    uint32_t target_value;
    uint32_t index_value;
    uint32_t buffer_value;
    int64_t offset_value;
    int64_t size_value;
    int decoded;

    if (input == NULL || target == NULL || index == NULL || buffer == NULL ||
        offset == NULL || size == NULL ||
        input->data_len < header_bytes ||
        sizeof(*target) != sizeof(target_value) ||
        sizeof(*index) != sizeof(index_value) ||
        sizeof(*buffer) != sizeof(buffer_value) ||
        sizeof(*offset) != sizeof(offset_value) ||
        sizeof(*size) != sizeof(size_value)) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_bind_buffer_range_header_decode(
        temp, header_bytes, &target_value, &index_value, &buffer_value,
        &offset_value, &size_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *target = (GLenum)target_value;
    *index = (GLuint)index_value;
    *buffer = (GLuint)buffer_value;
    *offset = (GLintptr)offset_value;
    *size = (GLsizeiptr)size_value;
    return 1;
}

/* Decode the fixed GLenum mode + GLintptr indirect-offset header. */
static int glv3_get_enum_intptr_params(const Call_Para *input,
                                       GLenum *mode, GLintptr *indirect)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*mode) + sizeof(*indirect);

    if (mode == NULL || indirect == NULL || input == NULL ||
        input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(mode, temp, sizeof(*mode));
    memcpy(indirect, temp + sizeof(*mode), sizeof(*indirect));
    if (temp_allocated) g_free(temp);
    return 1;
}

/* Decode the fixed GLenum mode + GLenum type + GLintptr offset header. */
static int glv3_get_enum_enum_intptr_params(const Call_Para *input,
                                            GLenum *mode, GLenum *type,
                                            GLintptr *indirect)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*mode) + sizeof(*type) + sizeof(*indirect);

    if (mode == NULL || type == NULL || indirect == NULL || input == NULL ||
        input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(mode, temp, sizeof(*mode));
    memcpy(type, temp + sizeof(*mode), sizeof(*type));
    memcpy(indirect, temp + sizeof(*mode) + sizeof(*type), sizeof(*indirect));
    if (temp_allocated) g_free(temp);
    return 1;
}

/* Materialize mode, type and the complete five-field draw-elements command. */
static int glv3_get_draw_elements_indirect_payload(const Call_Para *input,
                                                   GLenum *mode, GLenum *type,
                                                   unsigned char **payload,
                                                   int *allocated)
{
    unsigned char *temp;
    size_t command_bytes = 4 * sizeof(GLuint) + sizeof(GLint);
    size_t required_bytes = sizeof(*mode) + sizeof(*type) + command_bytes;

    if (payload == NULL || allocated == NULL) return 0;
    *payload = NULL;
    *allocated = 0;
    if (input == NULL || mode == NULL || type == NULL ||
        input->data_len < required_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, required_bytes, allocated);
    if (temp == NULL) return 0;

    memcpy(mode, temp, sizeof(*mode));
    memcpy(type, temp + sizeof(*mode), sizeof(*type));
    *payload = temp;
    return 1;
}

/* Materialize a GLenum mode and its complete four-GLuint indirect command. */
static int glv3_get_draw_arrays_indirect_payload(const Call_Para *input,
                                                 GLenum *mode,
                                                 unsigned char **payload,
                                                 int *allocated)
{
    unsigned char *temp;
    size_t required_bytes = sizeof(*mode) + 4 * sizeof(GLuint);

    if (payload == NULL || allocated == NULL) return 0;
    *payload = NULL;
    *allocated = 0;
    if (input == NULL || mode == NULL || input->data_len < required_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, required_bytes, allocated);
    if (temp == NULL) return 0;

    memcpy(mode, temp, sizeof(*mode));
    *payload = temp;
    return 1;
}

/* Materialize one validated, NUL-terminated guest string for a GL call. */
static GLchar *glv3_get_guest_cstring(const Call_Para *input, int *allocated)
{
    unsigned char *temp;
    size_t encoded_size = 0;

    if (input == NULL || allocated == NULL || input->data_len == 0) {
        return NULL;
    }
    *allocated = 0;

    temp = glv3_get_guest_payload(input, input->data_len, allocated);
    if (temp == NULL) return NULL;

    if (!express_gpu_gl_cstring_array_size(temp, input->data_len, 1,
            &encoded_size)) {
        if (*allocated) g_free(temp);
        *allocated = 0;
        return NULL;
    }

    return (GLchar *)temp;
}

/* Resolve and bound the result array shared by the glGet*v entry points. */
static int glv3_get_query_output_bytes(GLenum pname, size_t element_size,
                                       const Call_Para *output,
                                       size_t *output_bytes)
{
    GLint output_count;

    if (output_bytes == NULL) return 0;
    *output_bytes = 0;
    if (!glv3_guest_payload_capacity(output, 0)) return 0;

    output_count = (GLint)gl_pname_size(pname);
    if (pname == GL_COMPRESSED_TEXTURE_FORMATS) {
        glGetIntegerv(GL_NUM_COMPRESSED_TEXTURE_FORMATS, &output_count);
    }

    if (output_count < 0 ||
        !express_gpu_gl_counted_array_bytes((int32_t)output_count,
            element_size, output->data_len, output_bytes) ||
        !glv3_guest_payload_capacity(output, *output_bytes)) {
        *output_bytes = 0;
        return 0;
    }
    return 1;
}

/* Decode a fixed GLenum + GLuint header without trusting a direct guest pointer. */
static int glv3_get_enum_index_params(const Call_Para *input,
                                      GLenum *enum_name, GLuint *index)
{
    unsigned char *temp;
    int temp_allocated = 0;
    const size_t header_bytes = 2 * sizeof(uint32_t);
    uint32_t enum_value;
    uint32_t index_value;
    int decoded;

    if (input == NULL || enum_name == NULL || index == NULL ||
        sizeof(*enum_name) != sizeof(enum_value) ||
        sizeof(*index) != sizeof(index_value) ||
        input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    decoded = express_gpu_gl_two_uint_header_decode(temp, header_bytes,
        &enum_value, &index_value);
    if (temp_allocated) g_free(temp);
    if (!decoded) return 0;

    *enum_name = (GLenum)enum_value;
    *index = (GLuint)index_value;
    return 1;
}


/* Decode the fixed texture-level query header from bounded guest payload memory. */
static int glv3_get_texture_level_params(const Call_Para *input,
                                         GLenum *target, GLint *level,
                                         GLenum *pname)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*target) + sizeof(*level) + sizeof(*pname);

    if (target == NULL || level == NULL || pname == NULL ||
        input == NULL || input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(target, temp, sizeof(*target));
    memcpy(level, temp + sizeof(*target), sizeof(*level));
    memcpy(pname, temp + sizeof(*target) + sizeof(*level), sizeof(*pname));
    if (temp_allocated) g_free(temp);
    return 1;
}


/* Decode the fixed target/pname header from bounded guest payload memory. */
static int glv3_get_enum_enum_params(const Call_Para *input,
                                     GLenum *first_enum, GLenum *second_enum)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*first_enum) + sizeof(*second_enum);

    if (first_enum == NULL || second_enum == NULL ||
        input == NULL || input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(first_enum, temp, sizeof(*first_enum));
    memcpy(second_enum, temp + sizeof(*first_enum), sizeof(*second_enum));
    if (temp_allocated) g_free(temp);
    return 1;
}

/* Decode the fixed GLuint sampler + GLenum pname header from guest memory. */
static int glv3_get_uint_enum_params(const Call_Para *input,
                                     GLuint *first_uint, GLenum *second_enum)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*first_uint) + sizeof(*second_enum);

    if (first_uint == NULL || second_enum == NULL ||
        input == NULL || input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(first_uint, temp, sizeof(*first_uint));
    memcpy(second_enum, temp + sizeof(*first_uint), sizeof(*second_enum));
    if (temp_allocated) g_free(temp);
    return 1;
}

/* Decode a fixed GLuint program + GLenum interface + GLenum pname header. */
static int glv3_get_uint_enum_enum_params(const Call_Para *input,
                                          GLuint *program,
                                          GLenum *program_interface,
                                          GLenum *pname)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*program) + sizeof(*program_interface) +
        sizeof(*pname);

    if (program == NULL || program_interface == NULL || pname == NULL ||
        input == NULL || input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(program, temp, sizeof(*program));
    memcpy(program_interface, temp + sizeof(*program),
        sizeof(*program_interface));
    memcpy(pname, temp + sizeof(*program) + sizeof(*program_interface),
        sizeof(*pname));
    if (temp_allocated) g_free(temp);
    return 1;
}

/* Decode a fixed GLuint program + GLint uniform-location header. */
static int glv3_get_uint_int_params(const Call_Para *input, GLuint *program,
                                    GLint *location)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*program) + sizeof(*location);

    if (program == NULL || location == NULL || input == NULL ||
        input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(program, temp, sizeof(*program));
    memcpy(location, temp + sizeof(*program), sizeof(*location));
    if (temp_allocated) g_free(temp);
    return 1;
}

/*
 * Resolve a uniform location against the live linked program. Array elements
 * are checked by name so arrays of structures do not rely on contiguous
 * location assignment for neighbouring structure members.
 */
static int glv3_get_uniform_components(GLuint host_program, GLint location,
                                       size_t *component_count)
{
    GLint active_uniforms = 0;
    GLint max_name_length = 0;
    GLchar *uniform_name = NULL;
    GLchar *candidate_name = NULL;
    size_t candidate_capacity;
    GLenum matched_type = 0;
    int matched = 0;

    if (component_count == NULL) return 0;
    *component_count = 0;
    if (host_program == 0 || location < 0) return 0;

    glGetProgramiv(host_program, GL_ACTIVE_UNIFORMS, &active_uniforms);
    glGetProgramiv(host_program, GL_ACTIVE_UNIFORM_MAX_LENGTH, &max_name_length);
    if (active_uniforms <= 0 || max_name_length <= 0) return 0;

    candidate_capacity = (size_t)max_name_length + 16u;
    if (candidate_capacity < (size_t)max_name_length) return 0;

    uniform_name = g_try_malloc((gsize)max_name_length);
    candidate_name = g_try_malloc((gsize)candidate_capacity);
    if (uniform_name == NULL || candidate_name == NULL) {
        g_free(uniform_name);
        g_free(candidate_name);
        return 0;
    }

    for (GLint index = 0; index < active_uniforms && !matched; ++index) {
        GLsizei name_length = 0;
        GLint array_size = 0;
        GLenum uniform_type = 0;

        memset(uniform_name, 0, (size_t)max_name_length);
        glGetActiveUniform(host_program, (GLuint)index, max_name_length,
            &name_length, &array_size, &uniform_type, uniform_name);
        if (name_length <= 0 || name_length >= max_name_length ||
            array_size <= 0) {
            continue;
        }
        uniform_name[name_length] = '\0';

        if (array_size == 1) {
            if (glGetUniformLocation(host_program, uniform_name) == location) {
                matched_type = uniform_type;
                matched = 1;
            }
            continue;
        }

        {
            char *array_zero = strstr(uniform_name, "[0]");
            size_t prefix_length = array_zero != NULL
                ? (size_t)(array_zero - uniform_name)
                : strlen(uniform_name);
            const char *suffix = array_zero != NULL ? array_zero + 3 : "";

            for (GLint element = 0; element < array_size; ++element) {
                int written;
                if (array_zero != NULL) {
                    written = g_snprintf(candidate_name,
                        (gsize)candidate_capacity, "%.*s[%d]%s",
                        (int)prefix_length, uniform_name, element, suffix);
                } else {
                    written = g_snprintf(candidate_name,
                        (gsize)candidate_capacity, "%s[%d]",
                        uniform_name, element);
                }

                if (written < 0 || (size_t)written >= candidate_capacity) {
                    break;
                }
                if (glGetUniformLocation(host_program, candidate_name) ==
                    location) {
                    matched_type = uniform_type;
                    matched = 1;
                    break;
                }
            }
        }
    }

    g_free(candidate_name);
    g_free(uniform_name);
    if (!matched) return 0;
    return express_gpu_gl_uniform_component_count((uint32_t)matched_type,
        component_count);
}

static int glv3_get_uniform_output_bytes(GLuint host_program, GLint location,
                                         size_t element_size,
                                         const Call_Para *output,
                                         size_t *output_bytes)
{
    size_t components = 0;

    if (output_bytes == NULL) return 0;
    *output_bytes = 0;
    if (element_size == 0 ||
        !glv3_get_uniform_components(host_program, location, &components) ||
        components > INT32_MAX ||
        !express_gpu_gl_counted_array_bytes((int32_t)components,
            element_size, output != NULL ? output->data_len : 0,
            output_bytes) ||
        !glv3_guest_payload_capacity(output, *output_bytes)) {
        *output_bytes = 0;
        return 0;
    }
    return 1;
}

/* Decode a fixed three-GLenum header from validated guest payload memory. */
static int glv3_get_enum_enum_enum_params(const Call_Para *input,
                                          GLenum *first_enum,
                                          GLenum *second_enum,
                                          GLenum *third_enum)
{
    unsigned char *temp;
    int temp_allocated = 0;
    size_t header_bytes = sizeof(*first_enum) + sizeof(*second_enum) +
        sizeof(*third_enum);

    if (first_enum == NULL || second_enum == NULL || third_enum == NULL ||
        input == NULL || input->data_len < header_bytes) {
        return 0;
    }

    temp = glv3_get_guest_payload(input, header_bytes, &temp_allocated);
    if (temp == NULL) return 0;

    memcpy(first_enum, temp, sizeof(*first_enum));
    memcpy(second_enum, temp + sizeof(*first_enum), sizeof(*second_enum));
    memcpy(third_enum, temp + sizeof(*first_enum) + sizeof(*second_enum),
        sizeof(*third_enum));
    if (temp_allocated) g_free(temp);
    return 1;
}

void gl3_decode_invoke(Render_Thread_Context *r_context, Direct_Express_Call *call)
{
    Render_Thread_Context *render_context = (Render_Thread_Context *)r_context;
    Opengl_Context *opengl_context = render_context->opengl_context;
    Process_Context *process_context = render_context->process_context;
    uint64_t fun_id = GET_FUN_ID(call->id);

    if (opengl_context == NULL && call->id != FUNID_glGetStaticValues && call->id != FUNID_glBindEGLImage &&
        call->id != FUNID_glReadGraphicBuffer && call->id != FUNID_glGraphicBufferData && call->id != FUNID_glSync)
    {
        printf("invoke func id %llu with null context\n", fun_id);
        call->callback(call, 0);
        return;
    }

    if (glv3_is_texture_dispatch_command(call->id)) {
        glv3_trace_texture_dispatch("command-enter", call, opengl_context,
            -1, NULL);
    }

    Window_Buffer *draw_surface = render_context->render_double_buffer_draw;
    if (draw_surface != NULL)
    {
        if (draw_surface->frame_start_time == 0)
        {
            draw_surface->frame_start_time = g_get_real_time();
        }
        if (draw_surface->type == WINDOW_SURFACE && draw_surface->gbuffer != NULL)
        {
            if (!gbuffer_begin_write(draw_surface->gbuffer, render_context))
            {
                /* Do not execute a GL command against a buffer still owned by
                 * another writer. The next guest call can retry the handoff.
                 */
                call->callback(call, 0);
                return;
            }
        }
    }

    Call_Para all_para[MAX_PARA_NUM];

    unsigned char ret_local_buf[1024 * 4];

    unsigned char *no_ptr_buf = NULL;

    switch (call->id)
    {

    case FUNID_glClientWaitSync:
    {
        uint64_t sync_handle;
        uint32_t flags_value;
        uint64_t timeout_value;
        GLbitfield flags;
        GLuint64 timeout;
        GLenum result = 0;
        size_t header_bytes = 2 * sizeof(uint64_t) + sizeof(uint32_t);
        size_t output_bytes = 0;
        unsigned char *payload;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glClientWaitSync ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_sync_wait_header_decode(payload, header_bytes,
                &sync_handle, &flags_value, &timeout_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }
        if (payload_allocated) {
            g_free(payload);
        }
        flags = (GLbitfield)flags_value;
        timeout = (GLuint64)timeout_value;

        if (!express_gpu_gl_query_output_bytes((int32_t)sizeof(result), 0,
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        result = glClientWaitSync((GLsync)get_host_sync_id(opengl_context,
            (unsigned int)sync_handle), flags, timeout);

        express_printf("glClientWaitSync context %llx guest %u host %llu ret %x\n",
            opengl_context, (unsigned int)sync_handle,
            (GLsync)get_host_sync_id(opengl_context, (unsigned int)sync_handle),
            result);

        guest_read(all_para[1].data, &result, 0, output_bytes);
    }
    break;

    case FUNID_glTestInt1:

    {

        GLint a;
        GLuint b;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestInt1)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        b = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;
        int out_buf_len = all_para[1].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLint *ret_ptr = (GLint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLint);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        GLint ret = glTestInt1(a, b);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestInt2:

    {

        GLint a;
        GLuint b;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestInt2)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        b = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;
        int out_buf_len = all_para[1].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLuint *ret_ptr = (GLuint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLuint);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        GLuint ret = glTestInt2(a, b);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestInt3:

    {

        GLint64 a;
        GLuint64 b;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestInt3)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint64 *)(temp + temp_loc);
        temp_loc += 8;

        b = *(GLuint64 *)(temp + temp_loc);
        temp_loc += 8;
        int out_buf_len = all_para[1].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLint64 *ret_ptr = (GLint64 *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLint64);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        GLint64 ret = glTestInt3(a, b);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestInt4:

    {

        GLint64 a;
        GLuint64 b;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestInt4)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint64 *)(temp + temp_loc);
        temp_loc += 8;

        b = *(GLuint64 *)(temp + temp_loc);
        temp_loc += 8;
        int out_buf_len = all_para[1].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLuint64 *ret_ptr = (GLuint64 *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLuint64);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        GLuint64 ret = glTestInt4(a, b);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestInt5:

    {

        GLint a;
        GLuint b;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestInt5)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        b = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;
        int out_buf_len = all_para[1].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLfloat *ret_ptr = (GLfloat *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLfloat);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        GLfloat ret = glTestInt5(a, b);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestInt6:

    {

        GLint a;
        GLuint b;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestInt6)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        b = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;
        int out_buf_len = all_para[1].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLdouble *ret_ptr = (GLdouble *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLdouble);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        GLdouble ret = glTestInt6(a, b);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestPointer1:

    {

        GLint a;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestPointer1)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        int b_flag = 0;
        int b_null_flag = 0;
        GLint *b = get_direct_ptr(all_para[1].data, &b_null_flag);

        if (b == NULL && b_null_flag == 0)
        {
            b = g_malloc(all_para[1].data_len);
            guest_write(all_para[1].data, b, 0, all_para[1].data_len);

            b_flag = 1;
        }
        else
        {
            b_flag = 0;
        }

        glTestPointer1(a, b);

        if (b_flag == 1)
        {
            g_free(b);
        }
    }
    break;

    case FUNID_glTestPointer2:

    {

        GLint a;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestPointer2)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        int b_flag = 0;
        int b_null_flag = 0;
        GLint *b = get_direct_ptr(all_para[1].data, &b_null_flag);

        if (b == NULL && b_null_flag == 0)
        {
            b = g_malloc(all_para[1].data_len);
            guest_write(all_para[1].data, b, 0, all_para[1].data_len);

            b_flag = 1;
        }
        else
        {
            b_flag = 0;
        }
        int out_buf_len = all_para[2].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLint *c = (GLint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLint) * 10;

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        glTestPointer2(a, b, c);

        guest_read(all_para[2].data, ret_buf, 0, out_buf_len);

        if (b_flag == 1)
        {
            g_free(b);
        }

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestPointer4:

    {

        GLint a;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestPointer4)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        int b_flag = 0;
        int b_null_flag = 0;
        GLint *b = get_direct_ptr(all_para[1].data, &b_null_flag);

        if (b == NULL && b_null_flag == 0)
        {
            b = g_malloc(all_para[1].data_len);
            guest_write(all_para[1].data, b, 0, all_para[1].data_len);

            b_flag = 1;
        }
        else
        {
            b_flag = 0;
        }
        int out_buf_len = all_para[2].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLint *c = (GLint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLint) * 1000;

        GLint *ret_ptr = (GLint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(GLint);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        GLint ret = glTestPointer4(a, b, c);
        *ret_ptr = ret;

        guest_read(all_para[2].data, ret_buf, 0, out_buf_len);

        if (b_flag == 1)
        {
            g_free(b);
        }

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glTestString:

    {

        GLint a;
        GLint count;
        GLint buf_len;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestString)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        buf_len = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        const GLchar **strings = g_malloc(count * sizeof(*strings));
        int *strings_flag = g_malloc(count * sizeof(int *));
        int strings_null_flag;

        for (int i = 0; i < count; i++)
        {
            strings[i] = get_direct_ptr(all_para[1 + i].data, &strings_null_flag);

            if (strings[i] == NULL && strings_null_flag == 0)
            {
                strings[i] = g_malloc(all_para[1 + i].data_len);
                guest_write(all_para[1 + i].data, strings[i], 0, all_para[1 + i].data_len);

                strings_flag[i] = 1;
            }
            else
            {
                strings_flag[i] = 0;
            }
        }
        int out_buf_len = all_para[1 + count].data_len;

        unsigned char *ret_buf = NULL;

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            ret_buf = g_malloc(out_buf_len);
        }
        else
        {
            ret_buf = ret_local_buf;
        }
        int out_buf_loc = 0;

        GLchar *char_buf = (GLchar *)(ret_buf + out_buf_loc);
        out_buf_loc += buf_len;

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        glTestString(a, count, strings, buf_len, char_buf);

        guest_read(all_para[1 + count].data, ret_buf, 0, out_buf_len);

        for (int i = 0; i < count; i++)
        {
            if (strings_flag[i] == 1)
            {
                g_free((gpointer)strings[i]);
            }
        }

        g_free(strings);
        g_free(strings_flag);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glIsBuffer:

    {

        GLuint buffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsBuffer)
        {
            break;
        }
    }
    break;

    case FUNID_glIsEnabled:

    {

        GLenum cap;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsEnabled)
        {
            break;
        }
    }
    break;

    case FUNID_glIsFramebuffer:

    {

        GLuint framebuffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsFramebuffer)
        {
            break;
        }
    }
    break;

    case FUNID_glIsProgram:

    {

        GLuint program;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsProgram)
        {
            break;
        }
    }
    break;

    case FUNID_glIsRenderbuffer:

    {

        GLuint renderbuffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsRenderbuffer)
        {
            break;
        }
    }
    break;

    case FUNID_glIsShader:

    {

        GLuint shader;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsShader)
        {
            break;
        }
    }
    break;

    case FUNID_glIsTexture:

    {

        GLuint texture;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsTexture)
        {
            break;
        }
    }
    break;

    case FUNID_glIsQuery:

    {

        GLuint id;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsQuery)
        {
            break;
        }
    }
    break;

    case FUNID_glIsVertexArray:

    {

        GLuint array;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsVertexArray)
        {
            break;
        }
    }
    break;

    case FUNID_glIsSampler:

    {

        GLuint sampler;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsSampler)
        {
            break;
        }
    }
    break;

    case FUNID_glIsTransformFeedback:

    {

        GLuint id;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsTransformFeedback)
        {
            break;
        }
    }
    break;

    case FUNID_glIsSync:

    {

        GLsync sync;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glIsSync)
        {
            break;
        }
    }
    break;

    case FUNID_glGetError:
    {
        GLenum result;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetError ||
            !glv3_guest_payload_capacity(&all_para[0], sizeof(result))) {
            break;
        }
        result = glGetError();
        guest_read(all_para[0].data, &result, 0, sizeof(result));
    }
    break;

    case FUNID_glGetString_special:
    {
        GLuint name_value;
        GLenum name;
        GLubyte result[1024] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetString_special ||
            !glv3_get_uint_param(&all_para[0], &name_value) ||
            !glv3_guest_payload_capacity(&all_para[1], sizeof(result))) {
            break;
        }

        name = (GLenum)name_value;
        d_glGetString_special(opengl_context, name, result, sizeof(result));
        guest_read(all_para[1].data, result, 0, sizeof(result));
    }
    break;

    case FUNID_glGetStringi_special:
    {
        GLenum name;
        GLuint index;
        GLubyte result[1024] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetStringi_special ||
            !glv3_get_enum_index_params(&all_para[0], &name, &index) ||
            !glv3_guest_payload_capacity(&all_para[1], sizeof(result))) {
            break;
        }

        d_glGetStringi_special(opengl_context, name, index, result,
            sizeof(result));
        guest_read(all_para[1].data, result, 0, sizeof(result));
    }
    break;

    case FUNID_glCheckFramebufferStatus:
    {
        GLuint target_value;
        GLenum target;
        GLenum result;
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glCheckFramebufferStatus ||
            !glv3_get_uint_param(&all_para[0], &target_value) ||
            !express_gpu_gl_query_output_bytes((int32_t)sizeof(result), 0,
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        target = (GLenum)target_value;
        result = glCheckFramebufferStatus(target);
        guest_read(all_para[1].data, &result, 0, output_bytes);
    }
    break;

    case FUNID_glQueryMatrixxOES:
    {
        GLfixed mantissa[16] = {0};
        GLint exponent[16] = {0};
        GLbitfield result_flag = 0;
        unsigned char output[33 * sizeof(uint32_t)] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glQueryMatrixxOES ||
            !express_gpu_gl_query_matrix_output_bytes(sizeof(GLfixed),
                all_para[0].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[0], output_bytes)) {
            break;
        }

        result_flag = glQueryMatrixxOES(mantissa, exponent);
        memcpy(output, mantissa, sizeof(mantissa));
        memcpy(output + sizeof(mantissa), exponent, sizeof(exponent));
        memcpy(output + sizeof(mantissa) + sizeof(exponent), &result_flag,
            sizeof(result_flag));
        guest_read(all_para[0].data, output, 0, output_bytes);
    }
    break;

    case FUNID_glGetFramebufferAttachmentParameteriv:
    {
        GLenum target;
        GLenum attachment;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetFramebufferAttachmentParameteriv) {
            break;
        }

        if (!glv3_get_enum_enum_enum_params(&all_para[0], &target,
                &attachment, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetFramebufferAttachmentParameteriv(target, attachment, pname,
            params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetProgramInfoLog:
    {
        GLuint program;
        GLsizei bufSize;
        size_t header_bytes = sizeof(program) + sizeof(bufSize);
        size_t out_buf_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramInfoLog ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes,
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&bufSize, temp + sizeof(program), sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        out_buf_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei), out_buf_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], out_buf_len)) {
            break;
        }

        ret_buf = g_try_malloc0(required_out_bytes);
        if (ret_buf == NULL) {
            break;
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLchar *infoLog = (GLchar *)(ret_buf + sizeof(GLsizei));

        glGetProgramInfoLog((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), bufSize, length, infoLog);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        g_free(ret_buf);
    }
    break;
    case FUNID_glGetRenderbufferParameteriv:
    {
        GLenum target;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetRenderbufferParameteriv) {
            break;
        }

        if (!glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetRenderbufferParameteriv(target, pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetShaderInfoLog:
    {
        GLuint shader;
        GLsizei bufSize;
        size_t header_bytes = sizeof(shader) + sizeof(bufSize);
        size_t out_buf_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetShaderInfoLog ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes,
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&shader, temp, sizeof(shader));
        memcpy(&bufSize, temp + sizeof(shader), sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        out_buf_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei), out_buf_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], out_buf_len)) {
            break;
        }

        ret_buf = g_try_malloc0(required_out_bytes);
        if (ret_buf == NULL) {
            break;
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLchar *infoLog = (GLchar *)(ret_buf + sizeof(GLsizei));

        glGetShaderInfoLog((GLuint)get_host_shader_id(opengl_context,
            (unsigned int)shader), bufSize, length, infoLog);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        g_free(ret_buf);
    }
    break;
    case FUNID_glGetShaderPrecisionFormat:
    {
        GLenum shadertype;
        GLenum precisiontype;
        GLint result[3] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetShaderPrecisionFormat ||
            !glv3_get_enum_enum_params(&all_para[0], &shadertype,
                &precisiontype) ||
            !express_gpu_gl_shader_precision_output_bytes(sizeof(GLint),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        glGetShaderPrecisionFormat(shadertype, precisiontype,
            &result[0], &result[2]);
        guest_read(all_para[1].data, result, 0, output_bytes);
    }
    break;

    case FUNID_glGetShaderSource:
    {
        GLuint shader;
        GLsizei bufSize;
        size_t header_bytes = sizeof(shader) + sizeof(bufSize);
        size_t out_buf_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetShaderSource ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes, &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&shader, temp, sizeof(shader));
        memcpy(&bufSize, temp + sizeof(shader), sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        out_buf_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei), out_buf_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], out_buf_len)) {
            break;
        }

        ret_buf = g_try_malloc0(required_out_bytes);
        if (ret_buf == NULL) {
            break;
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLchar *source = (GLchar *)(ret_buf + sizeof(GLsizei));

        glGetShaderSource((GLuint)get_host_shader_id(opengl_context,
            (unsigned int)shader), bufSize, length, source);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        g_free(ret_buf);
    }
    break;
    case FUNID_glGetTexParameterfv:
    {
        GLenum target;
        GLenum pname;
        size_t output_bytes;
        GLfloat *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetTexParameterfv) {
            break;
        }

        if (!glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLfloat), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        if (DSA_enable == 0) {
            if (target == GL_TEXTURE_EXTERNAL_OES) {
                Texture_Binding_Status *texture_status =
                    &(opengl_context->texture_binding_status);
                if (texture_status->host_current_active_texture != 0) {
                    glActiveTexture(GL_TEXTURE0);
                }
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->current_texture_external);
                glGetTexParameterfv(GL_TEXTURE_2D, pname, params);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->host_current_texture_2D[0]);
                if (texture_status->host_current_active_texture != 0) {
                    glActiveTexture(
                        texture_status->host_current_active_texture + GL_TEXTURE0);
                }
            } else {
                glGetTexParameterfv(target, pname, params);
            }
        } else {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glGetTextureParameterfv(bind_texture, pname, params);
        }

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetTexParameteriv:
    {
        GLenum target;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetTexParameteriv) {
            break;
        }

        if (!glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        if (DSA_enable == 0) {
            if (target == GL_TEXTURE_EXTERNAL_OES) {
                Texture_Binding_Status *texture_status =
                    &(opengl_context->texture_binding_status);
                if (texture_status->host_current_active_texture != 0) {
                    glActiveTexture(GL_TEXTURE0);
                }
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->current_texture_external);
                glGetTexParameteriv(GL_TEXTURE_2D, pname, params);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->host_current_texture_2D[0]);
                if (texture_status->host_current_active_texture != 0) {
                    glActiveTexture(
                        texture_status->host_current_active_texture + GL_TEXTURE0);
                }
            } else {
                glGetTexParameteriv(target, pname, params);
            }
        } else {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glGetTextureParameteriv(bind_texture, pname, params);
        }

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetQueryiv:
    {
        GLenum target;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetQueryiv) {
            break;
        }

        if (!glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetQueryiv(target, pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetQueryObjectuiv:
    {
        GLuint id;
        GLenum pname;
        size_t output_bytes;
        GLuint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetQueryObjectuiv) {
            break;
        }

        if (!glv3_get_uint_enum_params(&all_para[0], &id, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLuint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetQueryObjectuiv(
            (GLuint)get_host_query_id(opengl_context, (unsigned int)id),
            pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetTransformFeedbackVarying:
    {
        GLuint program;
        GLuint index;
        GLsizei bufSize;
        size_t header_bytes = sizeof(program) + sizeof(index) + sizeof(bufSize);
        size_t out_buf_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int ret_buf_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetTransformFeedbackVarying ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes,
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&index, temp + sizeof(program), sizeof(index));
        memcpy(&bufSize, temp + sizeof(program) + sizeof(index),
            sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        out_buf_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei) * 2 + sizeof(GLenum), out_buf_len,
                &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], out_buf_len)) {
            break;
        }

        if (required_out_bytes > MAX_OUT_BUF_LEN) {
            ret_buf = g_try_malloc0(required_out_bytes);
            if (ret_buf == NULL) {
                break;
            }
            ret_buf_allocated = 1;
        } else {
            ret_buf = ret_local_buf;
            memset(ret_buf, 0, required_out_bytes);
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLsizei *size = (GLsizei *)(ret_buf + sizeof(GLsizei));
        GLenum *type = (GLenum *)(ret_buf + sizeof(GLsizei) * 2);
        GLchar *name = (GLchar *)(ret_buf + sizeof(GLsizei) * 2 + sizeof(GLenum));

        glGetTransformFeedbackVarying((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), index, bufSize, length, size, type, name);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        if (ret_buf_allocated) {
            g_free(ret_buf);
        }
    }
    break;
    case FUNID_glGetActiveUniformsiv:
    {
        GLuint program;
        GLsizei uniformCount;
        GLenum pname;
        size_t indices_bytes = 0;
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        int temp_allocated = 0;
        unsigned char *temp;
        void *indices_source;
        int indices_source_allocated = 0;
        GLuint *uniform_indices = NULL;
        GLint *params = NULL;

        if (para_num < PARA_NUM_MIN_glGetActiveUniformsiv ||
            all_para[0].data_len < sizeof(program) + sizeof(uniformCount) + sizeof(pname)) break;
        temp = glv3_get_guest_payload(&all_para[0],
            sizeof(program) + sizeof(uniformCount) + sizeof(pname), &temp_allocated);
        if (temp == NULL) break;
        if (temp_allocated) no_ptr_buf = temp;

        memcpy(&program, temp, sizeof(program));
        memcpy(&uniformCount, temp + sizeof(program), sizeof(uniformCount));
        memcpy(&pname, temp + sizeof(program) + sizeof(uniformCount), sizeof(pname));
        if (uniformCount < 0 || uniformCount == 0) break;

        if (!express_gpu_gl_counted_array_bytes((int32_t)uniformCount, sizeof(GLuint),
                all_para[1].data_len, &indices_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], indices_bytes) ||
            !express_gpu_gl_counted_array_bytes((int32_t)uniformCount, sizeof(GLint),
                all_para[2].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_bytes)) break;

        indices_source = glv3_get_guest_payload(&all_para[1], indices_bytes,
            &indices_source_allocated);
        if (indices_source == NULL) break;
        uniform_indices = g_try_malloc(indices_bytes);
        params = g_try_malloc0(output_bytes);
        if (uniform_indices == NULL || params == NULL) {
            if (indices_source_allocated) g_free(indices_source);
            g_free(uniform_indices);
            g_free(params);
            break;
        }
        memcpy(uniform_indices, indices_source, indices_bytes);
        if (indices_source_allocated) g_free(indices_source);

        glGetActiveUniformsiv((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), uniformCount, uniform_indices, pname, params);
        guest_read(all_para[2].data, params, 0, output_bytes);
        g_free(params);
        g_free(uniform_indices);
    }
    break;
    case FUNID_glGetActiveUniformBlockiv:
    {
        GLuint program;
        GLuint uniformBlockIndex;
        GLenum pname;
        GLuint host_program;
        GLint output_count = 1;
        size_t input_bytes = sizeof(program) + sizeof(uniformBlockIndex) +
            sizeof(pname);
        size_t output_bytes = 0;
        size_t allocation_bytes;
        int temp_allocated = 0;
        unsigned char *temp;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetActiveUniformBlockiv ||
            all_para[0].data_len < input_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], input_bytes, &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&uniformBlockIndex, temp + sizeof(program),
            sizeof(uniformBlockIndex));
        memcpy(&pname, temp + sizeof(program) + sizeof(uniformBlockIndex),
            sizeof(pname));
        if (temp_allocated) {
            g_free(temp);
        }

        host_program = (GLuint)get_host_program_id(opengl_context,
            (unsigned int)program);
        if (pname == GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES) {
            glGetActiveUniformBlockiv(host_program, uniformBlockIndex,
                GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS, &output_count);
        }

        if (output_count < 0 ||
            !express_gpu_gl_counted_array_bytes((int32_t)output_count,
                sizeof(GLint), all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLint) : output_bytes;
        params = g_try_malloc0(allocation_bytes);
        if (params == NULL) {
            break;
        }

        glGetActiveUniformBlockiv(host_program, uniformBlockIndex, pname, params);
        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;
    case FUNID_glGetActiveUniformBlockName:
    {
        GLuint program;
        GLuint uniformBlockIndex;
        GLsizei bufSize;
        size_t header_bytes = sizeof(program) + sizeof(uniformBlockIndex) +
            sizeof(bufSize);
        size_t out_buf_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int ret_buf_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetActiveUniformBlockName ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes,
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&uniformBlockIndex, temp + sizeof(program),
            sizeof(uniformBlockIndex));
        memcpy(&bufSize, temp + sizeof(program) + sizeof(uniformBlockIndex),
            sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        out_buf_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei), out_buf_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], out_buf_len)) {
            break;
        }

        if (required_out_bytes > MAX_OUT_BUF_LEN) {
            ret_buf = g_try_malloc0(required_out_bytes);
            if (ret_buf == NULL) {
                break;
            }
            ret_buf_allocated = 1;
        } else {
            ret_buf = ret_local_buf;
            memset(ret_buf, 0, required_out_bytes);
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLchar *uniformBlockName = (GLchar *)(ret_buf + sizeof(GLsizei));

        glGetActiveUniformBlockName((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), uniformBlockIndex, bufSize, length,
            uniformBlockName);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        if (ret_buf_allocated) {
            g_free(ret_buf);
        }
    }
    break;
    case FUNID_glGetSamplerParameteriv:
    {
        GLuint sampler;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetSamplerParameteriv) {
            break;
        }

        if (!glv3_get_uint_enum_params(&all_para[0], &sampler, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetSamplerParameteriv(
            (GLuint)get_host_sampler_id(opengl_context, (unsigned int)sampler),
            pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetSamplerParameterfv:
    {
        GLuint sampler;
        GLenum pname;
        size_t output_bytes;
        GLfloat *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetSamplerParameterfv) {
            break;
        }

        if (!glv3_get_uint_enum_params(&all_para[0], &sampler, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLfloat), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetSamplerParameterfv(
            (GLuint)get_host_sampler_id(opengl_context, (unsigned int)sampler),
            pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetProgramBinary:
    {
        GLuint program;
        GLsizei bufSize;
        size_t header_bytes = sizeof(program) + sizeof(bufSize);
        size_t out_buf_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramBinary ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes, &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&bufSize, temp + sizeof(program), sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        out_buf_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei) + sizeof(GLenum), out_buf_len,
                &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], out_buf_len)) {
            break;
        }

        ret_buf = g_try_malloc0(required_out_bytes);
        if (ret_buf == NULL) {
            break;
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLenum *binary_format = (GLenum *)(ret_buf + sizeof(GLsizei));
        void *binary = ret_buf + sizeof(GLsizei) + sizeof(GLenum);

        glGetProgramBinary((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), bufSize, length, binary_format, binary);

        express_printf("glGetProgramBinary len %d format %u\n",
            *length, *binary_format);
        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        g_free(ret_buf);
    }
    break;
    case FUNID_glGetInternalformativ:
    {
        GLenum target;
        GLenum internalformat;
        GLenum pname;
        GLsizei count;
        size_t output_bytes;
        size_t allocation_bytes;
        GLint *params;
        unsigned char *payload;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetInternalformativ) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0],
            sizeof(target) + sizeof(internalformat) + sizeof(pname) +
                sizeof(count),
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        memcpy(&target, payload, sizeof(target));
        memcpy(&internalformat, payload + sizeof(target),
            sizeof(internalformat));
        memcpy(&pname, payload + sizeof(target) + sizeof(internalformat),
            sizeof(pname));
        memcpy(&count, payload + sizeof(target) + sizeof(internalformat) +
            sizeof(pname), sizeof(count));
        if (payload_allocated) {
            g_free(payload);
        }

        if (!express_gpu_gl_counted_array_bytes((int32_t)count,
                sizeof(GLint), all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLint) : output_bytes;
        params = g_try_malloc0(allocation_bytes);
        if (params == NULL) {
            break;
        }

        glGetInternalformativ(target, internalformat, pname, count, params);
        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetClipPlanexOES:
    {
        GLuint plane_value;
        GLfixed equation[4] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetClipPlanexOES ||
            !glv3_get_uint_param(&all_para[0], &plane_value) ||
            !glv3_guest_payload_capacity(&all_para[1], sizeof(equation))) {
            break;
        }
        glGetClipPlanexOES((GLenum)plane_value, equation);
        guest_read(all_para[1].data, equation, 0, sizeof(equation));
    }
    break;

    case FUNID_glGetFixedvOES:
    {
        GLuint pname_value;
        GLenum pname;
        GLfixed params[16] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetFixedvOES ||
            !glv3_get_uint_param(&all_para[0], &pname_value)) {
            break;
        }
        pname = (GLenum)pname_value;
        if (!express_gpu_gl_fixed_query_output_bytes(pname, sizeof(GLfixed),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }
        glGetFixedvOES(pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
    }
    break;

    case FUNID_glGetTexEnvxvOES:
    {
        GLenum target;
        GLenum pname;
        GLfixed params[16] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetTexEnvxvOES ||
            !glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !express_gpu_gl_fixed_query_output_bytes(pname, sizeof(GLfixed),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }
        glGetTexEnvxvOES(target, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
    }
    break;

    case FUNID_glGetTexParameterxvOES:
    {
        GLenum target;
        GLenum pname;
        GLfixed params[16] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetTexParameterxvOES ||
            !glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !express_gpu_gl_fixed_query_output_bytes(pname, sizeof(GLfixed),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        if (DSA_enable == 0) {
        } else {
            texture_binding_status_sync(opengl_context, target);
        }
        if (target == GL_TEXTURE_EXTERNAL_OES) {
            Texture_Binding_Status *texture_status =
                &(opengl_context->texture_binding_status);
            if (texture_status->host_current_active_texture != 0) {
                glActiveTexture(GL_TEXTURE0);
            }
            glBindTexture(GL_TEXTURE_2D,
                texture_status->current_texture_external);
            glGetTexParameterxvOES(GL_TEXTURE_2D, pname, params);
            glBindTexture(GL_TEXTURE_2D,
                texture_status->host_current_texture_2D[0]);
            if (texture_status->host_current_active_texture != 0) {
                glActiveTexture(
                    texture_status->host_current_active_texture + GL_TEXTURE0);
            }
        } else {
            glGetTexParameterxvOES(target, pname, params);
        }
        guest_read(all_para[1].data, params, 0, output_bytes);
    }
    break;

    case FUNID_glGetLightxvOES:
    {
        GLenum light;
        GLenum pname;
        GLfixed params[4] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetLightxvOES ||
            !glv3_get_enum_enum_params(&all_para[0], &light, &pname) ||
            !express_gpu_gl_fixed_light_query_output_bytes(pname,
                sizeof(GLfixed), all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }
        glGetLightxvOES(light, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
    }
    break;

    case FUNID_glGetMaterialxvOES:
    {
        GLenum face;
        GLenum pname;
        GLfixed params[4] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetMaterialxvOES ||
            !glv3_get_enum_enum_params(&all_para[0], &face, &pname) ||
            !express_gpu_gl_fixed_material_query_output_bytes(pname,
                sizeof(GLfixed), all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }
        glGetMaterialxvOES(face, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
    }
    break;

    case FUNID_glGetTexGenxvOES:
    {
        GLenum coord;
        GLenum pname;
        GLfixed params[4] = {0};
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGetTexGenxvOES ||
            !glv3_get_enum_enum_params(&all_para[0], &coord, &pname) ||
            !express_gpu_gl_fixed_texgen_query_output_bytes(pname,
                sizeof(GLfixed), all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }
        glGetTexGenxvOES(coord, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
    }
    break;

    case FUNID_glGetFramebufferParameteriv:
    {
        GLenum target;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetFramebufferParameteriv) {
            break;
        }

        if (!glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetFramebufferParameteriv(target, pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetProgramInterfaceiv:
    {
        GLuint program;
        GLenum programInterface;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramInterfaceiv) {
            break;
        }

        if (!glv3_get_uint_enum_enum_params(&all_para[0], &program,
                &programInterface, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetProgramInterfaceiv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            programInterface, pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetProgramResourceName:
    {
        GLuint program;
        GLenum programInterface;
        GLuint index;
        GLsizei bufSize;
        size_t header_bytes = sizeof(program) + sizeof(programInterface) +
            sizeof(index) + sizeof(bufSize);
        size_t output_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int ret_buf_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramResourceName ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes,
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&programInterface, temp + sizeof(program),
            sizeof(programInterface));
        memcpy(&index, temp + sizeof(program) + sizeof(programInterface),
            sizeof(index));
        memcpy(&bufSize, temp + sizeof(program) + sizeof(programInterface) +
            sizeof(index), sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        output_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei), output_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_len)) {
            break;
        }

        if (required_out_bytes > MAX_OUT_BUF_LEN) {
            ret_buf = g_try_malloc0(required_out_bytes);
            if (ret_buf == NULL) {
                break;
            }
            ret_buf_allocated = 1;
        } else {
            ret_buf = ret_local_buf;
            memset(ret_buf, 0, required_out_bytes);
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLchar *name = (GLchar *)(ret_buf + sizeof(GLsizei));

        glGetProgramResourceName((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), programInterface, index, bufSize, length,
            name);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        if (ret_buf_allocated) {
            g_free(ret_buf);
        }
    }
    break;
    case FUNID_glGetProgramResourceiv:
    {
        GLuint program;
        GLenum programInterface;
        GLuint index;
        GLsizei propCount;
        GLsizei bufSize;
        size_t props_bytes = 0;
        size_t output_bytes = 0;
        size_t header_bytes = sizeof(program) + sizeof(programInterface) +
            sizeof(index) + sizeof(propCount) + sizeof(bufSize);
        size_t output_len;
        int temp_allocated = 0;
        unsigned char *temp;
        GLenum *props = NULL;
        unsigned char *ret_buf;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramResourceiv ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes, &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&programInterface, temp + sizeof(program), sizeof(programInterface));
        memcpy(&index, temp + sizeof(program) + sizeof(programInterface), sizeof(index));
        memcpy(&propCount, temp + sizeof(program) + sizeof(programInterface) +
            sizeof(index), sizeof(propCount));
        memcpy(&bufSize, temp + sizeof(program) + sizeof(programInterface) +
            sizeof(index) + sizeof(propCount), sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        if (!express_gpu_gl_counted_array_bytes((int32_t)propCount, sizeof(GLenum),
                all_para[1].data_len, &props_bytes) ||
            (propCount > 0 &&
                !glv3_guest_payload_capacity(&all_para[1], props_bytes))) {
            break;
        }

        output_len = all_para[2].data_len;
        if (!express_gpu_gl_counted_array_bytes_with_prefix((int32_t)bufSize,
                sizeof(GLint), sizeof(GLsizei), output_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_len)) {
            break;
        }

        if (propCount > 0) {
            props = g_try_malloc(props_bytes);
            if (props == NULL ||
                host_guest_buffer_exchange(all_para[1].data->scatter_data,
                    all_para[1].data->num, (unsigned char *)props, 0,
                    props_bytes, 1) != DIRECT_EXPRESS_SG_OK) {
                g_free(props);
                break;
            }
        }

        ret_buf = g_try_malloc0(output_bytes);
        if (ret_buf == NULL) {
            g_free(props);
            break;
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLint *params = (GLint *)(ret_buf + sizeof(GLsizei));

        glGetProgramResourceiv((GLuint)get_host_program_id(opengl_context,
                (unsigned int)program), programInterface, index, propCount,
            props, bufSize, length, params);

        guest_read(all_para[2].data, ret_buf, 0, output_bytes);
        g_free(ret_buf);
        g_free(props);
    }
    break;

    case FUNID_glGetProgramPipelineiv:
    {
        GLuint pipeline;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramPipelineiv) {
            break;
        }

        if (!glv3_get_uint_enum_params(&all_para[0], &pipeline, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetProgramPipelineiv(
            (GLuint)get_host_pipeline_id(opengl_context, (unsigned int)pipeline),
            pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetProgramPipelineInfoLog:
    {
        GLuint pipeline;
        GLsizei bufSize;
        size_t header_bytes = sizeof(pipeline) + sizeof(bufSize);
        size_t out_buf_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramPipelineInfoLog ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes, &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&pipeline, temp, sizeof(pipeline));
        memcpy(&bufSize, temp + sizeof(pipeline), sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        out_buf_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei), out_buf_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], out_buf_len)) {
            break;
        }

        ret_buf = g_try_malloc0(required_out_bytes);
        if (ret_buf == NULL) {
            break;
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLchar *info_log = (GLchar *)(ret_buf + sizeof(GLsizei));

        glGetProgramPipelineInfoLog((GLuint)get_host_pipeline_id(opengl_context,
            (unsigned int)pipeline), bufSize, length, info_log);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        g_free(ret_buf);
    }
    break;
    case FUNID_glGetMultisamplefv:
    {
        GLenum pname;
        GLuint index;
        size_t output_bytes;
        size_t allocation_bytes;
        GLfloat *val;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetMultisamplefv ||
            !glv3_get_enum_index_params(&all_para[0], &pname, &index)) {
            break;
        }

        if (!glv3_get_query_output_bytes(pname, sizeof(GLfloat),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLfloat) : output_bytes;
        val = g_try_malloc0(allocation_bytes);
        if (val == NULL) {
            break;
        }

        glGetMultisamplefv(pname, index, val);
        if (output_bytes != 0) {
            guest_read(all_para[1].data, val, 0, output_bytes);
        }
        g_free(val);
    }
    break;

    case FUNID_glGetTexLevelParameteriv:
    {
        GLenum target;
        GLint level;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetTexLevelParameteriv) {
            break;
        }

        if (!glv3_get_texture_level_params(&all_para[0], &target, &level,
                &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        if (DSA_enable == 0) {
            glGetTexLevelParameteriv(target, level, pname, params);
        } else {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glGetTextureLevelParameteriv(bind_texture, level, pname, params);
        }

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetTexLevelParameterfv:
    {
        GLenum target;
        GLint level;
        GLenum pname;
        size_t output_bytes;
        GLfloat *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetTexLevelParameterfv) {
            break;
        }

        if (!glv3_get_texture_level_params(&all_para[0], &target, &level,
                &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLfloat), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        if (DSA_enable == 0) {
            glGetTexLevelParameterfv(target, level, pname, params);
        } else {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glGetTextureLevelParameterfv(bind_texture, level, pname, params);
        }

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetSynciv:
    {
        GLsync sync;
        GLenum pname;
        GLsizei bufSize;
        size_t output_bytes;
        unsigned char *payload;
        unsigned char *ret_buf;
        GLsizei *length;
        GLint *values;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetSynciv) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0],
            sizeof(sync) + sizeof(pname) + sizeof(bufSize),
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        memcpy(&sync, payload, sizeof(sync));
        memcpy(&pname, payload + sizeof(sync), sizeof(pname));
        memcpy(&bufSize, payload + sizeof(sync) + sizeof(pname),
            sizeof(bufSize));
        if (payload_allocated) {
            g_free(payload);
        }

        if (!express_gpu_gl_counted_array_bytes_with_prefix(
                (int32_t)bufSize, sizeof(GLint), sizeof(GLsizei),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        ret_buf = g_try_malloc0(output_bytes);
        if (ret_buf == NULL) {
            break;
        }

        length = (GLsizei *)ret_buf;
        values = (GLint *)(ret_buf + sizeof(GLsizei));
        glGetSynciv((GLsync)get_host_sync_id(opengl_context,
            (unsigned int)sync), pname, bufSize, length, values);
        guest_read(all_para[1].data, ret_buf, 0, output_bytes);
        g_free(ret_buf);
    }
    break;

    case FUNID_glGetAttribLocation:
    {
        GLuint program;
        GLchar *name_string;
        int name_allocated = 0;
        GLint result;
        size_t output_bytes;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetAttribLocation ||
            !glv3_get_uint_param(&all_para[0], &program) ||
            !express_gpu_gl_counted_array_bytes(1, sizeof(result),
                all_para[2].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_bytes)) {
            break;
        }

        name_string = glv3_get_guest_cstring(&all_para[1], &name_allocated);
        if (name_string == NULL) {
            break;
        }

        result = glGetAttribLocation(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            name_string);
        guest_read(all_para[2].data, &result, 0, output_bytes);

        if (name_allocated) g_free(name_string);
    }
    break;
    case FUNID_glGetUniformLocation:
    {
        GLuint program;
        GLchar *name_string;
        int name_allocated = 0;
        GLint result;
        size_t output_bytes;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetUniformLocation ||
            !glv3_get_uint_param(&all_para[0], &program) ||
            !express_gpu_gl_counted_array_bytes(1, sizeof(result),
                all_para[2].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_bytes)) {
            break;
        }

        name_string = glv3_get_guest_cstring(&all_para[1], &name_allocated);
        if (name_string == NULL) {
            break;
        }

        result = glGetUniformLocation(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            name_string);
        guest_read(all_para[2].data, &result, 0, output_bytes);

        if (name_allocated) g_free(name_string);
    }
    break;
    case FUNID_glGetFragDataLocation:
    {
        GLuint program;
        GLchar *name_string;
        int name_allocated = 0;
        GLint result;
        size_t output_bytes;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetFragDataLocation ||
            !glv3_get_uint_param(&all_para[0], &program) ||
            !express_gpu_gl_counted_array_bytes(1, sizeof(result),
                all_para[2].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_bytes)) {
            break;
        }

        name_string = glv3_get_guest_cstring(&all_para[1], &name_allocated);
        if (name_string == NULL) {
            break;
        }

        result = glGetFragDataLocation(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            name_string);
        guest_read(all_para[2].data, &result, 0, output_bytes);

        if (name_allocated) g_free(name_string);
    }
    break;
    case FUNID_glGetUniformBlockIndex:
    {
        GLuint program;
        GLchar *uniform_block_name;
        int name_allocated = 0;
        GLuint result;
        size_t output_bytes;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetUniformBlockIndex ||
            !glv3_get_uint_param(&all_para[0], &program) ||
            !express_gpu_gl_query_output_bytes(0, sizeof(result),
                all_para[2].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_bytes)) {
            break;
        }

        uniform_block_name = glv3_get_guest_cstring(&all_para[1], &name_allocated);
        if (uniform_block_name == NULL) {
            break;
        }

        result = glGetUniformBlockIndex((GLuint)get_host_program_id(opengl_context, (unsigned int)program), uniform_block_name);
        guest_read(all_para[2].data, &result, 0, output_bytes);

        if (name_allocated) g_free(uniform_block_name);
    }
    break;
    case FUNID_glGetProgramResourceIndex:
    {
        GLuint program;
        GLenum program_interface;
        GLchar *resource_name;
        int name_allocated = 0;
        GLuint result;
        size_t output_bytes;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramResourceIndex ||
            !glv3_get_uint_enum_params(&all_para[0], &program, &program_interface) ||
            !express_gpu_gl_query_output_bytes(0, sizeof(result),
                all_para[2].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_bytes)) {
            break;
        }

        resource_name = glv3_get_guest_cstring(&all_para[1], &name_allocated);
        if (resource_name == NULL) {
            break;
        }

        result = glGetProgramResourceIndex((GLuint)get_host_program_id(opengl_context, (unsigned int)program), program_interface, resource_name);
        guest_read(all_para[2].data, &result, 0, output_bytes);

        if (name_allocated) g_free(resource_name);
    }
    break;
    case FUNID_glGetProgramResourceLocation:
    {
        GLuint program;
        GLenum program_interface;
        GLchar *resource_name;
        int name_allocated = 0;
        GLint result;
        size_t output_bytes;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramResourceLocation ||
            !glv3_get_uint_enum_params(&all_para[0], &program, &program_interface) ||
            !express_gpu_gl_query_output_bytes(0, sizeof(result),
                all_para[2].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[2], output_bytes)) {
            break;
        }

        resource_name = glv3_get_guest_cstring(&all_para[1], &name_allocated);
        if (resource_name == NULL) {
            break;
        }

        result = glGetProgramResourceLocation((GLuint)get_host_program_id(opengl_context, (unsigned int)program), program_interface, resource_name);
        guest_read(all_para[2].data, &result, 0, output_bytes);

        if (name_allocated) g_free(resource_name);
    }
    break;
    case FUNID_glGetActiveAttrib:
    {
        GLuint program;
        GLuint index;
        GLsizei bufSize;
        size_t header_bytes = sizeof(program) + sizeof(index) + sizeof(bufSize);
        size_t output_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int ret_buf_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetActiveAttrib ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes,
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&index, temp + sizeof(program), sizeof(index));
        memcpy(&bufSize, temp + sizeof(program) + sizeof(index),
            sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        output_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei) + sizeof(GLint) + sizeof(GLenum),
                output_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_len)) {
            break;
        }

        if (required_out_bytes > MAX_OUT_BUF_LEN) {
            ret_buf = g_try_malloc0(required_out_bytes);
            if (ret_buf == NULL) {
                break;
            }
            ret_buf_allocated = 1;
        } else {
            ret_buf = ret_local_buf;
            memset(ret_buf, 0, required_out_bytes);
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLint *size = (GLint *)(ret_buf + sizeof(GLsizei));
        GLenum *type = (GLenum *)(ret_buf + sizeof(GLsizei) + sizeof(GLint));
        GLchar *name = (GLchar *)(ret_buf + sizeof(GLsizei) +
            sizeof(GLint) + sizeof(GLenum));

        glGetActiveAttrib((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), index, bufSize, length, size, type, name);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        if (ret_buf_allocated) {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glGetActiveUniform:
    {
        GLuint program;
        GLuint index;
        GLsizei bufSize;
        size_t header_bytes = sizeof(program) + sizeof(index) + sizeof(bufSize);
        size_t output_len;
        size_t required_out_bytes = 0;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int ret_buf_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetActiveUniform ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes,
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&index, temp + sizeof(program), sizeof(index));
        memcpy(&bufSize, temp + sizeof(program) + sizeof(index),
            sizeof(bufSize));
        if (temp_allocated) {
            g_free(temp);
        }

        output_len = all_para[1].data_len;
        if (!express_gpu_gl_query_output_bytes((int32_t)bufSize,
                sizeof(GLsizei) + sizeof(GLint) + sizeof(GLenum),
                output_len, &required_out_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_len)) {
            break;
        }

        if (required_out_bytes > MAX_OUT_BUF_LEN) {
            ret_buf = g_try_malloc0(required_out_bytes);
            if (ret_buf == NULL) {
                break;
            }
            ret_buf_allocated = 1;
        } else {
            ret_buf = ret_local_buf;
            memset(ret_buf, 0, required_out_bytes);
        }

        GLsizei *length = (GLsizei *)ret_buf;
        GLint *size = (GLint *)(ret_buf + sizeof(GLsizei));
        GLenum *type = (GLenum *)(ret_buf + sizeof(GLsizei) + sizeof(GLint));
        GLchar *name = (GLchar *)(ret_buf + sizeof(GLsizei) +
            sizeof(GLint) + sizeof(GLenum));

        glGetActiveUniform((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), index, bufSize, length, size, type, name);

        guest_read(all_para[1].data, ret_buf, 0, required_out_bytes);
        if (ret_buf_allocated) {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_glGetAttachedShaders:
    {
        GLuint program;
        GLsizei maxCount;
        size_t output_bytes = 0;
        size_t header_bytes = sizeof(program) + sizeof(maxCount);
        size_t output_len;
        int temp_allocated = 0;
        unsigned char *temp;
        unsigned char *ret_buf;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetAttachedShaders ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], header_bytes, &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&program, temp, sizeof(program));
        memcpy(&maxCount, temp + sizeof(program), sizeof(maxCount));
        if (temp_allocated) {
            g_free(temp);
        }

        output_len = all_para[1].data_len;
        if (!express_gpu_gl_counted_array_bytes_with_prefix((int32_t)maxCount,
                sizeof(GLuint), sizeof(GLsizei), output_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_len)) {
            break;
        }

        ret_buf = g_try_malloc0(output_bytes);
        if (ret_buf == NULL) {
            break;
        }

        GLsizei *count = (GLsizei *)ret_buf;
        GLuint *shaders = (GLuint *)(ret_buf + sizeof(GLsizei));

        glGetAttachedShaders((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program), maxCount, count, shaders);

        guest_read(all_para[1].data, ret_buf, 0, output_bytes);
        g_free(ret_buf);
    }
    break;

    case FUNID_glGetProgramiv:
    {
        GLuint program;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetProgramiv) {
            break;
        }

        if (!glv3_get_uint_enum_params(&all_para[0], &program, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetProgramiv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetShaderiv:
    {
        GLuint shader;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetShaderiv) {
            break;
        }

        if (!glv3_get_uint_enum_params(&all_para[0], &shader, &pname) ||
            !glv3_get_query_output_bytes(pname, sizeof(GLint), &all_para[1],
                &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetShaderiv(
            (GLuint)get_host_shader_id(opengl_context, (unsigned int)shader),
            pname, params);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, params, 0, output_bytes);
        }
        g_free(params);
    }
    break;

    case FUNID_glGetUniformfv:
    {
        GLuint program;
        GLint location;
        GLuint host_program;
        size_t output_bytes;
        GLfloat *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetUniformfv ||
            !glv3_get_uint_int_params(&all_para[0], &program, &location)) {
            break;
        }

        host_program = (GLuint)get_host_program_id(opengl_context,
            (unsigned int)program);
        if (!glv3_get_uniform_output_bytes(host_program, location,
                sizeof(GLfloat), &all_para[1], &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) break;

        glGetUniformfv(host_program, location, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetUniformiv:
    {
        GLuint program;
        GLint location;
        GLuint host_program;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetUniformiv ||
            !glv3_get_uint_int_params(&all_para[0], &program, &location)) {
            break;
        }

        host_program = (GLuint)get_host_program_id(opengl_context,
            (unsigned int)program);
        if (!glv3_get_uniform_output_bytes(host_program, location,
                sizeof(GLint), &all_para[1], &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) break;

        glGetUniformiv(host_program, location, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetUniformuiv:
    {
        GLuint program;
        GLint location;
        GLuint host_program;
        size_t output_bytes;
        GLuint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetUniformuiv ||
            !glv3_get_uint_int_params(&all_para[0], &program, &location)) {
            break;
        }

        host_program = (GLuint)get_host_program_id(opengl_context,
            (unsigned int)program);
        if (!glv3_get_uniform_output_bytes(host_program, location,
                sizeof(GLuint), &all_para[1], &output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) break;

        glGetUniformuiv(host_program, location, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetUniformIndices:
    {
        GLuint program;
        GLsizei uniformCount;
        size_t output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        int temp_allocated = 0;
        unsigned char *temp;
        const GLchar **uniform_names = NULL;
        unsigned char *uniform_names_allocated = NULL;
        GLuint *uniform_indices = NULL;
        int names_valid = 1;

        if (para_num < PARA_NUM_MIN_glGetUniformIndices ||
            all_para[0].data_len < sizeof(program) + sizeof(uniformCount)) break;
        temp = glv3_get_guest_payload(&all_para[0],
            sizeof(program) + sizeof(uniformCount), &temp_allocated);
        if (temp == NULL) break;
        if (temp_allocated) no_ptr_buf = temp;

        memcpy(&program, temp, sizeof(program));
        memcpy(&uniformCount, temp + sizeof(program), sizeof(uniformCount));
        if (uniformCount < 0 || uniformCount > MAX_PARA_NUM - 2 ||
            para_num != (int)uniformCount + 2) break;
        if (uniformCount == 0) break;

        if (!express_gpu_gl_counted_array_bytes((int32_t)uniformCount, sizeof(GLuint),
                all_para[1 + uniformCount].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1 + uniformCount], output_bytes)) break;

        uniform_names = g_try_malloc_n((gsize)uniformCount, sizeof(*uniform_names));
        uniform_names_allocated = g_try_malloc0_n((gsize)uniformCount,
            sizeof(*uniform_names_allocated));
        if (uniform_names == NULL || uniform_names_allocated == NULL) {
            g_free(uniform_names);
            g_free(uniform_names_allocated);
            break;
        }

        for (int i = 0; i < uniformCount; ++i) {
            size_t encoded_size = 0;
            int name_allocated = 0;
            size_t name_size = all_para[1 + i].data_len;
            uniform_names[i] = glv3_get_guest_payload(
                &all_para[1 + i], name_size, &name_allocated);
            uniform_names_allocated[i] = (unsigned char)name_allocated;
            if (uniform_names[i] == NULL ||
                !express_gpu_gl_cstring_array_size(uniform_names[i], name_size,
                    1, &encoded_size)) {
                names_valid = 0;
                break;
            }
        }

        if (names_valid) {
            uniform_indices = g_try_malloc0(output_bytes);
            if (uniform_indices != NULL) {
                glGetUniformIndices((GLuint)get_host_program_id(opengl_context,
                    (unsigned int)program), uniformCount, uniform_names, uniform_indices);
                guest_read(all_para[1 + uniformCount].data, uniform_indices, 0, output_bytes);
            }
        }
        g_free(uniform_indices);
        for (int i = 0; i < uniformCount; ++i)
            if (uniform_names_allocated[i]) g_free((gpointer)uniform_names[i]);
        g_free(uniform_names);
        g_free(uniform_names_allocated);
    }
    break;
    case FUNID_glGetVertexAttribfv:
    {
        GLuint index;
        GLenum pname;
        size_t output_bytes;
        GLfloat *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetVertexAttribfv ||
            !glv3_get_uint_enum_params(&all_para[0], &index, &pname) ||
            !express_gpu_gl_vertex_attrib_output_bytes(pname, sizeof(*params),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetVertexAttribfv(index, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetVertexAttribiv:
    {
        GLuint index;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetVertexAttribiv ||
            !glv3_get_uint_enum_params(&all_para[0], &index, &pname) ||
            !express_gpu_gl_vertex_attrib_output_bytes(pname, sizeof(*params),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetVertexAttribiv(index, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetVertexAttribIiv:
    {
        GLuint index;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetVertexAttribIiv ||
            !glv3_get_uint_enum_params(&all_para[0], &index, &pname) ||
            !express_gpu_gl_vertex_attrib_output_bytes(pname, sizeof(*params),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetVertexAttribIiv(index, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetVertexAttribIuiv:
    {
        GLuint index;
        GLenum pname;
        size_t output_bytes;
        GLuint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetVertexAttribIuiv ||
            !glv3_get_uint_enum_params(&all_para[0], &index, &pname) ||
            !express_gpu_gl_vertex_attrib_output_bytes(pname, sizeof(*params),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) {
            break;
        }

        glGetVertexAttribIuiv(index, pname, params);
        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetBufferParameteriv:
    {
        GLenum target;
        GLenum pname;
        size_t output_bytes;
        GLint *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetBufferParameteriv ||
            !glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !express_gpu_gl_buffer_parameter_output_bytes(pname, sizeof(GLint),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) break;

        if (DSA_enable == 0) {
            glGetBufferParameteriv(target, pname, params);
        } else {
            GLuint bind_buffer = get_guest_binding_buffer(opengl_context, target);
            glGetNamedBufferParameteriv(bind_buffer, pname, params);
        }

        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetBufferParameteri64v:
    {
        GLenum target;
        GLenum pname;
        size_t output_bytes;
        GLint64 *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetBufferParameteri64v ||
            !glv3_get_enum_enum_params(&all_para[0], &target, &pname) ||
            !express_gpu_gl_buffer_parameter_output_bytes(pname, sizeof(GLint64),
                all_para[1].data_len, &output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            break;
        }

        params = g_try_malloc0(output_bytes);
        if (params == NULL) break;

        if (DSA_enable == 0) {
            glGetBufferParameteri64v(target, pname, params);
        } else {
            GLuint bind_buffer = get_guest_binding_buffer(opengl_context, target);
            glGetNamedBufferParameteri64v(bind_buffer, pname, params);
        }

        guest_read(all_para[1].data, params, 0, output_bytes);
        g_free(params);
    }
    break;
    case FUNID_glGetBooleanv:
    {
        GLenum pname;
        size_t output_bytes;
        size_t allocation_bytes;
        GLboolean *data;
        unsigned char *temp;
        int temp_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetBooleanv ||
            all_para[0].data_len < sizeof(pname)) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], sizeof(pname),
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&pname, temp, sizeof(pname));
        if (temp_allocated) {
            g_free(temp);
        }

        if (!glv3_get_query_output_bytes(pname, sizeof(GLboolean),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLboolean) : output_bytes;
        data = g_try_malloc0(allocation_bytes);
        if (data == NULL) {
            break;
        }

        glGetBooleanv(pname, data);
        if (output_bytes != 0) {
            guest_read(all_para[1].data, data, 0, output_bytes);
        }
        g_free(data);
    }
    break;

    case FUNID_glGetBooleani_v:
    {
        GLenum target;
        GLuint index;
        size_t output_bytes;
        size_t allocation_bytes;
        GLboolean *data;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetBooleani_v ||
            !glv3_get_enum_index_params(&all_para[0], &target, &index)) {
            break;
        }

        if (!glv3_get_query_output_bytes(target, sizeof(GLboolean),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLboolean) : output_bytes;
        data = g_try_malloc0(allocation_bytes);
        if (data == NULL) {
            break;
        }

        if (DSA_enable != 0) {
            printf("@todo! glGetBooleani_v target %x index %x with dsa\n", target, index);
        }

        glGetBooleani_v(target, index, data);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, data, 0, output_bytes);
        }
        g_free(data);
    }
    break;

    case FUNID_glGetFloatv:
    {
        GLenum pname;
        size_t output_bytes;
        size_t allocation_bytes;
        GLfloat *data;
        unsigned char *temp;
        int temp_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetFloatv ||
            all_para[0].data_len < sizeof(pname)) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], sizeof(pname),
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&pname, temp, sizeof(pname));
        if (temp_allocated) {
            g_free(temp);
        }

        if (!glv3_get_query_output_bytes(pname, sizeof(GLfloat),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLfloat) : output_bytes;
        data = g_try_malloc0(allocation_bytes);
        if (data == NULL) {
            break;
        }

        glGetFloatv(pname, data);
        if (output_bytes != 0) {
            guest_read(all_para[1].data, data, 0, output_bytes);
        }
        g_free(data);
    }
    break;

    case FUNID_glGetIntegerv:
    {
        GLenum pname;
        size_t output_bytes;
        size_t allocation_bytes;
        GLint *data;
        unsigned char *temp;
        int temp_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetIntegerv ||
            all_para[0].data_len < sizeof(pname)) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], sizeof(pname),
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&pname, temp, sizeof(pname));
        if (temp_allocated) {
            g_free(temp);
        }

        if (!glv3_get_query_output_bytes(pname, sizeof(GLint),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLint) : output_bytes;
        data = g_try_malloc0(allocation_bytes);
        if (data == NULL) {
            break;
        }

        glGetIntegerv(pname, data);
        if (output_bytes != 0) {
            guest_read(all_para[1].data, data, 0, output_bytes);
        }
        g_free(data);
    }
    break;

    case FUNID_glGetIntegeri_v:
    {
        GLenum target;
        GLuint index;
        size_t output_bytes;
        size_t allocation_bytes;
        GLint *data;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetIntegeri_v ||
            !glv3_get_enum_index_params(&all_para[0], &target, &index)) {
            break;
        }

        if (!glv3_get_query_output_bytes(target, sizeof(GLint),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLint) : output_bytes;
        data = g_try_malloc0(allocation_bytes);
        if (data == NULL) {
            break;
        }

        if (DSA_enable != 0) {
            printf("@todo! glGetIntegeri_v target %x index %x with dsa\n", target, index);
        }

        glGetIntegeri_v(target, index, data);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, data, 0, output_bytes);
        }
        g_free(data);
    }
    break;

    case FUNID_glGetInteger64v:
    {
        GLenum pname;
        size_t output_bytes;
        size_t allocation_bytes;
        GLint64 *data;
        unsigned char *temp;
        int temp_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetInteger64v ||
            all_para[0].data_len < sizeof(pname)) {
            break;
        }

        temp = glv3_get_guest_payload(&all_para[0], sizeof(pname),
            &temp_allocated);
        if (temp == NULL) {
            break;
        }

        memcpy(&pname, temp, sizeof(pname));
        if (temp_allocated) {
            g_free(temp);
        }

        if (!glv3_get_query_output_bytes(pname, sizeof(GLint64),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLint64) : output_bytes;
        data = g_try_malloc0(allocation_bytes);
        if (data == NULL) {
            break;
        }

        glGetInteger64v(pname, data);
        if (output_bytes != 0) {
            guest_read(all_para[1].data, data, 0, output_bytes);
        }
        g_free(data);
    }
    break;

    case FUNID_glGetInteger64i_v:
    {
        GLenum target;
        GLuint index;
        size_t output_bytes;
        size_t allocation_bytes;
        GLint64 *data;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetInteger64i_v ||
            !glv3_get_enum_index_params(&all_para[0], &target, &index)) {
            break;
        }

        if (!glv3_get_query_output_bytes(target, sizeof(GLint64),
                &all_para[1], &output_bytes)) {
            break;
        }

        allocation_bytes = output_bytes == 0 ? sizeof(GLint64) : output_bytes;
        data = g_try_malloc0(allocation_bytes);
        if (data == NULL) {
            break;
        }

        if (DSA_enable != 0) {
            printf("@todo! glGetInteger64i_v target %x index %x with dsa\n", target, index);
        }

        glGetInteger64i_v(target, index, data);

        if (output_bytes != 0) {
            guest_read(all_para[1].data, data, 0, output_bytes);
        }
        g_free(data);
    }
    break;

    case FUNID_glMapBufferRange_read:
    {
        GLenum target;
        GLintptr offset;
        GLsizeiptr length;
        GLbitfield access;
        size_t header_bytes = sizeof(target) + sizeof(offset) +
            sizeof(length) + sizeof(access);
        size_t output_bytes = 0;
        unsigned char *payload;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMapBufferRange_read ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        memcpy(&target, payload, sizeof(target));
        memcpy(&offset, payload + sizeof(target), sizeof(offset));
        memcpy(&length, payload + sizeof(target) + sizeof(offset),
            sizeof(length));
        memcpy(&access, payload + sizeof(target) + sizeof(offset) +
            sizeof(length), sizeof(access));
        if (payload_allocated) {
            g_free(payload);
        }

        if (offset < 0 || length <= 0) {
            break;
        }

        if ((access & GL_MAP_READ_BIT) != 0 &&
            (!express_gpu_gl_signed_output_bytes((int64_t)length,
                all_para[1].data_len, &output_bytes) ||
             !glv3_guest_payload_capacity(&all_para[1], output_bytes))) {
            break;
        }

        d_glMapBufferRange_read(opengl_context, target, offset, length,
            access, all_para[1].data);
    }
    break;

    case FUNID_glReadPixels_without_bound:

    {

        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;
        GLenum format;
        GLenum type;
        GLint buf_len;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glReadPixels_without_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 28 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        type = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        buf_len = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        void *pixels = all_para[1].data;

        d_glReadPixels_without_bound(opengl_context, x, y, width, height, format, type, buf_len, pixels);
    }
    break;

    case FUNID_glTestPointer3:

    {

        GLint a;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestPointer3)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        Guest_Mem *b = all_para[1].data;

        Guest_Mem *c = all_para[2].data;

        GLint ret = d_glTestPointer3(opengl_context, a, b, c);

        guest_read(all_para[3].data, &ret, 0, sizeof(GLint));
    }
    break;

    case FUNID_glFlush:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glFlush)
        {
            break;
        }
        express_printf("glFlush\n");
        glFlush();
    }
    break;

    case FUNID_glFinish:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glFinish)
        {
            break;
        }
        express_printf("glFinish\n");
        glFinish();
    }
    break;

    case FUNID_glBeginQuery:
    {
        GLenum target;
        GLuint id;
        size_t header_bytes = sizeof(target) + sizeof(id);
        unsigned char *payload;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBeginQuery ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        memcpy(&target, payload, sizeof(target));
        memcpy(&id, payload + sizeof(target), sizeof(id));
        if (payload_allocated) {
            g_free(payload);
        }

        glBeginQuery(target, (GLuint)get_host_query_id(opengl_context,
            (unsigned int)id));
    }
    break;

    case FUNID_glEndQuery:
    {
        GLenum target;
        size_t header_bytes = sizeof(target);
        unsigned char *payload;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glEndQuery ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        memcpy(&target, payload, sizeof(target));
        if (payload_allocated) {
            g_free(payload);
        }

        glEndQuery(target);
    }
    break;

    case FUNID_glViewport:

    {

        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glViewport)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glViewport_special(opengl_context, x, y, width, height);
    }
    break;

    case FUNID_glTexStorage2D:

    {

        GLenum target;
        GLsizei levels;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTexStorage2D)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        levels = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        if (DSA_enable != 0)
        {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glTextureStorage2D(bind_texture, levels, internalformat, width, height);
        }
        else
        {
            glTexStorage2D(target, levels, internalformat, width, height);
        }
    }
    break;

    case FUNID_glTexStorage3D:

    {

        GLenum target;
        GLsizei levels;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;
        GLsizei depth;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTexStorage3D)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 24 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        levels = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        depth = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        if (DSA_enable != 0)
        {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glTextureStorage3D(bind_texture, levels, internalformat, width, height, depth);
        }
        else
        {
            glTexStorage3D(target, levels, internalformat, width, height, depth);
        }
    }
    break;

    case FUNID_glTexImage2D_with_bound:

    {

        GLenum target;
        GLint level;
        GLint internalformat;
        GLsizei width;
        GLsizei height;
        GLint border;
        GLenum format;
        GLenum type;
        GLintptr pixels;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        glv3_trace_texture_dispatch("teximage2d-with-bound-params", call,
            opengl_context, para_num, all_para);
        if (para_num < PARA_NUM_MIN_glTexImage2D_with_bound)
        {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=teximage2d-with-bound reason=parameter-count returned=%d expected=%d\n",
                   para_num, PARA_NUM_MIN_glTexImage2D_with_bound);
            fflush(stdout);
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 40 * 1)
        {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=teximage2d-with-bound reason=short-header descriptor_len=%zu required=40\n",
                   temp_len);
            fflush(stdout);
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        border = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        type = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        pixels = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        printf("[FF-TRACE] TEXTURE_DISPATCH_OK function=teximage2d-with-bound target=0x%x size=%dx%d internal=0x%x format=0x%x type=0x%x pbo_offset=%lld\n",
               target, width, height, internalformat, format, type,
               (long long)pixels);
        fflush(stdout);
        d_glTexImage2D_with_bound(opengl_context, target, level, internalformat, width, height, border, format, type, pixels);
    }
    break;

    case FUNID_glTexSubImage2D_with_bound:

    {

        GLenum target;
        GLint level;
        GLint xoffset;
        GLint yoffset;
        GLsizei width;
        GLsizei height;
        GLenum format;
        GLenum type;
        GLintptr pixels;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        glv3_trace_texture_dispatch("texsubimage2d-with-bound-params", call,
            opengl_context, para_num, all_para);
        if (para_num < PARA_NUM_MIN_glTexSubImage2D_with_bound)
        {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=texsubimage2d-with-bound reason=parameter-count returned=%d expected=%d\n",
                   para_num, PARA_NUM_MIN_glTexSubImage2D_with_bound);
            fflush(stdout);
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 40 * 1)
        {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=texsubimage2d-with-bound reason=short-header descriptor_len=%zu required=40\n",
                   temp_len);
            fflush(stdout);
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        xoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        yoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        type = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        pixels = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        printf("[FF-TRACE] TEXTURE_DISPATCH_OK function=texsubimage2d-with-bound target=0x%x offset=%d,%d size=%dx%d format=0x%x type=0x%x pbo_offset=%lld\n",
               target, xoffset, yoffset, width, height, format, type,
               (long long)pixels);
        fflush(stdout);
        d_glTexSubImage2D_with_bound(opengl_context, target, level, xoffset, yoffset, width, height, format, type, pixels);
    }
    break;

    case FUNID_glTexImage3D_with_bound:

    {

        GLenum target;
        GLint level;
        GLint internalformat;
        GLsizei width;
        GLsizei height;
        GLsizei depth;
        GLint border;
        GLenum format;
        GLenum type;
        GLintptr pixels;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTexImage3D_with_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 44 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        depth = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        border = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        type = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        pixels = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glTexImage3D_with_bound(opengl_context, target, level, internalformat, width, height, depth, border, format, type, pixels);
    }
    break;

    case FUNID_glTexSubImage3D_with_bound:

    {

        GLenum target;
        GLint level;
        GLint xoffset;
        GLint yoffset;
        GLint zoffset;
        GLsizei width;
        GLsizei height;
        GLsizei depth;
        GLenum format;
        GLenum type;
        GLintptr pixels;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTexSubImage3D_with_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 48 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        xoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        yoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        zoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        depth = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        type = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        pixels = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glTexSubImage3D_with_bound(opengl_context, target, level, xoffset, yoffset, zoffset, width, height, depth, format, type, pixels);
    }
    break;

    case FUNID_glReadPixels_with_bound:

    {

        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;
        GLenum format;
        GLenum type;
        GLintptr pixels;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glReadPixels_with_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 32 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        type = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        pixels = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glReadPixels_with_bound(opengl_context, x, y, width, height, format, type, pixels);
    }
    break;

    case FUNID_glCompressedTexImage2D_with_bound:

    {

        GLenum target;
        GLint level;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;
        GLint border;
        GLsizei imageSize;
        GLintptr data;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCompressedTexImage2D_with_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 36 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        border = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        imageSize = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        data = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glCompressedTexImage2D_with_bound(opengl_context, target, level, internalformat, width, height, border, imageSize, data);
    }
    break;

    case FUNID_glCompressedTexSubImage2D_with_bound:

    {

        GLenum target;
        GLint level;
        GLint xoffset;
        GLint yoffset;
        GLsizei width;
        GLsizei height;
        GLenum format;
        GLsizei imageSize;
        GLintptr data;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCompressedTexSubImage2D_with_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 40 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        xoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        yoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        imageSize = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        data = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glCompressedTexSubImage2D_with_bound(opengl_context, target, level, xoffset, yoffset, width, height, format, imageSize, data);
    }
    break;

    case FUNID_glCompressedTexImage3D_with_bound:

    {

        GLenum target;
        GLint level;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;
        GLsizei depth;
        GLint border;
        GLsizei imageSize;
        GLintptr data;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCompressedTexImage3D_with_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 40 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        depth = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        border = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        imageSize = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        data = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glCompressedTexImage3D_with_bound(opengl_context, target, level, internalformat, width, height, depth, border, imageSize, data);
    }
    break;

    case FUNID_glCompressedTexSubImage3D_with_bound:

    {

        GLenum target;
        GLint level;
        GLint xoffset;
        GLint yoffset;
        GLint zoffset;
        GLsizei width;
        GLsizei height;
        GLsizei depth;
        GLenum format;
        GLsizei imageSize;
        GLintptr data;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCompressedTexSubImage3D_with_bound)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 48 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        xoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        yoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        zoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        depth = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        format = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        imageSize = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        data = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glCompressedTexSubImage3D_with_bound(opengl_context, target, level, xoffset, yoffset, zoffset, width, height, depth, format, imageSize, data);
    }
    break;

    case FUNID_glCopyTexImage2D:

    {

        GLenum target;
        GLint level;
        GLenum internalformat;
        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;
        GLint border;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCopyTexImage2D)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 32 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        border = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        if (DSA_enable != 0)
        {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            if (glCopyTextureImage2DEXT == NULL)
            {
                printf("error! glCopyTextureImage2DEXT is NULL!\n");
            }
            glCopyTextureImage2DEXT(bind_texture, target, level, internalformat, x, y, width, height, border);
        }
        else
        {
            glCopyTexImage2D(target, level, internalformat, x, y, width, height, border);
        }
    }
    break;

    case FUNID_glCopyTexSubImage2D:

    {

        GLenum target;
        GLint level;
        GLint xoffset;
        GLint yoffset;
        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCopyTexSubImage2D)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 32 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        xoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        yoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        if (DSA_enable != 0)
        {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glCopyTextureSubImage2D(bind_texture, level, xoffset, yoffset, x, y, width, height);
        }
        else
        {
            glCopyTexSubImage2D(target, level, xoffset, yoffset, x, y, width, height);
        }
    }
    break;

    case FUNID_glCopyTexSubImage3D:

    {

        GLenum target;
        GLint level;
        GLint xoffset;
        GLint yoffset;
        GLint zoffset;
        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCopyTexSubImage3D)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 36 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        xoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        yoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        zoffset = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        if (DSA_enable != 0)
        {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glCopyTextureSubImage3D(bind_texture, level, xoffset, yoffset, zoffset, x, y, width, height);
        }
        else
        {
            glCopyTexSubImage3D(target, level, xoffset, yoffset, zoffset, x, y, width, height);
        }
    }
    break;

    case FUNID_glVertexAttribPointer_with_bound:
    {
        GLuint index;
        GLint size;
        GLenum type;
        GLboolean normalized;
        GLsizei stride;
        GLintptr pointer;
        const size_t header_bytes = 3 * sizeof(uint32_t) + sizeof(uint32_t) +
            sizeof(int32_t) + sizeof(int64_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t index_value = 0;
        int32_t size_value = 0;
        uint32_t type_value = 0;
        uint8_t normalized_value = 0;
        int32_t stride_value = 0;
        int64_t pointer_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribPointer_with_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_pointer_bound_header_decode(
                payload, all_para[0].data_len, &index_value, &size_value,
                &type_value, &normalized_value, &stride_value,
                &pointer_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        index = (GLuint)index_value;
        size = (GLint)size_value;
        type = (GLenum)type_value;
        normalized = (GLboolean)normalized_value;
        stride = (GLsizei)stride_value;
        pointer = (GLintptr)pointer_value;

        d_glVertexAttribPointer_with_bound(opengl_context, index, size, type,
            normalized, stride, pointer);
    }
    break;

    case FUNID_glVertexAttribPointer_offset:
    {
        GLuint index;
        GLuint size;
        GLenum type;
        GLboolean normalized;
        GLsizei stride;
        GLuint index_father;
        GLintptr offset;
        const size_t header_bytes = 6 * sizeof(uint32_t) + sizeof(int64_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t index_value = 0;
        uint32_t size_value = 0;
        uint32_t type_value = 0;
        uint8_t normalized_value = 0;
        int32_t stride_value = 0;
        uint32_t index_father_value = 0;
        int64_t offset_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribPointer_offset) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_pointer_offset_header_decode(
                payload, all_para[0].data_len, &index_value, &size_value,
                &type_value, &normalized_value, &stride_value,
                &index_father_value, &offset_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        index = (GLuint)index_value;
        size = (GLuint)size_value;
        type = (GLenum)type_value;
        normalized = (GLboolean)normalized_value;
        stride = (GLsizei)stride_value;
        index_father = (GLuint)index_father_value;
        offset = (GLintptr)offset_value;

        d_glVertexAttribPointer_offset(opengl_context, index, size, type,
            normalized, stride, index_father, offset);
    }
    break;

    case FUNID_glMapBufferRange_write:
    {
        GLenum target = 0;
        GLintptr offset = 0;
        GLsizeiptr length = 0;
        GLbitfield access = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMapBufferRange_write ||
            !glv3_get_map_buffer_range_write_params(&all_para[0], &target,
                &offset, &length, &access)) {
            break;
        }

        d_glMapBufferRange_write(opengl_context, target, offset, length,
            access);
    }
    break;

    case FUNID_glUnmapBuffer_special:
    {
        GLenum target = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glUnmapBuffer_special ||
            !glv3_get_unmap_buffer_target(&all_para[0], &target)) {
            break;
        }

        d_glUnmapBuffer_special(opengl_context, target);
    }
    break;

    case FUNID_glWaitSync:
    {
        uint64_t sync_handle;
        uint32_t flags_value;
        uint64_t timeout_value;
        GLbitfield flags;
        GLuint64 timeout;
        size_t header_bytes = 2 * sizeof(uint64_t) + sizeof(uint32_t);
        unsigned char *payload;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glWaitSync ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_sync_wait_header_decode(payload, header_bytes,
                &sync_handle, &flags_value, &timeout_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }
        if (payload_allocated) {
            g_free(payload);
        }
        flags = (GLbitfield)flags_value;
        timeout = (GLuint64)timeout_value;

        express_printf("glWaitSync context %llx guest %u host %llu timeout %llu\n",
            opengl_context, (unsigned int)sync_handle,
            (GLsync)get_host_sync_id(opengl_context, (unsigned int)sync_handle),
            timeout);
        glWaitSync((GLsync)get_host_sync_id(opengl_context,
            (unsigned int)sync_handle), flags, timeout);
    }
    break;

    case FUNID_glShaderBinary:
    {
        GLsizei count;
        GLenum binaryFormat;
        GLsizei length;
        size_t header_bytes = 3 * sizeof(uint32_t);
        size_t shader_ids_offset = 0;
        size_t binary_offset = 0;
        size_t shader_ids_bytes = 0;
        size_t required_bytes = 0;
        unsigned char *header_payload = NULL;
        unsigned char *payload = NULL;
        GLuint *aligned_shaders = NULL;
        int header_allocated = 0;
        int payload_allocated = 0;
        int32_t shader_count = 0;
        int32_t binary_length = 0;
        uint32_t binary_format = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glShaderBinary ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        header_payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &header_allocated);
        if (header_payload == NULL) {
            break;
        }

        if (!express_gpu_gl_shader_binary_payload_layout(header_payload,
                all_para[0].data_len, &shader_count, &binary_format,
                &binary_length, &shader_ids_offset, &binary_offset,
                &required_bytes)) {
            if (header_allocated) {
                g_free(header_payload);
            }
            break;
        }
        if (header_allocated) {
            g_free(header_payload);
        }

        payload = glv3_get_guest_payload(&all_para[0], required_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        count = (GLsizei)shader_count;
        binaryFormat = (GLenum)binary_format;
        length = (GLsizei)binary_length;
        shader_ids_bytes = binary_offset - shader_ids_offset;
        if (count > 0) {
            aligned_shaders = g_try_malloc(shader_ids_bytes);
            if (aligned_shaders == NULL) {
                if (payload_allocated) {
                    g_free(payload);
                }
                break;
            }
            memcpy(aligned_shaders, payload + shader_ids_offset,
                shader_ids_bytes);
        }

        glShaderBinary(count, aligned_shaders, binaryFormat,
            payload + binary_offset, length);

        if (aligned_shaders != NULL) {
            g_free(aligned_shaders);
        }
        if (payload_allocated) {
            g_free(payload);
        }
    }
    break;

    case FUNID_glProgramBinary_special:
    {
        GLuint program;
        GLenum binaryFormat;
        GLsizei length;
        const size_t header_bytes = 3 * sizeof(uint32_t);
        size_t binary_offset = 0;
        size_t required_bytes = 0;
        unsigned char *header_payload = NULL;
        unsigned char *payload = NULL;
        int header_allocated = 0;
        int payload_allocated = 0;
        uint32_t program_id = 0;
        uint32_t binary_format = 0;
        int32_t binary_length = 0;
        int ret_int = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramBinary_special ||
            all_para[0].data_len < header_bytes ||
            all_para[1].data_len != sizeof(ret_int) ||
            !glv3_guest_payload_capacity(&all_para[1], sizeof(ret_int))) {
            break;
        }

        header_payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &header_allocated);
        if (header_payload == NULL) {
            break;
        }

        if (!express_gpu_gl_program_binary_payload_layout(header_payload,
                all_para[0].data_len, &program_id, &binary_format,
                &binary_length, &binary_offset, &required_bytes)) {
            if (header_allocated) {
                g_free(header_payload);
            }
            break;
        }
        if (header_allocated) {
            g_free(header_payload);
        }

        payload = glv3_get_guest_payload(&all_para[0], required_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        program = (GLuint)program_id;
        binaryFormat = (GLenum)binary_format;
        length = (GLsizei)binary_length;

        express_printf("context %llx program binary %u host %u\n",
            opengl_context, program,
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program));
        d_glProgramBinary_special(opengl_context,
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            binaryFormat, payload + binary_offset, length, &ret_int);

        guest_read(all_para[1].data, &ret_int, 0, sizeof(ret_int));

        if (payload_allocated) {
            g_free(payload);
        }
    }
    break;

    case FUNID_glDrawBuffers:
    {
        GLsizei n;
        const size_t header_bytes = sizeof(int32_t);
        size_t buffers_offset = 0;
        size_t required_bytes = 0;
        size_t buffers_bytes = 0;
        unsigned char *header_payload = NULL;
        unsigned char *payload = NULL;
        GLenum *aligned_buffers = NULL;
        int header_allocated = 0;
        int payload_allocated = 0;
        int32_t buffer_count = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawBuffers ||
            all_para[0].data_len < header_bytes) {
            break;
        }

        header_payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &header_allocated);
        if (header_payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_buffers_payload_layout(header_payload,
                all_para[0].data_len, &buffer_count, &buffers_offset,
                &required_bytes)) {
            if (header_allocated) {
                g_free(header_payload);
            }
            break;
        }
        if (header_allocated) {
            g_free(header_payload);
        }

        payload = glv3_get_guest_payload(&all_para[0], required_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        n = (GLsizei)buffer_count;
        buffers_bytes = required_bytes - buffers_offset;
        if (n > 0) {
            aligned_buffers = g_try_malloc(buffers_bytes);
            if (aligned_buffers == NULL) {
                if (payload_allocated) {
                    g_free(payload);
                }
                break;
            }
            memcpy(aligned_buffers, payload + buffers_offset, buffers_bytes);
        }

        glDrawBuffers(n, aligned_buffers);

        if (aligned_buffers != NULL) {
            g_free(aligned_buffers);
        }
        if (payload_allocated) {
            g_free(payload);
        }
    }
    break;

    case FUNID_glDrawArrays_origin:
    {
        GLenum mode;
        GLint first;
        GLsizei count;
        const size_t header_bytes = sizeof(uint32_t) + 2 * sizeof(int32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        int32_t first_value = 0;
        int32_t count_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawArrays_origin) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_arrays_header_decode(payload,
                all_para[0].data_len, &mode_value, &first_value,
                &count_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        first = (GLint)first_value;
        count = (GLsizei)count_value;
        d_glDrawArrays_origin(opengl_context, mode, first, count);
    }
    break;

    case FUNID_glDrawArraysInstanced_origin:
    {
        GLenum mode;
        GLint first;
        GLsizei count;
        GLsizei instancecount;
        const size_t header_bytes = sizeof(uint32_t) + 3 * sizeof(int32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        int32_t first_value = 0;
        int32_t count_value = 0;
        int32_t instance_count_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawArraysInstanced_origin) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_arrays_instanced_header_decode(payload,
                all_para[0].data_len, &mode_value, &first_value,
                &count_value, &instance_count_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        first = (GLint)first_value;
        count = (GLsizei)count_value;
        instancecount = (GLsizei)instance_count_value;
        d_glDrawArraysInstanced_origin(opengl_context, mode, first, count,
            instancecount);
    }
    break;

    case FUNID_glDrawElementsInstanced_with_bound:
    {
        GLenum mode;
        GLsizei count;
        GLenum type;
        GLsizeiptr indices;
        GLsizei instancecount;
        const size_t header_bytes = 3 * sizeof(uint32_t) +
            sizeof(int64_t) + sizeof(int32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        int32_t count_value = 0;
        uint32_t type_value = 0;
        int64_t indices_value = 0;
        int32_t instance_count_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawElementsInstanced_with_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_elements_instanced_bound_header_decode(
                payload, all_para[0].data_len, &mode_value, &count_value,
                &type_value, &indices_value, &instance_count_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        count = (GLsizei)count_value;
        type = (GLenum)type_value;
        indices = (GLsizeiptr)indices_value;
        instancecount = (GLsizei)instance_count_value;
        d_glDrawElementsInstanced_with_bound(opengl_context, mode, count,
            type, indices, instancecount);
    }
    break;

    case FUNID_glDrawElements_with_bound:
    {
        GLenum mode;
        GLsizei count;
        GLenum type;
        GLsizeiptr indices;
        const size_t header_bytes = 3 * sizeof(uint32_t) + sizeof(int64_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        int32_t count_value = 0;
        uint32_t type_value = 0;
        int64_t indices_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawElements_with_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_elements_bound_header_decode(payload,
                all_para[0].data_len, &mode_value, &count_value,
                &type_value, &indices_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        count = (GLsizei)count_value;
        type = (GLenum)type_value;
        indices = (GLsizeiptr)indices_value;
        d_glDrawElements_with_bound(opengl_context, mode, count, type,
            indices);
    }
    break;

    case FUNID_glDrawRangeElements_with_bound:
    {
        GLenum mode;
        GLuint start;
        GLuint end;
        GLsizei count;
        GLenum type;
        GLsizeiptr indices;
        const size_t header_bytes = 5 * sizeof(uint32_t) + sizeof(int64_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        uint32_t start_value = 0;
        uint32_t end_value = 0;
        int32_t count_value = 0;
        uint32_t type_value = 0;
        int64_t indices_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawRangeElements_with_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_range_elements_bound_header_decode(
                payload, all_para[0].data_len, &mode_value, &start_value,
                &end_value, &count_value, &type_value, &indices_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        start = (GLuint)start_value;
        end = (GLuint)end_value;
        count = (GLsizei)count_value;
        type = (GLenum)type_value;
        indices = (GLsizeiptr)indices_value;

        d_glDrawRangeElements_with_bound(opengl_context, mode, start, end,
            count, type, indices);
    }
    break;

    case FUNID_glTestIntAsyn:

    {

        GLint a;
        GLuint b;
        GLfloat c;
        GLdouble d;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTestIntAsyn)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        b = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        c = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        d = *(GLdouble *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        glTestIntAsyn(a, b, c, d);
    }
    break;

    case FUNID_glPrintfAsyn:

    {

        GLint a;
        GLuint size;
        GLdouble c;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glPrintfAsyn)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        a = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        size = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        c = *(GLdouble *)(temp + temp_loc);
        temp_loc += 8;

        const GLchar *out_string = (const GLchar *)(temp + temp_loc);
        temp_loc += strlen(out_string) + 1;

        if (temp_len < temp_loc)
        {
            break;
        }

        glPrintfAsyn(a, size, c, out_string);
    }
    break;

    case FUNID_glEGLImageTargetTexture2DOES:

    {

        GLenum target;
        GLeglImageOES imageSize;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glEGLImageTargetTexture2DOES)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        imageSize = *(GLeglImageOES *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glEGLImageTargetTexture2DOES(opengl_context, target, imageSize);
    }
    break;

    case FUNID_glEGLImageTargetRenderbufferStorageOES:

    {

        GLenum target;
        GLeglImageOES image;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glEGLImageTargetRenderbufferStorageOES)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        image = *(GLeglImageOES *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glEGLImageTargetRenderbufferStorageOES(opengl_context, target, image);
    }
    break;

    case FUNID_glGenBuffers:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenBuffers)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *buffers = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenBuffers(opengl_context, n, buffers);
    }
    break;

    case FUNID_glGenRenderbuffers:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenRenderbuffers)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *renderbuffers = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenRenderbuffers(opengl_context, n, renderbuffers);
    }
    break;

    case FUNID_glGenTextures:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenTextures)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *textures = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenTextures(opengl_context, n, textures);
    }
    break;

    case FUNID_glGenSamplers:

    {

        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenSamplers)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *samplers = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenSamplers(opengl_context, count, samplers);
    }
    break;

    case FUNID_glCreateProgram:

    {

        GLuint program;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCreateProgram)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glCreateProgram(opengl_context, program);
    }
    break;

    case FUNID_glCreateShader:

    {

        GLenum type;
        GLuint shader;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCreateShader)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        type = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        shader = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glCreateShader(opengl_context, type, shader);
    }
    break;

    case FUNID_glFenceSync:

    {

        GLenum condition;
        GLbitfield flags;
        GLsync sync;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glFenceSync)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        condition = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        flags = *(GLbitfield *)(temp + temp_loc);
        temp_loc += 4;

        sync = *(GLsync *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glFenceSync(opengl_context, condition, flags, sync);
    }
    break;

    case FUNID_glCreateShaderProgramv_special:

    {

        GLenum type;
        GLsizei count;
        GLuint program;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCreateShaderProgramv_special)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        size_t temp_loc = 0;
        type = *(GLenum *)(temp + temp_loc);
        temp_loc += sizeof(type);
        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += sizeof(count);
        program = *(GLuint *)(temp + temp_loc);
        temp_loc += sizeof(program);

        size_t string_bytes = 0;
        const GLchar **strings = NULL;
        if (!express_gpu_gl_cstring_array_size(
                temp + temp_loc, temp_len - temp_loc, (int32_t)count,
                &string_bytes)) {
            break;
        }
        if (count > 0) {
            strings = g_try_malloc_n((gsize)count, sizeof(*strings));
            if (strings == NULL ||
                !express_gpu_gl_parse_cstring_array(
                    temp + temp_loc, temp_len - temp_loc, (int32_t)count,
                    (const char **)strings, (size_t)count, &string_bytes)) {
                g_free(strings);
                break;
            }
        }

        int out_buf_len = all_para[1].data_len;
        int ret_int = 0;
        int *program_data_len = &ret_int;
        if (out_buf_len != (int)sizeof(*program_data_len)) {
            g_free(strings);
            break;
        }
        d_glCreateShaderProgramv_special(
            opengl_context, type, count, strings, program, program_data_len);
        guest_read(all_para[1].data, program_data_len, 0, out_buf_len);
        g_free(strings);
    }
    break;

    case FUNID_glGenFramebuffers:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenFramebuffers)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *framebuffers = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenFramebuffers(opengl_context, n, framebuffers);
    }
    break;

    case FUNID_glGenProgramPipelines:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenProgramPipelines)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *pipelines = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenProgramPipelines(opengl_context, n, pipelines);
    }
    break;

    case FUNID_glGenTransformFeedbacks:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenTransformFeedbacks)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *ids = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenTransformFeedbacks(opengl_context, n, ids);
    }
    break;

    case FUNID_glGenVertexArrays:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenVertexArrays)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *arrays = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenVertexArrays(opengl_context, n, arrays);
    }
    break;

    case FUNID_glGenQueries:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenQueries)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *ids = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glGenQueries(opengl_context, n, ids);
    }
    break;

    case FUNID_glDeleteBuffers_origin:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteBuffers_origin)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *buffers = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteBuffers(opengl_context, n, buffers);
    }
    break;

    case FUNID_glDeleteRenderbuffers:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteRenderbuffers)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *renderbuffers = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteRenderbuffers(opengl_context, n, renderbuffers);
    }
    break;

    case FUNID_glDeleteTextures:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteTextures)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *textures = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteTextures(opengl_context, n, textures);
    }
    break;

    case FUNID_glDeleteSamplers:

    {

        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteSamplers)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *samplers = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteSamplers(opengl_context, count, samplers);
    }
    break;

    case FUNID_glDeleteProgram_origin:

    {

        GLuint program;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteProgram_origin)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteProgram(opengl_context, program);
    }
    break;

    case FUNID_glDeleteShader:

    {

        GLuint shader;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteShader)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        shader = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteShader(opengl_context, shader);
    }
    break;

    case FUNID_glDeleteSync:

    {

        GLsync sync;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteSync)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        sync = *(GLsync *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteSync(opengl_context, sync);
    }
    break;

    case FUNID_glDeleteFramebuffers:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteFramebuffers)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *framebuffers = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteFramebuffers(opengl_context, n, framebuffers);
    }
    break;

    case FUNID_glDeleteProgramPipelines:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteProgramPipelines)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *pipelines = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteProgramPipelines(opengl_context, n, pipelines);
    }
    break;

    case FUNID_glDeleteTransformFeedbacks:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteTransformFeedbacks)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *ids = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteTransformFeedbacks(opengl_context, n, ids);
    }
    break;

    case FUNID_glDeleteVertexArrays_origin:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteVertexArrays_origin)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *arrays = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteVertexArrays(opengl_context, n, arrays);
    }
    break;

    case FUNID_glDeleteQueries:

    {

        GLsizei n;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDeleteQueries)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *ids = (const GLuint *)(temp + temp_loc);
        temp_loc += n * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDeleteQueries(opengl_context, n, ids);
    }
    break;

    case FUNID_glLinkProgram_special:

    {

        GLuint program;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glLinkProgram_special)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        int out_buf_len = all_para[1].data_len;

        int ret_int = 0;

        int *program_data_len = (int *)(&ret_int);

        if (out_buf_len != 4)
        {

            printf("error! glLinkProgram program_data_len != 4 %d\n", out_buf_len);
            break;
        }

        express_printf("context %llx link program %u host %u\n", opengl_context, program,
                       (GLuint)get_host_program_id(opengl_context, (unsigned int)program));
        d_glLinkProgram_special(opengl_context, (GLuint)get_host_program_id(opengl_context, (unsigned int)program), program_data_len);

        guest_read(all_para[1].data, program_data_len, 0, out_buf_len);
    }
    break;

    case FUNID_glPixelStorei_origin:

    {

        GLenum pname;
        GLint param;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glPixelStorei_origin)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        pname = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        param = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glPixelStorei_origin(opengl_context, pname, param);
    }
    break;

    case FUNID_glDisableVertexAttribArray_origin:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDisableVertexAttribArray_origin)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glDisableVertexAttribArray_origin(opengl_context, index);
    }
    break;

    case FUNID_glEnableVertexAttribArray_origin:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glEnableVertexAttribArray_origin)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glEnableVertexAttribArray_origin(opengl_context, index);
    }
    break;

    case FUNID_glReadBuffer_special:

    {

        GLenum src;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glReadBuffer_special)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        src = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glReadBuffer_special(opengl_context, src);
    }
    break;

    case FUNID_glVertexAttribDivisor_origin:
    {
        GLuint index;
        GLuint divisor;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribDivisor_origin ||
            !glv3_get_uint_uint_params(&all_para[0], &index, &divisor)) {
            break;
        }

        d_glVertexAttribDivisor_origin(opengl_context, index, divisor);
    }
    break;

    case FUNID_glShaderSource_special:

    {

        GLuint shader;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glShaderSource_special)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        size_t temp_loc = 0;
        shader = *(GLuint *)(temp + temp_loc);
        temp_loc += sizeof(shader);
        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += sizeof(count);

        /*
         * The custom shader translator scans and rewrites source strings as
         * C strings. Validate the packed length table and every source range,
         * then copy into writable, NUL-terminated storage before dispatch.
         * A zero-count list is rejected because the translator uses string[0].
         */
        size_t encoded_bytes = 0;
        size_t storage_bytes = 0;
        if (count <= 0 ||
            !express_gpu_gl_length_prefixed_string_array_sizes(
                temp + temp_loc, temp_len - temp_loc, (int32_t)count,
                &encoded_bytes, &storage_bytes)) {
            break;
        }

        int32_t *length_copy = g_try_malloc_n((gsize)count, sizeof(*length_copy));
        const GLchar **string = g_try_malloc_n((gsize)count, sizeof(*string));
        char *string_storage = g_try_malloc(storage_bytes);
        if (length_copy == NULL || string == NULL || string_storage == NULL) {
            g_free(length_copy);
            g_free(string);
            g_free(string_storage);
            break;
        }

        if (!express_gpu_gl_copy_length_prefixed_string_array(
                temp + temp_loc, temp_len - temp_loc, (int32_t)count,
                length_copy, (size_t)count, (const char **)string,
                (size_t)count, string_storage, storage_bytes, &encoded_bytes)) {
            g_free(length_copy);
            g_free(string);
            g_free(string_storage);
            break;
        }

        d_glShaderSource_special(
            opengl_context,
            (GLuint)get_host_shader_id(opengl_context, (unsigned int)shader),
            count, (GLint *)length_copy, string);
        g_free(length_copy);
        g_free(string);
        g_free(string_storage);
    }
    break;

    case FUNID_glVertexAttribIPointer_with_bound:
    {
        GLuint index;
        GLint size;
        GLenum type;
        GLsizei stride;
        GLintptr pointer;
        const size_t header_bytes = 4 * sizeof(uint32_t) + sizeof(int64_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t index_value = 0;
        int32_t size_value = 0;
        uint32_t type_value = 0;
        int32_t stride_value = 0;
        int64_t pointer_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribIPointer_with_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_ipointer_bound_header_decode(
                payload, all_para[0].data_len, &index_value, &size_value,
                &type_value, &stride_value, &pointer_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        index = (GLuint)index_value;
        size = (GLint)size_value;
        type = (GLenum)type_value;
        stride = (GLsizei)stride_value;
        pointer = (GLintptr)pointer_value;

        d_glVertexAttribIPointer_with_bound(opengl_context, index, size,
            type, stride, pointer);
    }
    break;

    case FUNID_glVertexAttribIPointer_offset:
    {
        GLuint index;
        GLint size;
        GLenum type;
        GLsizei stride;
        GLuint index_father;
        GLintptr offset;
        const size_t header_bytes = 5 * sizeof(uint32_t) + sizeof(int64_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t index_value = 0;
        int32_t size_value = 0;
        uint32_t type_value = 0;
        int32_t stride_value = 0;
        uint32_t index_father_value = 0;
        int64_t offset_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribIPointer_offset) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_ipointer_offset_header_decode(
                payload, all_para[0].data_len, &index_value, &size_value,
                &type_value, &stride_value, &index_father_value,
                &offset_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        index = (GLuint)index_value;
        size = (GLint)size_value;
        type = (GLenum)type_value;
        stride = (GLsizei)stride_value;
        index_father = (GLuint)index_father_value;
        offset = (GLintptr)offset_value;

        d_glVertexAttribIPointer_offset(opengl_context, index, size, type,
            stride, index_father, offset);
    }
    break;

    case FUNID_glBindVertexArray_special:
    {
        GLuint array;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindVertexArray_special ||
            !glv3_get_uint_param(&all_para[0], &array)) {
            break;
        }

        express_printf("context %llx bind vertexArray guest %u host %u\n", opengl_context, array, (GLuint)get_host_array_id(opengl_context, (unsigned int)array));
        d_glBindVertexArray_special(opengl_context, array);
    }
    break;

    case FUNID_glBindBuffer_origin:
    {
        GLenum target;
        GLuint buffer;
        GLuint target_value;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindBuffer_origin ||
            !glv3_get_uint_uint_params(&all_para[0], &target_value, &buffer)) {
            break;
        }

        target = (GLenum)target_value;
        express_printf("glbindbuffer target %x %d\n", target, buffer);
        d_glBindBuffer_special(opengl_context, target, buffer);
    }
    break;

    case FUNID_glBeginTransformFeedback:
    {
        GLenum primitiveMode;
        GLuint primitive_mode_value;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBeginTransformFeedback ||
            !glv3_get_uint_param(&all_para[0], &primitive_mode_value)) {
            break;
        }

        primitiveMode = (GLenum)primitive_mode_value;
        glBeginTransformFeedback(primitiveMode);
    }
    break;

    case FUNID_glEndTransformFeedback:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glEndTransformFeedback)
        {
            break;
        }

        glEndTransformFeedback();
    }
    break;

    case FUNID_glPauseTransformFeedback:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glPauseTransformFeedback)
        {
            break;
        }

        glPauseTransformFeedback();
    }
    break;

    case FUNID_glResumeTransformFeedback:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glResumeTransformFeedback)
        {
            break;
        }

        glResumeTransformFeedback();
    }
    break;

    case FUNID_glBindBufferRange:
    {
        GLenum target;
        GLuint index;
        GLuint buffer;
        GLintptr offset;
        GLsizeiptr size;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        int64_t offset_value;
        int64_t size_value;
        int64_t end_value;

        if (para_num < PARA_NUM_MIN_glBindBufferRange ||
            !glv3_get_bind_buffer_range_params(&all_para[0], &target, &index,
                                               &buffer, &offset, &size)) {
            break;
        }

        offset_value = (int64_t)offset;
        size_value = (int64_t)size;
        if (size_value > 0 && offset_value > INT64_MAX - size_value) {
            end_value = INT64_MAX;
        } else if (size_value < 0 && offset_value < INT64_MIN - size_value) {
            end_value = INT64_MIN;
        } else {
            end_value = offset_value + size_value;
        }

        express_printf("mapbufferrange glbindbufferRange target %x index %d buffer %d offset %lld size %lld end %lld\n",
            target, index,
            (GLuint)get_host_buffer_id(opengl_context, (unsigned int)buffer),
            (long long)offset_value, (long long)size_value,
            (long long)end_value);
        d_glBindBufferRange_special(opengl_context, target, index, buffer,
                                    offset, size);
    }
    break;

    case FUNID_glBindBufferBase:
    {
        GLenum target;
        GLuint index;
        GLuint buffer;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindBufferBase ||
            !glv3_get_three_uint_params(&all_para[0], &target, &index,
                &buffer)) {
            break;
        }

        d_glBindBufferBase_special(opengl_context, target, index, buffer);
    }
    break;

    case FUNID_glBindTexture:

    {

        GLenum target;
        GLuint texture;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBindTexture)
        {
            break;
        }

        if (!glv3_get_bind_texture_params(&all_para[0], &target, &texture))
        {
            break;
        }

        d_glBindTexture_special(opengl_context, target, texture);
    }
    break;

    case FUNID_glBindRenderbuffer:

    {

        GLenum target;
        GLuint renderbuffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBindRenderbuffer)
        {
            break;
        }

        if (!glv3_get_bind_renderbuffer_params(&all_para[0], &target,
                &renderbuffer)) {
            break;
        }

        glBindRenderbuffer(target, (GLuint)get_host_renderbuffer_id(
            opengl_context, (unsigned int)renderbuffer));
    }
    break;

    case FUNID_glBindSampler:
    {
        GLuint unit;
        GLuint sampler;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindSampler ||
            !glv3_get_bind_sampler_params(&all_para[0], &unit, &sampler)) {
            break;
        }

        glBindSampler(unit, (GLuint)get_host_sampler_id(opengl_context,
            (unsigned int)sampler));
    }
    break;

    case FUNID_glBindFramebuffer:
    {
        GLenum target;
        GLuint framebuffer;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindFramebuffer ||
            !glv3_get_bind_framebuffer_params(&all_para[0], &target,
                &framebuffer)) {
            break;
        }

        d_glBindFramebuffer_special(opengl_context, target,
            (GLuint)get_host_framebuffer_id(opengl_context,
                (unsigned int)framebuffer));
    }
    break;

    case FUNID_glBindProgramPipeline:
    {
        GLuint pipeline;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindProgramPipeline ||
            !glv3_get_uint_param(&all_para[0], &pipeline)) {
            break;
        }

        glBindProgramPipeline((GLuint)get_host_pipeline_id(opengl_context,
            (unsigned int)pipeline));
    }
    break;

    case FUNID_glBindTransformFeedback:
    {
        GLenum target;
        GLuint feedback_id;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindTransformFeedback ||
            !glv3_get_enum_index_params(&all_para[0], &target, &feedback_id)) {
            break;
        }

        glBindTransformFeedback(target, (GLuint)get_host_feedback_id(
            opengl_context, (unsigned int)feedback_id));
    }
    break;

    case FUNID_glBindEGLImage:
    {
        GLenum target = 0;
        uint64_t image = 0;
        GLuint texture = 0;
        GLuint share_texture = 0;
        EGLContext share_ctx = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindEGLImage ||
            !glv3_get_bind_egl_image_params(&all_para[0], &target, &image,
                &texture, &share_texture, &share_ctx)) {
            break;
        }

        d_glBindEGLImage(r_context, target, image, texture,
            share_texture, share_ctx);
    }
    break;

    case FUNID_glActiveTexture:

    {

        GLenum texture;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glActiveTexture)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        texture = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glActiveTexture_special(opengl_context, texture);
    }
    break;

    case FUNID_glAttachShader:

    {

        GLuint program;
        GLuint shader;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glAttachShader)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        shader = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glAttachShader((GLuint)get_host_program_id(opengl_context, (unsigned int)program), (GLuint)get_host_shader_id(opengl_context, (unsigned int)shader));
    }
    break;

    case FUNID_glBlendColor:

    {

        GLfloat red;
        GLfloat green;
        GLfloat blue;
        GLfloat alpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlendColor)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        red = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        green = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        blue = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        alpha = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlendColor(red, green, blue, alpha);
    }
    break;

    case FUNID_glBlendEquation:

    {

        GLenum mode;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlendEquation)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        mode = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlendEquation(mode);
    }
    break;

    case FUNID_glBlendEquationSeparate:

    {

        GLenum modeRGB;
        GLenum modeAlpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlendEquationSeparate)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        modeRGB = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        modeAlpha = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlendEquationSeparate(modeRGB, modeAlpha);
    }
    break;

    case FUNID_glBlendFunc:

    {

        GLenum sfactor;
        GLenum dfactor;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlendFunc)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        sfactor = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        dfactor = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlendFunc(sfactor, dfactor);
    }
    break;

    case FUNID_glBlendFuncSeparate:

    {

        GLenum sfactorRGB;
        GLenum dfactorRGB;
        GLenum sfactorAlpha;
        GLenum dfactorAlpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlendFuncSeparate)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        sfactorRGB = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        dfactorRGB = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        sfactorAlpha = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        dfactorAlpha = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlendFuncSeparate(sfactorRGB, dfactorRGB, sfactorAlpha, dfactorAlpha);
    }
    break;

    case FUNID_glClear:

    {

        GLbitfield mask;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClear)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        mask = *(GLbitfield *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glClear(mask);
    }
    break;

    case FUNID_glClearColor:

    {

        GLfloat red;
        GLfloat green;
        GLfloat blue;
        GLfloat alpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClearColor)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        red = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        green = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        blue = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        alpha = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glClearColor(red, green, blue, alpha);
    }
    break;

    case FUNID_glClearDepthf:

    {

        GLfloat d;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClearDepthf)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        d = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glClearDepthf(d);
    }
    break;

    case FUNID_glClearStencil:

    {

        GLint s;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClearStencil)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        s = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glClearStencil(s);
    }
    break;

    case FUNID_glColorMask:

    {

        GLboolean red;
        GLboolean green;
        GLboolean blue;
        GLboolean alpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glColorMask)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        red = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        green = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        blue = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        alpha = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glColorMask(red, green, blue, alpha);
    }
    break;

    case FUNID_glCompileShader:

    {

        GLuint shader;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCompileShader)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        shader = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glCompileShader_special(opengl_context, shader);
    }
    break;

    case FUNID_glCullFace:

    {

        GLenum mode;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCullFace)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        mode = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glCullFace(mode);
    }
    break;

    case FUNID_glDepthFunc:

    {

        GLenum func;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDepthFunc)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        func = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glDepthFunc(func);
    }
    break;

    case FUNID_glDepthMask:

    {

        GLboolean flag;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDepthMask)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        flag = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glDepthMask(flag);
    }
    break;

    case FUNID_glDepthRangef:

    {

        GLfloat n;
        GLfloat f;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDepthRangef)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        n = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        f = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glDepthRangef(n, f);
    }
    break;

    case FUNID_glDetachShader:

    {

        GLuint program;
        GLuint shader;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDetachShader)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        shader = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glDetachShader((GLuint)get_host_program_id(opengl_context, (unsigned int)program), (GLuint)get_host_shader_id(opengl_context, (unsigned int)shader));
    }
    break;

    case FUNID_glDisable:

    {

        GLenum cap;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glDisable)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        cap = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }
        if (cap == GL_SCISSOR_TEST && opengl_context != NULL)
        {
            opengl_context->enable_scissor = 0;
        }
        glDisable(cap);
    }
    break;

    case FUNID_glEnable:

    {

        GLenum cap;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glEnable)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        cap = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        if (cap == GL_SCISSOR_TEST && opengl_context != NULL)
        {
            opengl_context->enable_scissor = 1;
        }

        glEnable(cap);
    }
    break;

    case FUNID_glFramebufferRenderbuffer:

    {

        GLenum target;
        GLenum attachment;
        GLenum renderbuffertarget;
        GLuint renderbuffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glFramebufferRenderbuffer)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        attachment = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        renderbuffertarget = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        renderbuffer = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glFramebufferRenderbuffer(target, attachment, renderbuffertarget, (GLuint)get_host_renderbuffer_id(opengl_context, (unsigned int)renderbuffer));
    }
    break;

    case FUNID_glFramebufferTexture2D:

    {

        GLenum target;
        GLenum attachment;
        GLenum textarget;
        GLuint texture;
        GLint level;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glFramebufferTexture2D)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        attachment = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        textarget = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        texture = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_glFramebufferTexture2D_special(opengl_context, target, attachment, textarget, texture, level);
    }
    break;

    case FUNID_glFrontFace:

    {

        GLenum mode;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glFrontFace)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        mode = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glFrontFace(mode);
    }
    break;

    case FUNID_glGenerateMipmap:

    {

        GLenum target;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glGenerateMipmap)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        if (DSA_enable == 1)
        {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glGenerateTextureMipmap(bind_texture);
        }
        else
        {
            glGenerateMipmap(target);
        }
    }
    break;

    case FUNID_glHint:

    {

        GLenum target;
        GLenum mode;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glHint)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        mode = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glHint(target, mode);
    }
    break;

    case FUNID_glLineWidth:

    {

        GLfloat width;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glLineWidth)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        width = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glLineWidth(width);
    }
    break;

    case FUNID_glPolygonOffset:

    {

        GLfloat factor;
        GLfloat units;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glPolygonOffset)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        factor = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        units = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glPolygonOffset(factor, units);
    }
    break;

    case FUNID_glReleaseShaderCompiler:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glReleaseShaderCompiler)
        {
            break;
        }

        glReleaseShaderCompiler();
    }
    break;

    case FUNID_glRenderbufferStorage:

    {

        GLenum target;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glRenderbufferStorage)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glRenderbufferStorage(target, internalformat, width, height);
    }
    break;

    case FUNID_glSampleCoverage:

    {

        GLfloat value;
        GLboolean invert;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glSampleCoverage)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        value = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        invert = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glSampleCoverage(value, invert);
    }
    break;

    case FUNID_glScissor:

    {

        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glScissor)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glScissor(x, y, width, height);
    }
    break;

    case FUNID_glStencilFunc:

    {

        GLenum func;
        GLint ref;
        GLuint mask;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glStencilFunc)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        func = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        ref = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        mask = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glStencilFunc(func, ref, mask);
    }
    break;

    case FUNID_glStencilFuncSeparate:

    {

        GLenum face;
        GLenum func;
        GLint ref;
        GLuint mask;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glStencilFuncSeparate)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        face = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        func = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        ref = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        mask = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glStencilFuncSeparate(face, func, ref, mask);
    }
    break;

    case FUNID_glStencilMask:

    {

        GLuint mask;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glStencilMask)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        mask = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glStencilMask(mask);
    }
    break;

    case FUNID_glStencilMaskSeparate:

    {

        GLenum face;
        GLuint mask;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glStencilMaskSeparate)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        face = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        mask = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glStencilMaskSeparate(face, mask);
    }
    break;

    case FUNID_glStencilOp:

    {

        GLenum fail;
        GLenum zfail;
        GLenum zpass;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glStencilOp)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        fail = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        zfail = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        zpass = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glStencilOp(fail, zfail, zpass);
    }
    break;

    case FUNID_glStencilOpSeparate:

    {

        GLenum face;
        GLenum sfail;
        GLenum dpfail;
        GLenum dppass;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glStencilOpSeparate)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        face = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        sfail = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        dpfail = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        dppass = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glStencilOpSeparate(face, sfail, dpfail, dppass);
    }
    break;

    case FUNID_glTexParameterf:
    {
        GLenum target;
        GLenum pname;
        GLfloat param;
        size_t value_count;
        size_t values_offset;
        int payload_allocated = 0;
        unsigned char *payload;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexParameterf) break;
        payload = glv3_get_enum_enum_vector_payload(
            &all_para[0], sizeof(param), 1, &target, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) break;
        if (value_count != 1) {
            if (payload_allocated) g_free(payload);
            break;
        }
        memcpy(&param, payload + values_offset, sizeof(param));
        if (payload_allocated) g_free(payload);

        if (DSA_enable != 0) {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glTextureParameterf(bind_texture, pname, param);
        } else {
            if (target == GL_TEXTURE_EXTERNAL_OES) {
                Texture_Binding_Status *texture_status =
                    &(opengl_context->texture_binding_status);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->current_texture_external);
                glTexParameterf(GL_TEXTURE_2D, pname, param);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->host_current_texture_2D[0]);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(
                        texture_status->host_current_active_texture + GL_TEXTURE0);
            } else {
                glTexParameterf(target, pname, param);
            }
        }
    }
    break;

    case FUNID_glTexParameteri:
    {
        GLenum target;
        GLenum pname;
        GLint param;
        size_t value_count;
        size_t values_offset;
        int payload_allocated = 0;
        unsigned char *payload;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexParameteri) break;
        payload = glv3_get_enum_enum_vector_payload(
            &all_para[0], sizeof(param), 1, &target, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) break;
        if (value_count != 1) {
            if (payload_allocated) g_free(payload);
            break;
        }
        memcpy(&param, payload + values_offset, sizeof(param));
        if (payload_allocated) g_free(payload);

        if (DSA_enable != 0) {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glTextureParameteri(bind_texture, pname, param);
        } else {
            if (target == GL_TEXTURE_EXTERNAL_OES) {
                Texture_Binding_Status *texture_status =
                    &(opengl_context->texture_binding_status);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->current_texture_external);
                glTexParameteri(GL_TEXTURE_2D, pname, param);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->host_current_texture_2D[0]);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(
                        texture_status->host_current_active_texture + GL_TEXTURE0);
            } else {
                glTexParameteri(target, pname, param);
            }
        }
    }
    break;

    case FUNID_glUniform1f:

    {

        GLint location;
        GLfloat v0;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform1f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform1f(location, v0);
    }
    break;

    case FUNID_glUniform1i:

    {

        GLint location;
        GLint v0;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform1i)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform1i(location, v0);
    }
    break;

    case FUNID_glUniform2f:

    {

        GLint location;
        GLfloat v0;
        GLfloat v1;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform2f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform2f(location, v0, v1);
    }
    break;

    case FUNID_glUniform2i:

    {

        GLint location;
        GLint v0;
        GLint v1;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform2i)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform2i(location, v0, v1);
    }
    break;

    case FUNID_glUniform3f:

    {

        GLint location;
        GLfloat v0;
        GLfloat v1;
        GLfloat v2;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform3f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        v2 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform3f(location, v0, v1, v2);
    }
    break;

    case FUNID_glUniform3i:

    {

        GLint location;
        GLint v0;
        GLint v1;
        GLint v2;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform3i)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v2 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform3i(location, v0, v1, v2);
    }
    break;

    case FUNID_glUniform4f:

    {

        GLint location;
        GLfloat v0;
        GLfloat v1;
        GLfloat v2;
        GLfloat v3;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform4f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        v2 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        v3 = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform4f(location, v0, v1, v2, v3);
    }
    break;

    case FUNID_glUniform4i:

    {

        GLint location;
        GLint v0;
        GLint v1;
        GLint v2;
        GLint v3;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform4i)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v2 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v3 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform4i(location, v0, v1, v2, v3);
    }
    break;

    case FUNID_glUseProgram:

    {

        GLuint program;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUseProgram)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        express_printf("context %llx use program guest %u host %u\n", opengl_context, program,
                       (GLuint)get_host_program_id(opengl_context, (unsigned int)program));
        d_glUseProgram_special(opengl_context, (GLuint)get_host_program_id(opengl_context, (unsigned int)program));
    }
    break;

    case FUNID_glValidateProgram:

    {

        GLuint program;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glValidateProgram)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glValidateProgram((GLuint)get_host_program_id(opengl_context, (unsigned int)program));
    }
    break;

    case FUNID_glVertexAttrib1f:

    {

        GLuint index;
        GLfloat x;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib1f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib1f(index, x);
    }
    break;

    case FUNID_glVertexAttrib2f:

    {

        GLuint index;
        GLfloat x;
        GLfloat y;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib2f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib2f(index, x, y);
    }
    break;

    case FUNID_glVertexAttrib3f:

    {

        GLuint index;
        GLfloat x;
        GLfloat y;
        GLfloat z;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib3f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        z = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib3f(index, x, y, z);
    }
    break;

    case FUNID_glVertexAttrib4f:

    {

        GLuint index;
        GLfloat x;
        GLfloat y;
        GLfloat z;
        GLfloat w;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib4f)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        z = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        w = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib4f(index, x, y, z, w);
    }
    break;

    case FUNID_glBlitFramebuffer:

    {

        GLint srcX0;
        GLint srcY0;
        GLint srcX1;
        GLint srcY1;
        GLint dstX0;
        GLint dstY0;
        GLint dstX1;
        GLint dstY1;
        GLbitfield mask;
        GLenum filter;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlitFramebuffer)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 40 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        srcX0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        srcY0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        srcX1 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        srcY1 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        dstX0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        dstY0 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        dstX1 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        dstY1 = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        mask = *(GLbitfield *)(temp + temp_loc);
        temp_loc += 4;

        filter = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlitFramebuffer(srcX0, srcY0, srcX1, srcY1, dstX0, dstY0, dstX1, dstY1, mask, filter);
    }
    break;

    case FUNID_glRenderbufferStorageMultisample:

    {

        GLenum target;
        GLsizei samples;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glRenderbufferStorageMultisample)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        samples = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        internalformat = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glRenderbufferStorageMultisample(target, samples, internalformat, width, height);
    }
    break;

    case FUNID_glFramebufferTextureLayer:

    {

        GLenum target;
        GLenum attachment;
        GLuint texture;
        GLint level;
        GLint layer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glFramebufferTextureLayer)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        attachment = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        texture = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        level = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        layer = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glFramebufferTextureLayer(target, attachment, (GLuint)get_host_texture_id(opengl_context, (unsigned int)texture), level, layer);
    }
    break;

    case FUNID_glVertexAttribI4i:

    {

        GLuint index;
        GLint x;
        GLint y;
        GLint z;
        GLint w;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttribI4i)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        z = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        w = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttribI4i(index, x, y, z, w);
    }
    break;

    case FUNID_glVertexAttribI4ui:

    {

        GLuint index;
        GLuint x;
        GLuint y;
        GLuint z;
        GLuint w;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttribI4ui)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        z = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        w = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttribI4ui(index, x, y, z, w);
    }
    break;

    case FUNID_glUniform1ui:

    {

        GLint location;
        GLuint v0;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform1ui)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform1ui(location, v0);
    }
    break;

    case FUNID_glUniform2ui:

    {

        GLint location;
        GLuint v0;
        GLuint v1;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform2ui)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform2ui(location, v0, v1);
    }
    break;

    case FUNID_glUniform3ui:

    {

        GLint location;
        GLuint v0;
        GLuint v1;
        GLuint v2;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform3ui)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        v2 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform3ui(location, v0, v1, v2);
    }
    break;

    case FUNID_glUniform4ui:

    {

        GLint location;
        GLuint v0;
        GLuint v1;
        GLuint v2;
        GLuint v3;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform4ui)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        v0 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        v1 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        v2 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        v3 = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform4ui(location, v0, v1, v2, v3);
    }
    break;

    case FUNID_glClearBufferfi:

    {

        GLenum buffer;
        GLint drawbuffer;
        GLfloat depth;
        GLint stencil;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClearBufferfi)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 16 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        buffer = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        drawbuffer = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        depth = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        stencil = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glClearBufferfi(buffer, drawbuffer, depth, stencil);
    }
    break;

    case FUNID_glCopyBufferSubData:

    {

        GLenum readTarget;
        GLenum writeTarget;
        GLintptr readOffset;
        GLintptr writeOffset;
        GLsizeiptr size;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glCopyBufferSubData)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 32 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        readTarget = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        writeTarget = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        readOffset = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        writeOffset = *(GLintptr *)(temp + temp_loc);
        temp_loc += 8;

        size = *(GLsizeiptr *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_len < temp_loc)
        {
            break;
        }
        if (DSA_enable != 0)
        {
            GLuint bind_buffer1 = get_guest_binding_texture(opengl_context, readTarget);
            GLuint bind_buffer2 = get_guest_binding_texture(opengl_context, writeTarget);
            glCopyNamedBufferSubData(bind_buffer1, bind_buffer2, readOffset, writeOffset, size);
        }
        else
        {
            glCopyBufferSubData(readTarget, writeTarget, readOffset, writeOffset, size);
        }
    }
    break;

    case FUNID_glUniformBlockBinding:

    {

        GLuint program;
        GLuint uniformBlockIndex;
        GLuint uniformBlockBinding;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformBlockBinding)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        uniformBlockIndex = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        uniformBlockBinding = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformBlockBinding((GLuint)get_host_program_id(opengl_context, (unsigned int)program), uniformBlockIndex, uniformBlockBinding);
    }
    break;

    case FUNID_glSamplerParameteri:

    {

        GLuint sampler;
        GLenum pname;
        GLint param;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glSamplerParameteri)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        sampler = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        pname = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        param = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glSamplerParameteri((GLuint)get_host_sampler_id(opengl_context, (unsigned int)sampler), pname, param);
    }
    break;

    case FUNID_glSamplerParameterf:

    {

        GLuint sampler;
        GLenum pname;
        GLfloat param;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glSamplerParameterf)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        sampler = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        pname = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        param = *(GLfloat *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glSamplerParameterf((GLuint)get_host_sampler_id(opengl_context, (unsigned int)sampler), pname, param);
    }
    break;

    case FUNID_glProgramParameteri:

    {

        GLuint program;
        GLenum pname;
        GLint value;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramParameteri)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        pname = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        value = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramParameteri((GLuint)get_host_program_id(opengl_context, (unsigned int)program), pname, value);
    }
    break;

    case FUNID_glAlphaFuncxOES:
    {
        GLuint func_value;
        GLuint ref_bits;
        GLfixed ref;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glAlphaFuncxOES ||
            sizeof(GLenum) != sizeof(func_value) ||
            sizeof(GLfixed) != sizeof(ref_bits) ||
            !glv3_get_uint_uint_params(&all_para[0], &func_value, &ref_bits)) {
            break;
        }

        /* Preserve the signed GLfixed bit pattern without an unaligned read. */
        memcpy(&ref, &ref_bits, sizeof(ref));
        glAlphaFuncxOES((GLenum)func_value, ref);
    }
    break;

    case FUNID_glClearColorxOES:
    {
        GLfixed color[4];
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glClearColorxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], color, 4)) {
            break;
        }

        glClearColorxOES(color[0], color[1], color[2], color[3]);
    }
    break;

    case FUNID_glClearDepthxOES:

    {
        GLfixed depth;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glClearDepthxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], &depth, 1)) {
            break;
        }

        glClearDepthxOES(depth);
    }
    break;

    case FUNID_glColor4xOES:

    {
        GLfixed color[4];
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glColor4xOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], color, 4)) {
            break;
        }

        glColor4xOES(color[0], color[1], color[2], color[3]);
    }
    break;

    case FUNID_glDepthRangexOES:

    {
        GLfixed range[2];
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDepthRangexOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], range, 2)) {
            break;
        }

        glDepthRangexOES(range[0], range[1]);
    }
    break;

    case FUNID_glFogxOES:
    {
        GLuint pname_value;
        GLuint param_bits;
        GLfixed param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glFogxOES ||
            sizeof(GLenum) != sizeof(pname_value) ||
            sizeof(GLfixed) != sizeof(param_bits) ||
            !glv3_get_uint_uint_params(&all_para[0], &pname_value,
                &param_bits)) {
            break;
        }

        /* Preserve the signed GLfixed bit pattern without an unaligned read. */
        memcpy(&param, &param_bits, sizeof(param));
        glFogxOES((GLenum)pname_value, param);
    }
    break;

    case FUNID_glFrustumxOES:
    {
        GLfixed frustum[6];
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glFrustumxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], frustum, 6)) {
            break;
        }

        /* Keep the wire order: left, right, bottom, top, near, far. */
        glFrustumxOES(frustum[0], frustum[1], frustum[2],
            frustum[3], frustum[4], frustum[5]);
    }
    break;

    case FUNID_glLightModelxOES:
    {
        GLuint pname_value;
        GLuint param_bits;
        GLfixed param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glLightModelxOES ||
            sizeof(GLenum) != sizeof(pname_value) ||
            sizeof(GLfixed) != sizeof(param_bits) ||
            !glv3_get_uint_uint_params(&all_para[0], &pname_value,
                &param_bits)) {
            break;
        }

        /* Preserve the signed GLfixed bit pattern without an unaligned read. */
        memcpy(&param, &param_bits, sizeof(param));
        glLightModelxOES((GLenum)pname_value, param);
    }
    break;

    case FUNID_glLightxOES:
    {
        GLenum light;
        GLenum pname;
        GLint param_bits;
        GLfixed param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glLightxOES ||
            sizeof(GLfixed) != sizeof(param_bits) ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &light, &pname,
                &param_bits)) {
            break;
        }

        /* Preserve the signed GLfixed bit pattern without an unaligned read. */
        memcpy(&param, &param_bits, sizeof(param));
        glLightxOES(light, pname, param);
    }
    break;

    case FUNID_glLineWidthxOES:
    {
        GLfixed width;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glLineWidthxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], &width, 1)) {
            break;
        }

        glLineWidthxOES(width);
    }
    break;

    case FUNID_glMaterialxOES:
    {
        GLenum face;
        GLenum pname;
        GLint param_bits;
        GLfixed param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMaterialxOES ||
            sizeof(GLfixed) != sizeof(param_bits) ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &face, &pname,
                &param_bits)) {
            break;
        }

        /* Preserve the signed GLfixed bit pattern without an unaligned read. */
        memcpy(&param, &param_bits, sizeof(param));
        glMaterialxOES(face, pname, param);
    }
    break;

    case FUNID_glMultiTexCoord4xOES:
    {
        GLenum texture;
        GLfixed coords[4] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMultiTexCoord4xOES ||
            !glv3_get_enum_fixed_vector_payload(&all_para[0], &texture,
                coords, 4)) {
            break;
        }

        glMultiTexCoord4xOES(texture, coords[0], coords[1], coords[2],
            coords[3]);
    }
    break;

    case FUNID_glNormal3xOES:
    {
        GLfixed normal[3] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glNormal3xOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], normal, 3)) {
            break;
        }

        glNormal3xOES(normal[0], normal[1], normal[2]);
    }
    break;

    case FUNID_glOrthoxOES:
    {
        GLfixed ortho[6] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glOrthoxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], ortho, 6)) {
            break;
        }

        glOrthoxOES(ortho[0], ortho[1], ortho[2], ortho[3], ortho[4],
            ortho[5]);
    }
    break;

    case FUNID_glPointSizexOES:
    {
        GLfixed size = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glPointSizexOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], &size, 1)) {
            break;
        }

        glPointSizexOES(size);
    }
    break;

    case FUNID_glPolygonOffsetxOES:
    {
        GLfixed polygon_offset[2] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glPolygonOffsetxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], polygon_offset, 2)) {
            break;
        }

        glPolygonOffsetxOES(polygon_offset[0], polygon_offset[1]);
    }
    break;

    case FUNID_glRotatexOES:
    {
        GLfixed rotation[4] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glRotatexOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], rotation, 4)) {
            break;
        }

        glRotatexOES(rotation[0], rotation[1], rotation[2], rotation[3]);
    }
    break;

    case FUNID_glScalexOES:
    {
        GLfixed scale[3] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glScalexOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], scale, 3)) {
            break;
        }

        glScalexOES(scale[0], scale[1], scale[2]);
    }
    break;

    case FUNID_glTexEnvxOES:
    {
        GLenum target;
        GLenum pname;
        GLint param_bits;
        GLfixed param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexEnvxOES ||
            sizeof(GLfixed) != sizeof(param_bits) ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &target, &pname,
                &param_bits)) {
            break;
        }

        /* Preserve the signed GLfixed bit pattern without an unaligned read. */
        memcpy(&param, &param_bits, sizeof(param));
        glTexEnvxOES(target, pname, param);
    }
    break;

    case FUNID_glTranslatexOES:
    {
        GLfixed translation[3] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTranslatexOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], translation, 3)) {
            break;
        }

        glTranslatexOES(translation[0], translation[1], translation[2]);
    }
    break;

    case FUNID_glPointParameterxOES:
    {
        GLenum pname = 0;
        GLfixed fixed_param = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glPointParameterxOES ||
            !glv3_get_enum_fixed_vector_payload(&all_para[0], &pname,
                &fixed_param, 1)) {
            break;
        }

        glPointParameterxOES(pname, fixed_param);
    }
    break;

    case FUNID_glSampleCoveragexOES:
    {
        GLclampx value = 0;
        GLboolean invert = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glSampleCoveragexOES ||
            !glv3_get_fixed_boolean_params(&all_para[0], &value, &invert)) {
            break;
        }

        glSampleCoveragexOES(value, invert);
    }
    break;

    case FUNID_glTexGenxOES:
    {
        GLenum coord;
        GLenum pname;
        GLint param_bits;
        GLfixed param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexGenxOES ||
            sizeof(GLfixed) != sizeof(param_bits) ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &coord, &pname,
                &param_bits)) {
            break;
        }

        memcpy(&param, &param_bits, sizeof(param));
        glTexGenxOES(coord, pname, param);
    }
    break;

    case FUNID_glClearDepthfOES:
    {
        GLclampf depth = 0.0f;
        uint32_t depth_bits = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glClearDepthfOES ||
            sizeof(depth) != sizeof(depth_bits) ||
            !glv3_get_uint_param(&all_para[0], &depth_bits)) {
            break;
        }

        /* Preserve the exact 32-bit GLclampf representation. */
        memcpy(&depth, &depth_bits, sizeof(depth));
        glClearDepthfOES(depth);
    }
    break;

    case FUNID_glDepthRangefOES:
    {
        GLclampf n = 0.0f;
        GLclampf f = 0.0f;
        GLuint n_bits = 0;
        GLuint f_bits = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDepthRangefOES ||
            sizeof(n) != sizeof(n_bits) || sizeof(f) != sizeof(f_bits) ||
            !glv3_get_uint_uint_params(&all_para[0], &n_bits, &f_bits)) {
            break;
        }

        /* Preserve the exact near/far floating-point representations. */
        memcpy(&n, &n_bits, sizeof(n));
        memcpy(&f, &f_bits, sizeof(f));
        glDepthRangefOES(n, f);
    }
    break;

    case FUNID_glFrustumfOES:
    {
        GLfloat values[6] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glFrustumfOES ||
            !glv3_copy_float_vector_payload(&all_para[0], values, 6)) {
            break;
        }

        glFrustumfOES(values[0], values[1], values[2], values[3],
            values[4], values[5]);
    }
    break;

    case FUNID_glOrthofOES:
    {
        GLfloat values[6] = {0};
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glOrthofOES ||
            !glv3_copy_float_vector_payload(&all_para[0], values, 6)) {
            break;
        }

        glOrthofOES(values[0], values[1], values[2], values[3],
            values[4], values[5]);
    }
    break;

    case FUNID_glRenderbufferStorageMultisampleEXT:
    {
        GLenum target;
        GLsizei samples;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glRenderbufferStorageMultisampleEXT ||
            !glv3_get_renderbuffer_storage_multisample_params(&all_para[0],
                &target, &samples, &internalformat, &width, &height)) {
            break;
        }

        glRenderbufferStorageMultisampleEXT(target, samples, internalformat,
            width, height);
    }
    break;

        case FUNID_glUseProgramStages:
    {
        GLuint pipeline = 0;
        GLbitfield stages = 0;
        GLuint program = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glUseProgramStages ||
            !glv3_get_program_stages_params(&all_para[0], &pipeline, &stages,
                &program)) {
            break;
        }

        glUseProgramStages(
            (GLuint)get_host_pipeline_id(opengl_context, (unsigned int)pipeline),
            stages,
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program));
    }
    break;

    case FUNID_glActiveShaderProgram:
    {
        GLuint pipeline = 0;
        GLuint program = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glActiveShaderProgram ||
            !glv3_get_active_shader_program_params(&all_para[0], &pipeline,
                &program)) {
            break;
        }

        glActiveShaderProgram(
            (GLuint)get_host_pipeline_id(opengl_context, (unsigned int)pipeline),
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program));
    }
    break;

    case FUNID_glProgramUniform1i:
    {
        GLuint program = 0;
        GLint location = 0;
        GLint value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform1i ||
            !glv3_get_program_uniform_1i_params(&all_para[0], &program,
                &location, &value)) {
            break;
        }

        glProgramUniform1i(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value);
    }
    break;

    case FUNID_glProgramUniform2i:
    {
        GLuint program = 0;
        GLint location = 0;
        GLint value0 = 0;
        GLint value1 = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform2i ||
            !glv3_get_program_uniform_2i_params(&all_para[0], &program,
                &location, &value0, &value1)) {
            break;
        }

        glProgramUniform2i(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1);
    }
    break;

    case FUNID_glProgramUniform3i:
    {
        GLuint program = 0;
        GLint location = 0;
        GLint value0 = 0;
        GLint value1 = 0;
        GLint value2 = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform3i ||
            !glv3_get_program_uniform_3i_params(&all_para[0], &program,
                &location, &value0, &value1, &value2)) {
            break;
        }

        glProgramUniform3i(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1, value2);
    }
    break;

    case FUNID_glProgramUniform4i:
    {
        GLuint program = 0;
        GLint location = 0;
        GLint value0 = 0;
        GLint value1 = 0;
        GLint value2 = 0;
        GLint value3 = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform4i ||
            !glv3_get_program_uniform_4i_params(&all_para[0], &program,
                &location, &value0, &value1, &value2, &value3)) {
            break;
        }

        glProgramUniform4i(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1, value2, value3);
    }
    break;

    case FUNID_glProgramUniform1ui:
    {
        GLuint program = 0;
        GLint location = 0;
        GLuint value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform1ui ||
            !glv3_get_program_uniform_1ui_params(&all_para[0], &program,
                &location, &value)) {
            break;
        }

        glProgramUniform1ui(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value);
    }
    break;

    case FUNID_glProgramUniform2ui:
    {
        GLuint program = 0;
        GLint location = 0;
        GLuint value0 = 0;
        GLuint value1 = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform2ui ||
            !glv3_get_program_uniform_2ui_params(&all_para[0], &program,
                &location, &value0, &value1)) {
            break;
        }

        glProgramUniform2ui(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1);
    }
    break;

    case FUNID_glProgramUniform3ui:
    {
        GLuint program = 0;
        GLint location = 0;
        GLuint value0 = 0;
        GLuint value1 = 0;
        GLuint value2 = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform3ui ||
            !glv3_get_program_uniform_3ui_params(&all_para[0], &program,
                &location, &value0, &value1, &value2)) {
            break;
        }

        glProgramUniform3ui(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1, value2);
    }
    break;

    case FUNID_glProgramUniform4ui:
    {
        GLuint program = 0;
        GLint location = 0;
        GLuint value0 = 0;
        GLuint value1 = 0;
        GLuint value2 = 0;
        GLuint value3 = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform4ui ||
            !glv3_get_program_uniform_4ui_params(&all_para[0], &program,
                &location, &value0, &value1, &value2, &value3)) {
            break;
        }

        glProgramUniform4ui(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1, value2, value3);
    }
    break;

    case FUNID_glProgramUniform1f:
    {
        GLuint program = 0;
        GLint location = 0;
        GLfloat value = 0.0f;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform1f ||
            !glv3_get_program_uniform_1f_params(&all_para[0], &program,
                &location, &value)) {
            break;
        }

        glProgramUniform1f(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value);
    }
    break;

    case FUNID_glProgramUniform2f:
    {
        GLuint program = 0;
        GLint location = 0;
        GLfloat value0 = 0.0f;
        GLfloat value1 = 0.0f;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform2f ||
            !glv3_get_program_uniform_2f_params(&all_para[0], &program,
                &location, &value0, &value1)) {
            break;
        }

        glProgramUniform2f(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1);
    }
    break;

    case FUNID_glProgramUniform3f:
    {
        GLuint program = 0;
        GLint location = 0;
        GLfloat value0 = 0.0f;
        GLfloat value1 = 0.0f;
        GLfloat value2 = 0.0f;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform3f ||
            !glv3_get_program_uniform_3f_params(&all_para[0], &program,
                &location, &value0, &value1, &value2)) {
            break;
        }

        glProgramUniform3f(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1, value2);
    }
    break;

    case FUNID_glProgramUniform4f:
    {
        GLuint program = 0;
        GLint location = 0;
        GLfloat value0 = 0.0f;
        GLfloat value1 = 0.0f;
        GLfloat value2 = 0.0f;
        GLfloat value3 = 0.0f;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform4f ||
            !glv3_get_program_uniform_4f_params(&all_para[0], &program,
                &location, &value0, &value1, &value2, &value3)) {
            break;
        }

        glProgramUniform4f(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, value0, value1, value2, value3);
    }
    break;

    case FUNID_glTransformFeedbackVaryings:

    {

        GLuint program;
        GLsizei count;
        GLenum bufferMode;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glTransformFeedbackVaryings)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        size_t temp_loc = 0;
        program = *(GLuint *)(temp + temp_loc);
        temp_loc += sizeof(program);
        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += sizeof(count);
        bufferMode = *(GLenum *)(temp + temp_loc);
        temp_loc += sizeof(bufferMode);

        size_t string_bytes = 0;
        const GLchar **varyings = NULL;
        if (!express_gpu_gl_cstring_array_size(
                temp + temp_loc, temp_len - temp_loc, (int32_t)count,
                &string_bytes)) {
            break;
        }
        if (count > 0) {
            varyings = g_try_malloc_n((gsize)count, sizeof(*varyings));
            if (varyings == NULL ||
                !express_gpu_gl_parse_cstring_array(
                    temp + temp_loc, temp_len - temp_loc, (int32_t)count,
                    (const char **)varyings, (size_t)count, &string_bytes)) {
                g_free(varyings);
                break;
            }
        }
        glTransformFeedbackVaryings(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            count, varyings, bufferMode);
        g_free(varyings);
    }
    break;

    case FUNID_glTexParameterfv:
    {
        GLenum target;
        GLenum pname;
        GLfloat *params;
        size_t value_count;
        size_t values_offset;
        int payload_allocated = 0;
        unsigned char *payload;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexParameterfv) break;
        payload = glv3_get_enum_enum_vector_payload(
            &all_para[0], sizeof(*params), 0, &target, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) break;

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }
        memcpy(params, payload + values_offset, value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        if (DSA_enable != 0) {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glTextureParameterfv(bind_texture, pname, params);
        } else {
            if (target == GL_TEXTURE_EXTERNAL_OES) {
                Texture_Binding_Status *texture_status =
                    &(opengl_context->texture_binding_status);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->current_texture_external);
                glTexParameterfv(GL_TEXTURE_2D, pname, params);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->host_current_texture_2D[0]);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(
                        texture_status->host_current_active_texture + GL_TEXTURE0);
            } else {
                glTexParameterfv(target, pname, params);
            }
        }
        g_free(params);
    }
    break;

    case FUNID_glTexParameteriv:
    {
        GLenum target;
        GLenum pname;
        GLint *params;
        size_t value_count;
        size_t values_offset;
        int payload_allocated = 0;
        unsigned char *payload;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexParameteriv) break;
        payload = glv3_get_enum_enum_vector_payload(
            &all_para[0], sizeof(*params), 0, &target, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) break;

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }
        memcpy(params, payload + values_offset, value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        if (DSA_enable != 0) {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glTextureParameteriv(bind_texture, pname, params);
        } else {
            if (target == GL_TEXTURE_EXTERNAL_OES) {
                Texture_Binding_Status *texture_status =
                    &(opengl_context->texture_binding_status);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->current_texture_external);
                glTexParameteriv(GL_TEXTURE_2D, pname, params);
                glBindTexture(GL_TEXTURE_2D,
                    texture_status->host_current_texture_2D[0]);
                if (texture_status->host_current_active_texture != 0)
                    glActiveTexture(
                        texture_status->host_current_active_texture + GL_TEXTURE0);
            } else {
                glTexParameteriv(target, pname, params);
            }
        }
        g_free(params);
    }
    break;

    case FUNID_glUniform1fv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform1fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 1;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform1fv(location, count, value);
    }
    break;

    case FUNID_glUniform1iv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform1iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint) * 1;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform1iv(location, count, value);
    }
    break;

    case FUNID_glUniform2fv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform2fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 2;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform2fv(location, count, value);
    }
    break;

    case FUNID_glUniform2iv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform2iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint) * 2;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform2iv(location, count, value);
    }
    break;

    case FUNID_glUniform3fv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform3fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 3;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform3fv(location, count, value);
    }
    break;

    case FUNID_glUniform3iv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform3iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint) * 3;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform3iv(location, count, value);
    }
    break;

    case FUNID_glUniform4fv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform4fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform4fv(location, count, value);
    }
    break;

    case FUNID_glUniform4iv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform4iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform4iv(location, count, value);
    }
    break;

    case FUNID_glVertexAttrib1fv:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib1fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *v = (const GLfloat *)(temp + temp_loc);
        temp_loc += sizeof(GLfloat) * 1;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib1fv(index, v);
    }
    break;

    case FUNID_glVertexAttrib2fv:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib2fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *v = (const GLfloat *)(temp + temp_loc);
        temp_loc += sizeof(GLfloat) * 2;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib2fv(index, v);
    }
    break;

    case FUNID_glVertexAttrib3fv:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib3fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *v = (const GLfloat *)(temp + temp_loc);
        temp_loc += sizeof(GLfloat) * 3;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib3fv(index, v);
    }
    break;

    case FUNID_glVertexAttrib4fv:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttrib4fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *v = (const GLfloat *)(temp + temp_loc);
        temp_loc += sizeof(GLfloat) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttrib4fv(index, v);
    }
    break;

    case FUNID_glUniformMatrix2fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix2fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix2fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix3fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix3fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 9;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix3fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix4fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix4fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 16;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix4fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix2x3fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix2x3fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 6;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix2x3fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix3x2fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix3x2fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 6;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix3x2fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix2x4fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix2x4fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix2x4fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix4x2fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix4x2fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 8;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix4x2fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix3x4fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix3x4fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 12;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix3x4fv(location, count, transpose, value);
    }
    break;

    case FUNID_glUniformMatrix4x3fv:

    {

        GLint location;
        GLsizei count;
        GLboolean transpose;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniformMatrix4x3fv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        transpose = *(GLboolean *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += count * sizeof(GLfloat) * 12;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniformMatrix4x3fv(location, count, transpose, value);
    }
    break;

    case FUNID_glVertexAttribI4iv:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttribI4iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *v = (const GLint *)(temp + temp_loc);
        temp_loc += sizeof(GLint) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttribI4iv(index, v);
    }
    break;

    case FUNID_glVertexAttribI4uiv:

    {

        GLuint index;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glVertexAttribI4uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        index = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *v = (const GLuint *)(temp + temp_loc);
        temp_loc += sizeof(GLuint) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glVertexAttribI4uiv(index, v);
    }
    break;

    case FUNID_glUniform1uiv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform1uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint) * 1;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform1uiv(location, count, value);
    }
    break;

    case FUNID_glUniform2uiv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform2uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint) * 2;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform2uiv(location, count, value);
    }
    break;

    case FUNID_glUniform3uiv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform3uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint) * 3;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform3uiv(location, count, value);
    }
    break;

    case FUNID_glUniform4uiv:

    {

        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glUniform4uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glUniform4uiv(location, count, value);
    }
    break;

    case FUNID_glClearBufferiv:

    {

        GLenum buffer;
        GLint drawbuffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClearBufferiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        buffer = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        drawbuffer = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += (buffer == GL_COLOR ? 4 * sizeof(GLint) : 1 * sizeof(GLint));

        if (temp_len < temp_loc)
        {
            break;
        }

        glClearBufferiv(buffer, drawbuffer, value);
    }
    break;

    case FUNID_glClearBufferuiv:

    {

        GLenum buffer;
        GLint drawbuffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClearBufferuiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        buffer = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        drawbuffer = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += (buffer == GL_COLOR ? 4 * sizeof(GLuint) : 1 * sizeof(GLuint));

        if (temp_len < temp_loc)
        {
            break;
        }

        glClearBufferuiv(buffer, drawbuffer, value);
    }
    break;

    case FUNID_glClearBufferfv:

    {

        GLenum buffer;
        GLint drawbuffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClearBufferfv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        buffer = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        drawbuffer = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *value = (const GLfloat *)(temp + temp_loc);
        temp_loc += (buffer == GL_COLOR ? 4 * sizeof(GLfloat) : 1 * sizeof(GLfloat));

        if (temp_len < temp_loc)
        {
            break;
        }

        glClearBufferfv(buffer, drawbuffer, value);
    }
    break;

    case FUNID_glSamplerParameteriv:

    {

        GLuint sampler;
        GLenum pname;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glSamplerParameteriv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        sampler = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        pname = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *param = (const GLint *)(temp + temp_loc);
        temp_loc += gl_pname_size(pname) * sizeof(GLint);

        if (temp_len < temp_loc)
        {
            break;
        }

        glSamplerParameteriv((GLuint)get_host_sampler_id(opengl_context, (unsigned int)sampler), pname, param);
    }
    break;

    case FUNID_glSamplerParameterfv:

    {

        GLuint sampler;
        GLenum pname;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glSamplerParameterfv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        sampler = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        pname = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *param = (const GLfloat *)(temp + temp_loc);
        temp_loc += gl_pname_size(pname) * sizeof(GLfloat);

        if (temp_len < temp_loc)
        {
            break;
        }

        glSamplerParameterfv((GLuint)get_host_sampler_id(opengl_context, (unsigned int)sampler), pname, param);
    }
    break;

    case FUNID_glInvalidateFramebuffer:

    {

        GLenum target;
        GLsizei numAttachments;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glInvalidateFramebuffer)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        numAttachments = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        GLenum *attachments = (const GLenum *)(temp + temp_loc);
        temp_loc += numAttachments * sizeof(GLenum);

        if (temp_len < temp_loc)
        {
            break;
        }

        for (int i = 0; i < numAttachments; i++)
        {
            if (attachments[i] == GL_COLOR)
            {
                attachments[i] = GL_COLOR_ATTACHMENT0;
            }
            if (attachments[i] == GL_DEPTH)
            {
                attachments[i] = GL_DEPTH_ATTACHMENT;
            }
            if (attachments[i] == GL_STENCIL)
            {
                attachments[i] = GL_DEPTH_STENCIL_ATTACHMENT;
            }
        }

        glInvalidateFramebuffer(target, numAttachments, attachments);
    }
    break;

    case FUNID_glInvalidateSubFramebuffer:

    {

        GLenum target;
        GLsizei numAttachments;
        GLint x;
        GLint y;
        GLsizei width;
        GLsizei height;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glInvalidateSubFramebuffer)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 24 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        target = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        numAttachments = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        x = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        y = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        width = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        height = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLenum *attachments = (const GLenum *)(temp + temp_loc);
        temp_loc += numAttachments * sizeof(GLenum);

        if (temp_len < temp_loc)
        {
            break;
        }

        glInvalidateSubFramebuffer(target, numAttachments, attachments, x, y, width, height);
    }
    break;

    case FUNID_glClipPlanexOES:
    {
        const size_t value_count = 4;
        const size_t prefix_bytes = sizeof(uint32_t);
        size_t values_offset = 0;
        size_t required_bytes = 0;
        uint32_t plane_value = 0;
        int payload_allocated = 0;
        unsigned char *payload;
        GLfixed *equation;
        GLenum plane;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glClipPlanexOES ||
            sizeof(GLenum) != sizeof(uint32_t) ||
            sizeof(GLfixed) != sizeof(uint32_t) ||
            value_count > (SIZE_MAX - prefix_bytes) / sizeof(GLfixed)) {
            break;
        }

        required_bytes = prefix_bytes + value_count * sizeof(GLfixed);
        if (all_para[0].data_len < required_bytes) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], required_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_enum_vector_payload_layout(payload, required_bytes,
                sizeof(GLfixed), value_count, &plane_value, &values_offset,
                &required_bytes) ||
            values_offset != prefix_bytes ||
            required_bytes != prefix_bytes + value_count * sizeof(GLfixed)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        equation = g_try_malloc(value_count * sizeof(*equation));
        if (equation == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        plane = (GLenum)plane_value;
        memcpy(equation, payload + values_offset,
            value_count * sizeof(*equation));
        if (payload_allocated) g_free(payload);

        glClipPlanexOES(plane, equation);
        g_free(equation);
    }
    break;

    case FUNID_glFogxvOES:
    {
        GLenum pname;
        size_t value_count = 0;
        size_t values_offset = 0;
        int payload_allocated = 0;
        unsigned char *payload;
        GLfixed *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glFogxvOES ||
            sizeof(GLfixed) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_enum_vector_payload(&all_para[0],
            sizeof(GLfixed), &pname, &value_count, &values_offset,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (value_count == 0 || value_count > SIZE_MAX / sizeof(*params)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        memcpy(params, payload + values_offset,
            value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        glFogxvOES(pname, params);
        g_free(params);
    }
    break;

    case FUNID_glLightModelxvOES:
    {
        GLenum pname;
        size_t value_count = 0;
        size_t values_offset = 0;
        int payload_allocated = 0;
        unsigned char *payload;
        GLfixed *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glLightModelxvOES ||
            sizeof(GLfixed) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_enum_vector_payload(&all_para[0],
            sizeof(GLfixed), &pname, &value_count, &values_offset,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (value_count == 0 || value_count > SIZE_MAX / sizeof(*params)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        memcpy(params, payload + values_offset,
            value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        glLightModelxvOES(pname, params);
        g_free(params);
    }
    break;

    case FUNID_glLightxvOES:
    {
        GLenum light;
        GLenum pname;
        size_t value_count = 0;
        size_t values_offset = 0;
        int payload_allocated = 0;
        unsigned char *payload;
        GLfixed *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glLightxvOES ||
            sizeof(GLfixed) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_enum_enum_vector_payload(&all_para[0],
            sizeof(GLfixed), 0, &light, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (value_count == 0 || value_count > SIZE_MAX / sizeof(*params)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        memcpy(params, payload + values_offset,
            value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        glLightxvOES(light, pname, params);
        g_free(params);
    }
    break;

    case FUNID_glLoadMatrixxOES:
    {
        GLfixed matrix[16];
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glLoadMatrixxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], matrix, 16)) {
            break;
        }

        glLoadMatrixxOES(matrix);
    }
    break;

    case FUNID_glMaterialxvOES:
    {
        GLenum face;
        GLenum pname;
        size_t value_count = 0;
        size_t values_offset = 0;
        int payload_allocated = 0;
        unsigned char *payload;
        GLfixed *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMaterialxvOES ||
            sizeof(GLfixed) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_enum_enum_vector_payload(&all_para[0],
            sizeof(GLfixed), 0, &face, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (value_count == 0 || value_count > SIZE_MAX / sizeof(*params)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        memcpy(params, payload + values_offset,
            value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        glMaterialxvOES(face, pname, params);
        g_free(params);
    }
    break;

    case FUNID_glMultMatrixxOES:
    {
        GLfixed matrix[16];
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMultMatrixxOES ||
            !glv3_copy_fixed_vector_payload(&all_para[0], matrix, 16)) {
            break;
        }

        glMultMatrixxOES(matrix);
    }
    break;

    case FUNID_glPointParameterxvOES:
    {
        GLenum pname;
        size_t value_count = 0;
        size_t values_offset = 0;
        int payload_allocated = 0;
        unsigned char *payload;
        GLfixed *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glPointParameterxvOES ||
            sizeof(GLfixed) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_enum_vector_payload(&all_para[0],
            sizeof(GLfixed), &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (value_count == 0 || value_count > SIZE_MAX / sizeof(*params)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        memcpy(params, payload + values_offset,
            value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        glPointParameterxvOES(pname, params);
        g_free(params);
    }
    break;

    case FUNID_glTexEnvxvOES:
    {
        GLenum target;
        GLenum pname;
        size_t value_count = 0;
        size_t values_offset = 0;
        int payload_allocated = 0;
        unsigned char *payload;
        GLfixed *params;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexEnvxvOES ||
            sizeof(GLfixed) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_enum_enum_vector_payload(&all_para[0],
            sizeof(GLfixed), 0, &target, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (value_count == 0 || value_count > SIZE_MAX / sizeof(*params)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        memcpy(params, payload + values_offset,
            value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        glTexEnvxvOES(target, pname, params);
        g_free(params);
    }
    break;

    case FUNID_glClipPlanefOES:

    {

        GLenum plane;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glClipPlanefOES)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 4 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        plane = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        const GLfloat *equation = (const GLfloat *)(temp + temp_loc);
        temp_loc += sizeof(GLfloat) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glClipPlanefOES(plane, equation);
    }
    break;

    case FUNID_glTexGenxvOES:
    {
        GLenum coord;
        GLenum pname;
        uint32_t coord_value;
        uint32_t pname_value;
        size_t value_count = 0;
        size_t decoded_value_count = 0;
        size_t values_offset = 0;
        int header_allocated = 0;
        int payload_allocated = 0;
        unsigned char *header;
        unsigned char *payload;
        GLfixed *params;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexGenxvOES ||
            sizeof(GLfixed) != sizeof(uint32_t)) {
            break;
        }

        header = glv3_get_guest_payload(&all_para[0],
            2 * sizeof(uint32_t), &header_allocated);
        if (header == NULL) {
            break;
        }

        decoded = express_gpu_gl_two_uint_header_decode(header,
            2 * sizeof(uint32_t), &coord_value, &pname_value);
        if (header_allocated) g_free(header);
        if (!decoded ||
            !express_gpu_gl_tex_gen_value_count(pname_value, &value_count)) {
            break;
        }

        payload = glv3_get_enum_enum_vector_payload(&all_para[0],
            sizeof(GLfixed), value_count, &coord, &pname,
            &decoded_value_count, &values_offset, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if ((uint32_t)coord != coord_value ||
            (uint32_t)pname != pname_value ||
            decoded_value_count != value_count ||
            value_count > SIZE_MAX / sizeof(*params)) {
            if (payload_allocated) g_free(payload);
            break;
        }

        params = g_try_malloc(value_count * sizeof(*params));
        if (params == NULL) {
            if (payload_allocated) g_free(payload);
            break;
        }

        memcpy(params, payload + values_offset,
            value_count * sizeof(*params));
        if (payload_allocated) g_free(payload);

        glTexGenxvOES(coord, pname, params);
        g_free(params);
    }
    break;

    case FUNID_glProgramUniform1iv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform1iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint);

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform1iv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform2iv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform2iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint) * 2;

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform2iv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform3iv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform3iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint) * 3;

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform3iv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform4iv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform4iv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLint *value = (const GLint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLint) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform4iv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform1uiv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform1uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint);

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform1uiv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform2uiv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform2uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint) * 2;

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform2uiv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform3uiv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform3uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint) * 3;

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform3uiv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform4uiv:

    {

        GLuint program;
        GLint location;
        GLsizei count;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glProgramUniform4uiv)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        program = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        location = *(GLint *)(temp + temp_loc);
        temp_loc += 4;

        count = *(GLsizei *)(temp + temp_loc);
        temp_loc += 4;

        const GLuint *value = (const GLuint *)(temp + temp_loc);
        temp_loc += count * sizeof(GLuint) * 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glProgramUniform4uiv((GLuint)get_host_program_id(opengl_context, (unsigned int)program), location, count, value);
    }
    break;

    case FUNID_glProgramUniform1fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform1fv ||
            !glv3_get_program_uniform_fv_params(&all_para[0], 1, &program,
                &location, &count, &value)) {
            break;
        }

        glProgramUniform1fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniform2fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform2fv ||
            !glv3_get_program_uniform_fv_params(&all_para[0], 2, &program,
                &location, &count, &value)) {
            break;
        }

        glProgramUniform2fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniform3fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform3fv ||
            !glv3_get_program_uniform_fv_params(&all_para[0], 3, &program,
                &location, &count, &value)) {
            break;
        }

        glProgramUniform3fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniform4fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniform4fv ||
            !glv3_get_program_uniform_fv_params(&all_para[0], 4, &program,
                &location, &count, &value)) {
            break;
        }

        glProgramUniform4fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniformMatrix2fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix2fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 4,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix2fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniformMatrix3fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix3fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 9,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix3fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniformMatrix4fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix4fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 16,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix4fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniformMatrix2x3fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix2x3fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 6,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix2x3fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniformMatrix3x2fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix3x2fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 6,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix3x2fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniformMatrix2x4fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix2x4fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 8,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix2x4fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;
    case FUNID_glProgramUniformMatrix4x2fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix4x2fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 8,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix4x2fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;
    case FUNID_glProgramUniformMatrix3x4fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix3x4fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 12,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix3x4fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;

    case FUNID_glProgramUniformMatrix4x3fv:
    {
        GLuint program = 0;
        GLint location = 0;
        GLsizei count = 0;
        GLboolean transpose = 0;
        GLfloat *value = NULL;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glProgramUniformMatrix4x3fv ||
            !glv3_get_program_uniform_matrix_fv_params(&all_para[0], 12,
                &program, &location, &count, &transpose, &value)) {
            break;
        }

        glProgramUniformMatrix4x3fv(
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            location, count, transpose, value);
        g_free(value);
    }
    break;

    case FUNID_glBindAttribLocation:
    {
        uint32_t program_value = 0;
        uint32_t index_value = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        size_t payload_len = 0;
        const GLchar *name = NULL;
        size_t name_len = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindAttribLocation) {
            break;
        }

        payload_len = all_para[0].data_len;
        if (payload_len < 8) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], payload_len,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_two_uint_header_decode(payload, 8,
                &program_value, &index_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        name_len = payload_len - 8;
        name = (const GLchar *)(payload + 8);
        if (memchr(name, '\0', name_len) == NULL) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        glBindAttribLocation((GLuint)get_host_program_id(opengl_context,
            (unsigned int)program_value), (GLuint)index_value, name);

        if (payload_allocated) {
            g_free(payload);
        }
    }
    break;
    case FUNID_glTexEnvf:
    {
        GLenum target;
        GLenum pname;
        GLint param_bits;
        GLfloat param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexEnvf ||
            sizeof(GLfloat) != sizeof(param_bits) ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &target, &pname,
                &param_bits)) {
            break;
        }

        memcpy(&param, &param_bits, sizeof(param));
        d_glTexEnvf_special(opengl_context, target, pname, param);
    }
    break;

    case FUNID_glTexEnvi:
    {
        GLenum target;
        GLenum pname;
        GLint param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexEnvi ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &target, &pname,
                &param)) {
            break;
        }

        d_glTexEnvi_special(opengl_context, target, pname, param);
    }
    break;

    case FUNID_glTexEnvx:
    {
        GLenum target;
        GLenum pname;
        GLint param_bits;
        GLfixed param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexEnvx ||
            sizeof(GLfixed) != sizeof(param_bits) ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &target, &pname,
                &param_bits)) {
            break;
        }

        memcpy(&param, &param_bits, sizeof(param));
        d_glTexEnvx_special(opengl_context, target, pname, param);
    }
    break;

    case FUNID_glTexParameterx:
    {
        GLenum target;
        GLenum pname;
        GLint param;
        size_t value_count;
        size_t values_offset;
        int payload_allocated = 0;
        unsigned char *payload;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexParameterx) break;
        payload = glv3_get_enum_enum_vector_payload(
            &all_para[0], sizeof(param), 1, &target, &pname, &value_count,
            &values_offset, &payload_allocated);
        if (payload == NULL) break;
        if (value_count != 1) {
            if (payload_allocated) g_free(payload);
            break;
        }
        memcpy(&param, payload + values_offset, sizeof(param));
        if (payload_allocated) g_free(payload);

        d_glTexParameterx_special(opengl_context, target, pname, param);
    }
    break;

    case FUNID_glShadeModel:
    {
        GLenum mode;
        GLuint mode_value;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glShadeModel ||
            !glv3_get_uint_param(&all_para[0], &mode_value)) {
            break;
        }

        mode = (GLenum)mode_value;
        d_glShadeModel_special(opengl_context, mode);
    }
    break;

    case FUNID_glDrawTexiOES:
    {
        GLint x = 0;
        GLint y = 0;
        GLint z = 0;
        GLint width = 0;
        GLint height = 0;
        GLfloat left_x = 0.0f;
        GLfloat right_x = 0.0f;
        GLfloat bottom_y = 0.0f;
        GLfloat top_y = 0.0f;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawTexiOES ||
            !glv3_get_draw_tex_i_params(&all_para[0], &x, &y, &z, &width,
                &height, &left_x, &right_x, &bottom_y, &top_y)) {
            break;
        }

        d_glDrawTexiOES_special(opengl_context, x, y, z, width, height,
            left_x, right_x, bottom_y, top_y);
    }
    break;

    case FUNID_glVertexAttribIPointer_without_bound:
    {
        GLuint index;
        GLint size;
        GLenum type;
        GLsizei stride;
        GLuint offset;
        GLuint length;
        const size_t header_bytes = 6 * sizeof(uint32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t index_value = 0;
        int32_t size_value = 0;
        uint32_t type_value = 0;
        int32_t stride_value = 0;
        uint32_t offset_value = 0;
        uint32_t length_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribIPointer_without_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_ipointer_without_bound_header_decode(
                payload, all_para[0].data_len, &index_value, &size_value,
                &type_value, &stride_value, &offset_value, &length_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        index = (GLuint)index_value;
        size = (GLint)size_value;
        type = (GLenum)type_value;
        stride = (GLsizei)stride_value;
        offset = (GLuint)offset_value;
        length = (GLuint)length_value;

        /* Keep the independent vertex-data payload in its original parameter. */
        d_glVertexAttribIPointer_without_bound(opengl_context, index, size,
            type, stride, offset, length, all_para[1].data);
    }
    break;

    case FUNID_glVertexAttribPointer_without_bound:
    {
        GLuint index;
        GLint size;
        GLenum type;
        GLboolean normalized;
        GLsizei stride;
        GLuint offset;
        GLuint length;
        const size_t header_bytes = 7 * sizeof(uint32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t index_value = 0;
        int32_t size_value = 0;
        uint32_t type_value = 0;
        uint8_t normalized_value = 0;
        int32_t stride_value = 0;
        uint32_t offset_value = 0;
        uint32_t length_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribPointer_without_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_pointer_without_bound_header_decode(
                payload, all_para[0].data_len, &index_value, &size_value,
                &type_value, &normalized_value, &stride_value, &offset_value,
                &length_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        index = (GLuint)index_value;
        size = (GLint)size_value;
        type = (GLenum)type_value;
        normalized = (GLboolean)normalized_value;
        stride = (GLsizei)stride_value;
        offset = (GLuint)offset_value;
        length = (GLuint)length_value;

        /* Keep the independent vertex-data payload in its original parameter. */
        d_glVertexAttribPointer_without_bound(opengl_context, index, size,
            type, normalized, stride, offset, length, all_para[1].data);
    }
    break;


    case FUNID_glDrawElements_without_bound:
    {
        GLenum mode;
        GLsizei count;
        GLenum type;
        const size_t header_bytes = 3 * sizeof(uint32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        int32_t count_value = 0;
        uint32_t type_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawElements_without_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_elements_without_bound_header_decode(
                payload, all_para[0].data_len, &mode_value, &count_value,
                &type_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        count = (GLsizei)count_value;
        type = (GLenum)type_value;
        void *indices = all_para[1].data;

        d_glDrawElements_without_bound(opengl_context, mode, count, type,
            indices);
    }
    break;

    case FUNID_glDrawElementsInstanced_without_bound:
    {
        GLenum mode;
        GLsizei count;
        GLenum type;
        GLsizei instancecount;
        const size_t header_bytes = 3 * sizeof(uint32_t) + sizeof(int32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        int32_t count_value = 0;
        uint32_t type_value = 0;
        int32_t instance_count_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawElementsInstanced_without_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_elements_instanced_without_bound_header_decode(
                payload, all_para[0].data_len, &mode_value, &count_value,
                &type_value, &instance_count_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        count = (GLsizei)count_value;
        type = (GLenum)type_value;
        instancecount = (GLsizei)instance_count_value;
        void *indices = all_para[1].data;

        d_glDrawElementsInstanced_without_bound(opengl_context, mode, count,
            type, indices, instancecount);
    }
    break;

    case FUNID_glDrawRangeElements_without_bound:
    {
        GLenum mode;
        GLuint start;
        GLuint end;
        GLsizei count;
        GLenum type;
        const size_t header_bytes = 4 * sizeof(uint32_t) + sizeof(int32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t mode_value = 0;
        uint32_t start_value = 0;
        uint32_t end_value = 0;
        int32_t count_value = 0;
        uint32_t type_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawRangeElements_without_bound) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_draw_range_elements_without_bound_header_decode(
                payload, all_para[0].data_len, &mode_value, &start_value,
                &end_value, &count_value, &type_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        mode = (GLenum)mode_value;
        start = (GLuint)start_value;
        end = (GLuint)end_value;
        count = (GLsizei)count_value;
        type = (GLenum)type_value;
        void *indices = all_para[1].data;

        d_glDrawRangeElements_without_bound(opengl_context, mode, start, end,
            count, type, indices);
    }
    break;

    case FUNID_glFlushMappedBufferRange_special:
    {
        GLenum target = 0;
        GLintptr offset = 0;
        GLsizeiptr length = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glFlushMappedBufferRange_special ||
            !glv3_get_flush_mapped_buffer_range_params(&all_para[0], &target,
                &offset, &length)) {
            break;
        }

        void *data = all_para[1].data;
        d_glFlushMappedBufferRange_special(opengl_context, target, offset,
            length, data);
    }
    break;

    case FUNID_glBufferData_custom:
    {
        GLenum target = 0;
        GLsizeiptr size = 0;
        GLenum usage = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBufferData_custom ||
            !glv3_get_buffer_data_params(&all_para[0], &target, &size,
                &usage)) {
            break;
        }

        void *data = all_para[1].data;
        d_glBufferData_custom(opengl_context, target, size, data, usage);
    }
    break;

    case FUNID_glBufferSubData_custom:
    {
        GLenum target = 0;
        GLintptr offset = 0;
        GLsizeiptr size = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBufferSubData_custom ||
            !glv3_get_buffer_sub_data_params(&all_para[0], &target, &offset,
                &size)) {
            break;
        }

        void *data = all_para[1].data;
        d_glBufferSubData_custom(opengl_context, target, offset, size, data);
    }
    break;

    case FUNID_glCompressedTexImage2D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLenum internalformat = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLint border = 0;
        GLsizei imageSize = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glCompressedTexImage2D_without_bound ||
            !glv3_get_compressed_tex_image_2d_params(&all_para[0], &target,
                &level, &internalformat, &width, &height, &border,
                &imageSize)) {
            break;
        }

        void *data = all_para[1].data;
        d_glCompressedTexImage2D_without_bound(opengl_context, target, level,
            internalformat, width, height, border, imageSize, data);
    }
    break;

    case FUNID_glCompressedTexSubImage2D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLint xoffset = 0;
        GLint yoffset = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLenum format = 0;
        GLsizei imageSize = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glCompressedTexSubImage2D_without_bound ||
            !glv3_get_compressed_tex_sub_image_2d_params(&all_para[0], &target,
                &level, &xoffset, &yoffset, &width, &height, &format,
                &imageSize)) {
            break;
        }

        void *data = all_para[1].data;
        d_glCompressedTexSubImage2D_without_bound(opengl_context, target, level,
            xoffset, yoffset, width, height, format, imageSize, data);
    }
    break;

    case FUNID_glCompressedTexImage3D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLenum internalformat = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLsizei depth = 0;
        GLint border = 0;
        GLsizei imageSize = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glCompressedTexImage3D_without_bound ||
            !glv3_get_compressed_tex_image_3d_params(&all_para[0], &target,
                &level, &internalformat, &width, &height, &depth, &border,
                &imageSize)) {
            break;
        }

        void *data = all_para[1].data;
        d_glCompressedTexImage3D_without_bound(opengl_context, target, level,
            internalformat, width, height, depth, border, imageSize, data);
    }
    break;

    case FUNID_glCompressedTexSubImage3D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLint xoffset = 0;
        GLint yoffset = 0;
        GLint zoffset = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLsizei depth = 0;
        GLenum format = 0;
        GLsizei imageSize = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glCompressedTexSubImage3D_without_bound ||
            !glv3_get_compressed_tex_sub_image_3d_params(&all_para[0], &target,
                &level, &xoffset, &yoffset, &zoffset, &width, &height,
                &depth, &format, &imageSize)) {
            break;
        }

        void *data = all_para[1].data;
        d_glCompressedTexSubImage3D_without_bound(opengl_context, target, level,
            xoffset, yoffset, zoffset, width, height, depth, format, imageSize,
            data);
    }
    break;

    case FUNID_glTexImage2D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLint internalformat = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLint border = 0;
        GLenum format = 0;
        GLenum type = 0;
        GLint buf_len = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        glv3_trace_texture_dispatch("teximage2d-without-bound-params",
            call, opengl_context, para_num, all_para);
        if (para_num < PARA_NUM_MIN_glTexImage2D_without_bound) {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=teximage2d-without-bound reason=parameter-count returned=%d expected=%d\n",
                   para_num, PARA_NUM_MIN_glTexImage2D_without_bound);
            fflush(stdout);
            break;
        }
        if (!glv3_get_tex_image_2d_params(&all_para[0], &target, &level,
                &internalformat, &width, &height, &border, &format, &type,
                &buf_len)) {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=teximage2d-without-bound reason=header-decode required=%u\n",
                   (unsigned int)EXPRESS_GPU_GL_TEX_IMAGE_2D_PAYLOAD_BYTES);
            fflush(stdout);
            break;
        }
        printf("[FF-TRACE] TEXTURE_DISPATCH_OK function=teximage2d-without-bound target=0x%x size=%dx%d format=0x%x type=0x%x buf_len=%d pixel_guest_len=%zu\n",
               target, width, height, format, type, buf_len,
               all_para[1].data != NULL ? all_para[1].data->all_len : 0);
        fflush(stdout);
        void *pixels = all_para[1].data;
        d_glTexImage2D_without_bound(opengl_context, target, level,
            internalformat, width, height, border, format, type, buf_len,
            pixels);
    }
    break;

    case FUNID_glTexImage3D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLint internalformat = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLsizei depth = 0;
        GLint border = 0;
        GLenum format = 0;
        GLenum type = 0;
        GLint buf_len = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexImage3D_without_bound ||
            !glv3_get_tex_image_3d_params(&all_para[0], &target, &level,
                &internalformat, &width, &height, &depth, &border, &format,
                &type, &buf_len)) {
            break;
        }

        void *pixels = all_para[1].data;
        d_glTexImage3D_without_bound(opengl_context, target, level,
            internalformat, width, height, depth, border, format, type,
            buf_len, pixels);
    }
    break;

    case FUNID_glTexSubImage2D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLint xoffset = 0;
        GLint yoffset = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLenum format = 0;
        GLenum type = 0;
        GLint buf_len = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        glv3_trace_texture_dispatch("texsubimage2d-without-bound-params",
            call, opengl_context, para_num, all_para);

        if (para_num < PARA_NUM_MIN_glTexSubImage2D_without_bound) {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=texsubimage2d-without-bound reason=parameter-count returned=%d expected=%d\n",
                   para_num, PARA_NUM_MIN_glTexSubImage2D_without_bound);
            fflush(stdout);
            break;
        }

        if (!glv3_get_tex_sub_image_2d_params(&all_para[0], &target, &level,
                &xoffset, &yoffset, &width, &height, &format, &type,
                &buf_len)) {
            printf("[FF-TRACE] TEXTURE_DISPATCH_REJECT function=texsubimage2d-without-bound reason=header-decode required=%u\n",
                   (unsigned int)EXPRESS_GPU_GL_TEX_SUB_IMAGE_2D_PAYLOAD_BYTES);
            fflush(stdout);
            break;
        }

        printf("[FF-TRACE] TEXTURE_DISPATCH_OK function=texsubimage2d-without-bound target=0x%x offset=%d,%d size=%dx%d format=0x%x type=0x%x buf_len=%d pixel_guest_len=%zu\n",
               target, xoffset, yoffset, width, height, format, type,
               buf_len, all_para[1].data != NULL ? all_para[1].data->all_len : 0);
        fflush(stdout);
        void *pixels = all_para[1].data;
        d_glTexSubImage2D_without_bound(opengl_context, target, level,
            xoffset, yoffset, width, height, format, type, buf_len, pixels);
    }
    break;

    case FUNID_glTexSubImage3D_without_bound:
    {
        GLenum target = 0;
        GLint level = 0;
        GLint xoffset = 0;
        GLint yoffset = 0;
        GLint zoffset = 0;
        GLsizei width = 0;
        GLsizei height = 0;
        GLsizei depth = 0;
        GLenum format = 0;
        GLenum type = 0;
        GLint buf_len = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexSubImage3D_without_bound ||
            !glv3_get_tex_sub_image_3d_params(&all_para[0], &target, &level,
                &xoffset, &yoffset, &zoffset, &width, &height, &depth,
                &format, &type, &buf_len)) {
            break;
        }

        void *pixels = all_para[1].data;
        d_glTexSubImage3D_without_bound(opengl_context, target, level,
            xoffset, yoffset, zoffset, width, height, depth, format, type,
            buf_len, pixels);
    }
    break;

    case FUNID_glPrintf:
    {
        GLint buf_len = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        Guest_Mem *out_string;

        if (para_num < PARA_NUM_MIN_glPrintf ||
            !glv3_get_printf_params(&all_para[0], &buf_len)) {
            break;
        }

        out_string = all_para[1].data;
        if (out_string == NULL ||
            !express_gpu_gl_printf_output_length_valid(
                (int32_t)buf_len, out_string->all_len)) {
            break;
        }

        d_glPrintf(opengl_context, buf_len, (const GLchar *)out_string);
    }
    break;

    case FUNID_glGraphicBufferData:
    {
        EGLContext ctx = NULL;
        uint64_t g_buffer_id = 0;
        int width = 0;
        int height = 0;
        int buf_len = 0;
        int row_byte_len = 0;
        int stride = 0;
        size_t mapped_bytes = 0;
        size_t source_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGraphicBufferData ||
            !glv3_get_graphic_buffer_data_params(&all_para[0], &ctx,
                &g_buffer_id, &width, &height, &buf_len, &row_byte_len,
                &stride) ||
            !express_gpu_gl_graphic_buffer_data_sizes(width, height, buf_len,
                row_byte_len, stride,
                all_para[1].data != NULL ? all_para[1].data->all_len : 0,
                &mapped_bytes, &source_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], source_bytes)) {
            break;
        }

        d_glGraphicBufferData(r_context, ctx, g_buffer_id, width, height,
            buf_len, row_byte_len, stride, all_para[1].data);
    }
    break;

    case FUNID_glReadGraphicBuffer:
    {
        EGLContext ctx = NULL;
        uint64_t g_buffer_id = 0;
        int width = 0;
        int height = 0;
        int buf_len = 0;
        int row_byte_len = 0;
        int stride = 0;
        size_t mapped_bytes = 0;
        size_t guest_output_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        /*
         * The second parameter is a guest output allocation. guest_read()
         * copies host pixels back into it, so validate its full padded-row
         * destination extent without materializing or reading it on the host.
         */
        if (para_num < PARA_NUM_MIN_glReadGraphicBuffer ||
            !glv3_get_graphic_buffer_data_params(&all_para[0], &ctx,
                &g_buffer_id, &width, &height, &buf_len, &row_byte_len,
                &stride) ||
            !express_gpu_gl_graphic_buffer_data_sizes(width, height, buf_len,
                row_byte_len, stride,
                all_para[1].data != NULL ? all_para[1].data->all_len : 0,
                &mapped_bytes, &guest_output_bytes) ||
            !glv3_guest_payload_capacity(&all_para[1], guest_output_bytes)) {
            break;
        }

        d_glReadGraphicBuffer(r_context, ctx, g_buffer_id, width, height,
            buf_len, row_byte_len, stride, all_para[1].data);
    }
    break;

    case FUNID_glGetStaticValues:
    {
        size_t snapshot_bytes = 0;
        size_t read_bytes = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glGetStaticValues ||
            preload_static_context_value == NULL ||
            !express_gpu_gl_static_values_payload_size(
                sizeof(Static_Context_Values), &snapshot_bytes) ||
            !express_gpu_gl_static_values_copy_size(all_para[0].data_len,
                snapshot_bytes, &read_bytes) ||
            !glv3_guest_payload_capacity(&all_para[0], read_bytes)) {
            break;
        }

        if (all_para[0].data_len != snapshot_bytes) {
            printf("error! static context snapshot length mismatch: host %llu guest %llu\n",
                (unsigned long long)snapshot_bytes,
                (unsigned long long)all_para[0].data_len);
        }

        guest_read(all_para[0].data, preload_static_context_value, 0,
            read_bytes);
    }
    break;

    case FUNID_glGetProgramData:
    {
        GLuint program;
        int buf_len;
        uint32_t program_value = 0;
        int32_t buf_len_value = 0;
        size_t output_bytes;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        int decoded;

        if (para_num < PARA_NUM_MIN_glGetProgramData ||
            sizeof(GLuint) != sizeof(program_value) ||
            sizeof(int) != sizeof(buf_len_value)) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0],
            sizeof(program_value) + sizeof(buf_len_value), &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_gl_program_data_header_decode(payload,
            sizeof(program_value) + sizeof(buf_len_value),
            &program_value, &buf_len_value);
        if (payload_allocated) g_free(payload);
        if (!decoded) {
            break;
        }

        program = (GLuint)program_value;
        buf_len = (int)buf_len_value;
        output_bytes = (size_t)buf_len_value;

        if (output_bytes != all_para[1].data_len ||
            !glv3_guest_payload_capacity(&all_para[1], output_bytes)) {
            printf("error! glGetProgramData output length or guest capacity mismatch\n");
            break;
        }

        d_glGetProgramData(opengl_context,
            (GLuint)get_host_program_id(opengl_context, (unsigned int)program),
            buf_len, all_para[1].data);
    }
    break;

    case FUNID_glSync:
    {

        express_printf("guest sync\n");
    }
    break;

    case FUNID_glBindImageTexture:
    {
        GLuint unit;
        GLuint texture;
        GLint level;
        GLboolean layered;
        GLint layer;
        GLenum access;
        GLenum format;
        uint32_t unit_value = 0;
        uint32_t texture_value = 0;
        int32_t level_value = 0;
        uint8_t layered_value = 0;
        int32_t layer_value = 0;
        uint32_t access_value = 0;
        uint32_t format_value = 0;
        const size_t header_bytes =
            EXPRESS_GPU_GL_BIND_IMAGE_TEXTURE_PAYLOAD_BYTES;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindImageTexture ||
            sizeof(GLuint) != sizeof(uint32_t) ||
            sizeof(GLint) != sizeof(int32_t) ||
            sizeof(GLenum) != sizeof(uint32_t) ||
            sizeof(GLboolean) != sizeof(uint8_t)) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_gl_bind_image_texture_payload_decode(payload,
            header_bytes, &unit_value, &texture_value, &level_value,
            &layered_value, &layer_value, &access_value, &format_value);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        unit = (GLuint)unit_value;
        texture = (GLuint)texture_value;
        level = (GLint)level_value;
        layered = (GLboolean)layered_value;
        layer = (GLint)layer_value;
        access = (GLenum)access_value;
        format = (GLenum)format_value;

        glBindImageTexture(unit,
            (GLuint)get_host_texture_id(opengl_context,
                (unsigned int)texture),
            level, layered, layer, access, format);
    }
    break;

    case FUNID_glBindVertexBuffer:
    {
        GLuint bindingindex;
        GLuint buffer;
        GLintptr offset;
        GLsizei stride;
        uint32_t bindingindex_value = 0;
        uint32_t buffer_value = 0;
        int64_t offset_value = 0;
        int32_t stride_value = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glBindVertexBuffer) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0],
            2 * sizeof(uint32_t) + sizeof(int64_t) + sizeof(int32_t),
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_bind_vertex_buffer_header_decode(payload,
                2 * sizeof(uint32_t) + sizeof(int64_t) + sizeof(int32_t),
                &bindingindex_value, &buffer_value, &offset_value,
                &stride_value)) {
            if (payload_allocated) g_free(payload);
            break;
        }
        if (payload_allocated) g_free(payload);

        bindingindex = (GLuint)bindingindex_value;
        buffer = (GLuint)buffer_value;
        offset = (GLintptr)offset_value;
        stride = (GLsizei)stride_value;

        glBindVertexBuffer(bindingindex,
            (GLuint)get_host_buffer_id(opengl_context, (unsigned int)buffer),
            offset, stride);
    }
    break;

    case FUNID_glVertexAttribFormat:
    {
        GLuint attribindex;
        GLint size;
        GLenum type;
        GLboolean normalized;
        GLuint relativeoffset;
        const size_t header_bytes = 3 * sizeof(uint32_t) +
            sizeof(uint8_t) + sizeof(uint32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t attribindex_value = 0;
        int32_t size_value = 0;
        uint32_t type_value = 0;
        uint8_t normalized_value = 0;
        uint32_t relativeoffset_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribFormat) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_format_header_decode(payload,
                all_para[0].data_len, &attribindex_value, &size_value,
                &type_value, &normalized_value, &relativeoffset_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        attribindex = (GLuint)attribindex_value;
        size = (GLint)size_value;
        type = (GLenum)type_value;
        normalized = (GLboolean)normalized_value;
        relativeoffset = (GLuint)relativeoffset_value;
        glVertexAttribFormat(attribindex, size, type, normalized,
            relativeoffset);
    }
    break;

    case FUNID_glVertexAttribIFormat:
    {
        GLuint attribindex;
        GLint size;
        GLenum type;
        GLuint relativeoffset;
        const size_t header_bytes = 4 * sizeof(uint32_t);
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        uint32_t attribindex_value = 0;
        int32_t size_value = 0;
        uint32_t type_value = 0;
        uint32_t relativeoffset_value = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribIFormat) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        if (!express_gpu_gl_vertex_attrib_iformat_header_decode(payload,
                all_para[0].data_len, &attribindex_value, &size_value,
                &type_value, &relativeoffset_value)) {
            if (payload_allocated) {
                g_free(payload);
            }
            break;
        }

        if (payload_allocated) {
            g_free(payload);
        }

        attribindex = (GLuint)attribindex_value;
        size = (GLint)size_value;
        type = (GLenum)type_value;
        relativeoffset = (GLuint)relativeoffset_value;
        glVertexAttribIFormat(attribindex, size, type, relativeoffset);
    }
    break;

    case FUNID_glVertexAttribBinding:
    {
        GLuint attribindex;
        GLuint bindingindex;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexAttribBinding ||
            !glv3_get_uint_uint_params(&all_para[0], &attribindex,
                                       &bindingindex)) {
            break;
        }

        glVertexAttribBinding(attribindex, bindingindex);
    }
    break;

    case FUNID_glDispatchCompute:
    {
        GLuint num_groups_x;
        GLuint num_groups_y;
        GLuint num_groups_z;
        uint32_t num_groups_x_value = 0;
        uint32_t num_groups_y_value = 0;
        uint32_t num_groups_z_value = 0;
        const size_t header_bytes = EXPRESS_GPU_GL_DISPATCH_COMPUTE_PAYLOAD_BYTES;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDispatchCompute ||
            sizeof(GLuint) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_gl_dispatch_compute_payload_decode(payload,
            header_bytes, &num_groups_x_value, &num_groups_y_value,
            &num_groups_z_value);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        num_groups_x = (GLuint)num_groups_x_value;
        num_groups_y = (GLuint)num_groups_y_value;
        num_groups_z = (GLuint)num_groups_z_value;
        glDispatchCompute(num_groups_x, num_groups_y, num_groups_z);
    }
    break;

    case FUNID_glDispatchComputeIndirect:
    {
        GLintptr indirect;
        int64_t indirect_value = 0;
        const size_t header_bytes =
            EXPRESS_GPU_GL_DISPATCH_COMPUTE_INDIRECT_PAYLOAD_BYTES;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDispatchComputeIndirect ||
            sizeof(GLintptr) != sizeof(int64_t)) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_gl_dispatch_compute_indirect_payload_decode(
            payload, header_bytes, &indirect_value);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        indirect = (GLintptr)indirect_value;
        glDispatchComputeIndirect(indirect);
    }
    break;

    case FUNID_glMemoryBarrier:
    {
        GLuint barriers_value;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMemoryBarrier ||
            sizeof(GLbitfield) != sizeof(uint32_t) ||
            !glv3_get_uint_param(&all_para[0], &barriers_value)) {
            break;
        }

        glMemoryBarrier((GLbitfield)barriers_value);
    }
    break;
    case FUNID_glMemoryBarrierByRegion:
    {
        GLuint barriers_value;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glMemoryBarrierByRegion ||
            sizeof(GLbitfield) != sizeof(uint32_t) ||
            !glv3_get_uint_param(&all_para[0], &barriers_value)) {
            break;
        }

        glMemoryBarrierByRegion((GLbitfield)barriers_value);
    }
    break;

    case FUNID_glFramebufferParameteri:
    {
        GLenum target;
        GLenum pname;
        GLint param;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glFramebufferParameteri ||
            !glv3_get_enum_enum_glint_params(&all_para[0], &target,
                &pname, &param)) {
            break;
        }

        glFramebufferParameteri(target, pname, param);
    }
    break;

    case FUNID_glSampleMaski:
    {
        GLuint maskNumber;
        GLuint mask_value;
        GLbitfield mask;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glSampleMaski ||
            sizeof(GLuint) != sizeof(uint32_t) ||
            sizeof(GLbitfield) != sizeof(uint32_t) ||
            !glv3_get_uint_uint_params(&all_para[0], &maskNumber,
                &mask_value)) {
            break;
        }

        mask = (GLbitfield)mask_value;
        glSampleMaski(maskNumber, mask);
    }
    break;

    case FUNID_glTexStorage2DMultisample:
    {
        GLenum target;
        GLsizei samples;
        GLenum internalformat;
        GLsizei width;
        GLsizei height;
        GLboolean fixedsamplelocations;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexStorage2DMultisample ||
            !glv3_get_tex_storage_2d_multisample_params(&all_para[0],
                &target, &samples, &internalformat, &width, &height,
                &fixedsamplelocations)) {
            break;
        }

        if (DSA_enable != 0)
        {
            GLuint bind_texture = get_guest_binding_texture(opengl_context, target);
            glTextureStorage2DMultisample(bind_texture, samples, internalformat, width, height, fixedsamplelocations);
        }
        else
        {
            glTexStorage2DMultisample(target, samples, internalformat, width, height, fixedsamplelocations);
        }
    }
    break;

    case FUNID_glValidateProgramPipeline:
    {
        GLuint pipeline;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glValidateProgramPipeline ||
            !glv3_get_uint_param(&all_para[0], &pipeline)) {
            break;
        }

        glValidateProgramPipeline((GLuint)get_host_pipeline_id(opengl_context,
            (unsigned int)pipeline));
    }
    break;

    case FUNID_glVertexBindingDivisor:
    {
        GLuint bindingindex;
        GLuint divisor;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glVertexBindingDivisor ||
            !glv3_get_uint_uint_params(&all_para[0], &bindingindex, &divisor)) {
            break;
        }

        d_glVertexBindingDivisor_special(opengl_context, bindingindex, divisor);
    }
    break;

    case FUNID_glDrawArraysIndirect_with_bound:
    {
        GLenum mode;
        GLintptr indirect;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawArraysIndirect_with_bound ||
            !glv3_get_enum_intptr_params(&all_para[0], &mode, &indirect)) {
            break;
        }

        d_glDrawArraysIndirect_with_bound(opengl_context, mode, indirect);
    }
    break;

    case FUNID_glDrawArraysIndirect_without_bound:
    {
        GLenum mode;
        const void *indirect;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawArraysIndirect_without_bound ||
            !glv3_get_draw_arrays_indirect_payload(&all_para[0], &mode,
                &payload, &payload_allocated)) {
            break;
        }

        indirect = payload + sizeof(mode);
        d_glDrawArraysIndirect_without_bound(opengl_context, mode, indirect);
        if (payload_allocated) g_free(payload);
    }
    break;

    case FUNID_glDrawElementsIndirect_with_bound:
    {
        GLenum mode;
        GLenum type;
        GLintptr indirect;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawElementsIndirect_with_bound ||
            !glv3_get_enum_enum_intptr_params(&all_para[0], &mode, &type,
                &indirect)) {
            break;
        }

        d_glDrawElementsIndirect_with_bound(opengl_context, mode, type, indirect);
    }
    break;

    case FUNID_glDrawElementsIndirect_without_bound:
    {
        GLenum mode;
        GLenum type;
        const void *indirect;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDrawElementsIndirect_without_bound ||
            !glv3_get_draw_elements_indirect_payload(&all_para[0], &mode,
                &type, &payload, &payload_allocated)) {
            break;
        }

        indirect = payload + sizeof(mode) + sizeof(type);
        d_glDrawElementsIndirect_without_bound(opengl_context, mode, type,
            indirect);
        if (payload_allocated) g_free(payload);
    }
    break;

    case FUNID_glDiscardFramebufferEXT:
    {
        GLenum target;
        GLsizei numAttachments;
        GLenum *attachments = NULL;
        GLenum negative_count_placeholder = 0;
        int attachments_allocated = 0;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glDiscardFramebufferEXT ||
            !glv3_get_discard_framebuffer_params(&all_para[0], &target,
                &numAttachments, &attachments, &attachments_allocated)) {
            break;
        }

        for (int i = 0; i < numAttachments; i++)
        {
            if (attachments[i] == GL_COLOR)
                attachments[i] = GL_COLOR_ATTACHMENT0;
            if (attachments[i] == GL_DEPTH)
                attachments[i] = GL_DEPTH_ATTACHMENT;
            if (attachments[i] == GL_STENCIL)
                attachments[i] = GL_DEPTH_STENCIL_ATTACHMENT;
        }

        /* Negative counts are passed through for the driver's GL error path. */
        glInvalidateFramebuffer(target, numAttachments,
            numAttachments < 0 ? &negative_count_placeholder : attachments);
        if (attachments_allocated) g_free(attachments);
    }
    break;

    case FUNID_glTexBuffer:
    {
        GLenum target;
        GLenum internalformat;
        GLuint buffer;
        uint32_t target_value = 0;
        uint32_t internalformat_value = 0;
        uint32_t buffer_value = 0;
        const size_t header_bytes = EXPRESS_GPU_GL_TEX_BUFFER_PAYLOAD_BYTES;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexBuffer ||
            sizeof(GLenum) != sizeof(uint32_t) ||
            sizeof(GLuint) != sizeof(uint32_t)) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_gl_tex_buffer_payload_decode(payload,
            header_bytes, &target_value, &internalformat_value,
            &buffer_value);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        target = (GLenum)target_value;
        internalformat = (GLenum)internalformat_value;
        buffer = (GLuint)buffer_value;

        if (DSA_enable != 0)
        {
            GLuint bind_buffer = get_guest_binding_buffer(opengl_context, target);
            glTextureBuffer(bind_buffer, internalformat, (GLuint)get_host_buffer_id(opengl_context, (unsigned int)buffer));
        }
        else
        {
            glTexBuffer(target, internalformat, (GLuint)get_host_buffer_id(opengl_context, (unsigned int)buffer));
        }
    }
    break;

    case FUNID_glTexBufferRange:
    {
        GLenum target;
        GLenum internalformat;
        GLuint buffer;
        GLintptr offset;
        GLsizeiptr size;
        uint32_t target_value = 0;
        uint32_t internalformat_value = 0;
        uint32_t buffer_value = 0;
        int64_t offset_value = 0;
        int64_t size_value = 0;
        const size_t header_bytes =
            EXPRESS_GPU_GL_TEX_BUFFER_RANGE_PAYLOAD_BYTES;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_glTexBufferRange ||
            sizeof(GLenum) != sizeof(uint32_t) ||
            sizeof(GLuint) != sizeof(uint32_t) ||
            sizeof(GLintptr) != sizeof(int64_t) ||
            sizeof(GLsizeiptr) != sizeof(int64_t)) {
            break;
        }

        payload = glv3_get_guest_payload(&all_para[0], header_bytes,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_gl_tex_buffer_range_payload_decode(payload,
            header_bytes, &target_value, &internalformat_value,
            &buffer_value, &offset_value, &size_value);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        target = (GLenum)target_value;
        internalformat = (GLenum)internalformat_value;
        buffer = (GLuint)buffer_value;
        offset = (GLintptr)offset_value;
        size = (GLsizeiptr)size_value;

        if (DSA_enable != 0)
        {
            GLuint bind_buffer = get_guest_binding_buffer(opengl_context, target);
            glTexBufferRange(bind_buffer, internalformat, (GLuint)get_host_buffer_id(opengl_context, (unsigned int)buffer), offset, size);
        }
        else
        {
            glTexBufferRange(target, internalformat, (GLuint)get_host_buffer_id(opengl_context, (unsigned int)buffer), offset, size);
        }
    }
    break;

    case FUNID_glColorMaski:

    {

        GLuint buf;
        GLboolean red;
        GLboolean green;
        GLboolean blue;
        GLboolean alpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glColorMaski)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 8 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        buf = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        red = *(GLboolean *)(temp + temp_loc);
        temp_loc += 1;

        green = *(GLboolean *)(temp + temp_loc);
        temp_loc += 1;

        blue = *(GLboolean *)(temp + temp_loc);
        temp_loc += 1;

        alpha = *(GLboolean *)(temp + temp_loc);
        temp_loc += 1;

        if (temp_len < temp_loc)
        {
            break;
        }

        glColorMaski(buf, red, green, blue, alpha);
    }
    break;

    case FUNID_glBlendFuncSeparatei:

    {

        GLuint buf;
        GLenum srcRGB;
        GLenum dstRGB;
        GLenum srcAlpha;
        GLenum dstAlpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlendFuncSeparatei)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 20 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        buf = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        srcRGB = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        dstRGB = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        srcAlpha = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        dstAlpha = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlendFuncSeparatei(buf, srcRGB, dstRGB, srcAlpha, dstAlpha);
    }
    break;

    case FUNID_glBlendEquationSeparatei:

    {

        GLuint buf;
        GLenum modeRGB;
        GLenum modeAlpha;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_glBlendEquationSeparatei)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 12 * 1)
        {
            break;
        }

        int null_flag = 0;
        temp = get_direct_ptr(all_para[0].data, &null_flag);
        if (temp == NULL)
        {
            if (temp_len != 0 && null_flag == 0)
            {
                temp = g_malloc(temp_len);
                no_ptr_buf = temp;
                guest_write(all_para[0].data, temp, 0, all_para[0].data_len);
            }
            else
            {
                break;
            }
        }

        unsigned int temp_loc = 0;

        buf = *(GLuint *)(temp + temp_loc);
        temp_loc += 4;

        modeRGB = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        modeAlpha = *(GLenum *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        glBlendEquationSeparatei(buf, modeRGB, modeAlpha);
    }
    break;

    default:
    {
        printf("error! invoke call id %llx not exist!\n", call->id);
    }
    break;
    }

    if (no_ptr_buf != NULL)
    {
        g_free(no_ptr_buf);
    }

    call->callback(call, 1);

    return;
}

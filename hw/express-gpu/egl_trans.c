/**
 * @file egl_trans.c
 * @author gaodi (gaodi.sec@qq.com)
 * @brief
 * @version 0.1
 * @date 2020-11-25
 *
 * @copyright Copyright (c) 2020
 *
 */

#include "express-gpu/egl_trans.h"
#include "express-gpu/express_gpu_egl_attributes.h"
#include "express-gpu/express_gpu_egl_queue_buffer_payload.h"
#include "express-gpu/express_gpu_egl_destroy_image_payload.h"
#include "express-gpu/express_gpu_egl_iam_composer_payload.h"
#include "express-gpu/express_gpu_egl_get_display_payload.h"
#include "express-gpu/express_gpu_egl_terminate_payload.h"
#include "express-gpu/express_gpu_egl_destroy_surface_payload.h"
#include "express-gpu/express_gpu_egl_destroy_context_payload.h"
#include "express-gpu/express_gpu_egl_destroy_surface_payload.h"
#include "express-gpu/express_gpu_egl_destroy_sync_payload.h"
#include "express-gpu/express_gpu_egl_wait_sync_payload.h"
#include "express-gpu/express_gpu_egl_client_wait_sync_payload.h"
#include "express-gpu/express_gpu_egl_get_sync_attrib_payload.h"

#include <stdint.h>
#include <string.h>

#include "express-gpu/egl_config.h"
#include "express-gpu/egl_context.h"
#include "express-gpu/egl_draw.h"
#include "express-gpu/egl_surface.h"
#include "express-gpu/egl_sync.h"
#include "express-gpu/test_trans.h"

/*
 * eglCreateSync can arrive through EGL 1.5 (EGLAttrib entries) or the older
 * KHR entry point (EGLint entries). Decode either packed representation into
 * aligned EGLAttrib storage. The backend currently consumes only the list
 * terminator, but retaining the values keeps the call contract explicit.
 */
static EGLAttrib *copy_egl_sync_attrib_list(const unsigned char *data,
                                             size_t available,
                                             size_t *copied_size,
                                             unsigned int *source_width)
{
    size_t offset;
    EGLAttrib *copy;

    if (copied_size == NULL || source_width == NULL || data == NULL)
    {
        return NULL;
    }
    *copied_size = 0;
    *source_width = 0;

    /* A zero-length list is equivalent to an empty EGL_NONE list here. */
    if (available == 0)
    {
        copy = (EGLAttrib *)g_try_malloc(sizeof(EGLAttrib));
        if (copy != NULL)
        {
            copy[0] = (EGLAttrib)EGL_NONE;
            *copied_size = sizeof(EGLAttrib);
        }
        return copy;
    }

    /* First try the EGL 1.5 pointer-width representation. */
    if (available >= sizeof(EGLAttrib))
    {
        for (offset = 0; offset <= available - sizeof(EGLAttrib);
             offset += sizeof(EGLAttrib))
        {
            EGLAttrib value;
            memcpy(&value, data + offset, sizeof(value));
            if (value == (EGLAttrib)EGL_NONE)
            {
                size_t length = offset + sizeof(EGLAttrib);
                copy = (EGLAttrib *)g_try_malloc(length);
                if (copy == NULL)
                {
                    return NULL;
                }
                memcpy(copy, data, length);
                *copied_size = length;
                *source_width = (unsigned int)sizeof(EGLAttrib);
                return copy;
            }
        }
    }

    /* Fall back to the EGLint representation used by KHR entry points. */
    if (available >= sizeof(EGLint))
    {
        size_t count = 0;
        for (offset = 0; offset <= available - sizeof(EGLint);
             offset += sizeof(EGLint))
        {
            EGLint value;
            memcpy(&value, data + offset, sizeof(value));
            count++;
            if (value == (EGLint)EGL_NONE)
            {
                size_t i;
                if (count > SIZE_MAX / sizeof(EGLAttrib))
                {
                    return NULL;
                }
                copy = (EGLAttrib *)g_try_malloc(count * sizeof(EGLAttrib));
                if (copy == NULL)
                {
                    return NULL;
                }
                for (i = 0; i < count; i++)
                {
                    EGLint item;
                    memcpy(&item, data + i * sizeof(EGLint), sizeof(item));
                    copy[i] = (EGLAttrib)item;
                }
                *copied_size = count * sizeof(EGLAttrib);
                *source_width = (unsigned int)sizeof(EGLint);
                return copy;
            }
        }
    }

    return NULL;
}

/*
 * The legacy EGLint lists are stored at the tail of packed guest calls.
 * Validate their byte range before copying them to aligned host storage:
 * the EGL handlers read EGLint entries directly.
 */
static EGLint *copy_bounded_egl_int_attrib_list(
    const unsigned char *data,
    size_t available)
{
    size_t list_size = 0;
    EGLint *copy;

    if (!express_gpu_egl_int_attrib_list_size(
            data, available, (int32_t)EGL_NONE, &list_size)) {
        return NULL;
    }

    copy = (EGLint *)g_try_malloc(list_size);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, data, list_size);
    return copy;
}

/* Validate and materialize only the fixed prefix needed by an EGL call. */
static int egl_guest_payload_capacity(const Call_Para *para,
                                      size_t required_size)
{
    size_t scatter_size = 0;

    if (para == NULL || para->data == NULL ||
        para->data->scatter_data == NULL || para->data->num == 0 ||
        para->data_len < required_size ||
        para->data->all_len < required_size) {
        return 0;
    }

    return direct_express_sg_total(para->data->scatter_data,
        para->data->num, &scatter_size) == DIRECT_EXPRESS_SG_OK &&
        scatter_size >= required_size;
}

static void *egl_get_guest_payload(const Call_Para *para,
                                   size_t required_size, int *allocated)
{
    int direct_flag = 0;
    void *payload;

    if (allocated == NULL) return NULL;
    *allocated = 0;

    if (!egl_guest_payload_capacity(para, required_size)) return NULL;

    payload = get_direct_ptr(para->data, &direct_flag);
    if (payload != NULL) return payload;
    if (direct_flag != 0 || required_size == 0) return NULL;

    payload = g_try_malloc(required_size);
    if (payload == NULL) return NULL;

    if (host_guest_buffer_exchange(para->data->scatter_data,
            para->data->num, (unsigned char *)payload, 0,
            required_size, 1) != DIRECT_EXPRESS_SG_OK) {
        g_free(payload);
        return NULL;
    }

    *allocated = 1;
    return payload;
}

void egl_decode_invoke(Render_Thread_Context *context, Direct_Express_Call *call)
{
    Render_Thread_Context *egl_context = (Render_Thread_Context *)context;

    if (egl_context == NULL)
    {
        call->callback(call, 0);
        return;
    }

    Call_Para all_para[MAX_PARA_NUM];

    unsigned char ret_local_buf[1024 * 4];

    unsigned char *no_ptr_buf = NULL;

    switch (call->id)
    {

    case FUNID_eglMakeCurrent:

    {

        EGLDisplay dpy;
        EGLSurface draw;
        EGLSurface read;
        EGLContext ctx;
        uint64_t gbuffer_id;
        int width;
        int height;
        int hal_format;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglMakeCurrent)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < 52 * 1)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        draw = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        read = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        ctx = *(EGLContext *)(temp + temp_loc);
        temp_loc += 8;

        gbuffer_id = *(uint64_t *)(temp + temp_loc);
        temp_loc += 8;

        width = *(int *)(temp + temp_loc);
        temp_loc += 4;

        height = *(int *)(temp + temp_loc);
        temp_loc += 4;

        hal_format = *(int *)(temp + temp_loc);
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

        EGLBoolean *ret_ptr = (EGLBoolean *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLBoolean);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        EGLBoolean ret = d_eglMakeCurrent(egl_context, dpy, draw, read, ctx, gbuffer_id, width, height, hal_format);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_eglSwapBuffers_sync:

    {

        EGLDisplay dpy;
        EGLSurface surface;
        uint64_t gbuffer_id;
        int width;
        int height;
        int hal_format;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglSwapBuffers_sync)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        gbuffer_id = *(uint64_t *)(temp + temp_loc);
        temp_loc += 8;

        width = *(int *)(temp + temp_loc);
        temp_loc += 4;

        height = *(int *)(temp + temp_loc);
        temp_loc += 4;

        hal_format = *(int *)(temp + temp_loc);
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

        EGLBoolean *ret_ptr = (EGLBoolean *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLBoolean);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        EGLBoolean ret = d_eglSwapBuffers_sync(egl_context, dpy, surface, gbuffer_id, width, height, hal_format);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_eglWaitGL:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglWaitGL)
        {
            break;
        }

        int out_buf_len = all_para[0].data_len;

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

        EGLBoolean *ret_ptr = (EGLBoolean *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLBoolean);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        EGLBoolean ret = d_eglWaitGL(egl_context);
        *ret_ptr = ret;

        guest_read(all_para[0].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_eglWaitNative:

    {

        EGLint engine;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglWaitNative)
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

        engine = *(EGLint *)(temp + temp_loc);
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

        EGLBoolean *ret_ptr = (EGLBoolean *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLBoolean);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        EGLBoolean ret = d_eglWaitNative(egl_context, engine);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_eglWaitClient:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglWaitClient)
        {
            break;
        }

        int out_buf_len = all_para[0].data_len;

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

        EGLBoolean *ret_ptr = (EGLBoolean *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLBoolean);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        EGLBoolean ret = d_eglWaitClient(egl_context);
        *ret_ptr = ret;

        guest_read(all_para[0].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_eglClientWaitSync:
    {
        EGLDisplay dpy;
        EGLSync sync;
        EGLint flags;
        EGLTime timeout;
        EGLint ret;
        uint64_t display_handle = 0;
        uint64_t sync_handle = 0;
        int32_t decoded_flags = 0;
        uint64_t timeout_ns = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglClientWaitSync ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(EGLSync) != sizeof(sync_handle) ||
            sizeof(EGLint) != sizeof(decoded_flags) ||
            sizeof(EGLTime) != sizeof(timeout_ns) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_BYTES,
            &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_client_wait_sync_payload_decode(payload,
            EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_BYTES,
            &display_handle, &sync_handle, &decoded_flags, &timeout_ns);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded ||
            !egl_guest_payload_capacity(&all_para[1], sizeof(EGLint))) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        sync = (EGLSync)(uintptr_t)sync_handle;
        flags = (EGLint)decoded_flags;
        timeout = (EGLTime)timeout_ns;

        ret = d_eglClientWaitSync(egl_context, dpy, sync, flags, timeout);
        guest_read(all_para[1].data, &ret, 0, sizeof(ret));
    }
    break;

    case FUNID_eglGetSyncAttrib:
    {
        EGLDisplay dpy;
        EGLSync sync;
        EGLint attribute;
        EGLAttrib value = 0;
        EGLBoolean ret;
        uint64_t display_handle = 0;
        uint64_t sync_handle = 0;
        int32_t attribute_value = 0;
        uint64_t value_bits = 0;
        uint32_t result_bits = 0;
        unsigned char *payload = NULL;
        unsigned char result_payload[EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_OUTPUT_BYTES];
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglGetSyncAttrib ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(EGLSync) != sizeof(sync_handle) ||
            sizeof(EGLint) != sizeof(attribute_value) ||
            sizeof(EGLAttrib) != sizeof(value_bits) ||
            sizeof(EGLBoolean) != sizeof(result_bits) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_INPUT_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_get_sync_attrib_payload_decode(payload,
            EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_INPUT_BYTES, &display_handle,
            &sync_handle, &attribute_value);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded ||
            !egl_guest_payload_capacity(&all_para[1],
                EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_OUTPUT_BYTES)) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        sync = (EGLSync)(uintptr_t)sync_handle;
        attribute = (EGLint)attribute_value;

        ret = d_eglGetSyncAttrib(egl_context, dpy, sync, attribute, &value);
        memcpy(&value_bits, &value, sizeof(value_bits));
        memcpy(&result_bits, &ret, sizeof(result_bits));
        if (!express_gpu_egl_get_sync_attrib_result_encode(value_bits,
                result_bits, result_payload, sizeof(result_payload))) {
            break;
        }

        guest_read(all_para[1].data, result_payload, 0,
            EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_OUTPUT_BYTES);
    }
    break;

    case FUNID_eglGetEGLConfigParam:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglGetEGLConfigParam)
        {
            break;
        }

        int out_buf_len = all_para[0].data_len;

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

        EGLint *num_configs = (EGLint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLint);

        EGLint *ret_ptr = (EGLint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLint);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        EGLint ret = d_eglGetEGLConfigParam(egl_context, num_configs);
        *ret_ptr = ret;

        guest_read(all_para[0].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_eglGetEGLConfigs:

    {

        EGLint num_attrs;
        EGLint list_len;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglGetEGLConfigs)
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

        num_attrs = *(EGLint *)(temp + temp_loc);
        temp_loc += 4;

        list_len = *(EGLint *)(temp + temp_loc);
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

        EGLint *attr_list = (EGLint *)(ret_buf + out_buf_loc);
        out_buf_loc += list_len * sizeof(EGLint);

        EGLint *ret_ptr = (EGLint *)(ret_buf + out_buf_loc);
        out_buf_loc += sizeof(EGLint);

        if (out_buf_loc > out_buf_len)
        {
            if (out_buf_len > MAX_OUT_BUF_LEN)
            {
                g_free(ret_buf);
            }
            break;
        }

        EGLint ret = d_eglGetEGLConfigs(egl_context, num_attrs, list_len, attr_list);
        *ret_ptr = ret;

        guest_read(all_para[1].data, ret_buf, 0, out_buf_len);

        if (out_buf_len > MAX_OUT_BUF_LEN)
        {
            g_free(ret_buf);
        }
    }
    break;

    case FUNID_eglChooseConfig:

    {

        EGLDisplay dpy;
        EGLint config_size;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglChooseConfig)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        config_size = *(EGLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_loc > temp_len)
        {
            break;
        }

        EGLint *attrib_list = copy_bounded_egl_int_attrib_list(
            temp + temp_loc, temp_len - temp_loc);
        if (attrib_list == NULL)
        {
            break;
        }

        d_eglChooseConfig(egl_context, dpy, attrib_list, NULL, config_size, NULL);
        g_free(attrib_list);
    }
    break;

    case FUNID_eglCreatePbufferSurface:

    {

        EGLDisplay dpy;
        EGLConfig config;
        EGLSurface surface;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglCreatePbufferSurface)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        config = *(EGLConfig *)(temp + temp_loc);
        temp_loc += 8;

        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_loc > temp_len)
        {
            break;
        }

        EGLint *attrib_list = copy_bounded_egl_int_attrib_list(
            temp + temp_loc, temp_len - temp_loc);
        if (attrib_list == NULL)
        {
            break;
        }

        d_eglCreatePbufferSurface(egl_context, dpy, config, attrib_list, surface);
        g_free(attrib_list);
    }
    break;

    case FUNID_eglCreateWindowSurface:

    {

        EGLDisplay dpy;
        EGLConfig config;
        EGLNativeWindowType win;
        EGLSurface surface;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglCreateWindowSurface)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        config = *(EGLConfig *)(temp + temp_loc);
        temp_loc += 8;

        win = *(EGLNativeWindowType *)(temp + temp_loc);
        temp_loc += 8;

        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_loc > temp_len)
        {
            break;
        }

        EGLint *attrib_list = copy_bounded_egl_int_attrib_list(
            temp + temp_loc, temp_len - temp_loc);
        if (attrib_list == NULL)
        {
            break;
        }

        d_eglCreateWindowSurface(egl_context, dpy, config, win, attrib_list, surface);
        g_free(attrib_list);
    }
    break;

    case FUNID_eglCreateContext:

    {

        EGLDisplay dpy;
        EGLConfig config;
        EGLContext share_context;
        EGLContext guest_egl_context;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglCreateContext)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        config = *(EGLConfig *)(temp + temp_loc);
        temp_loc += 8;

        share_context = *(EGLContext *)(temp + temp_loc);
        temp_loc += 8;

        guest_egl_context = *(EGLContext *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_loc > temp_len)
        {
            break;
        }

        EGLint *attrib_list = copy_bounded_egl_int_attrib_list(
            temp + temp_loc, temp_len - temp_loc);
        if (attrib_list == NULL)
        {
            break;
        }

        d_eglCreateContext(egl_context, dpy, config, share_context, attrib_list, guest_egl_context);
        g_free(attrib_list);
    }
    break;

    case FUNID_eglDestroyContext:
    {
        EGLDisplay dpy;
        EGLContext ctx;
        uint64_t display_handle = 0;
        uint64_t context_handle = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglDestroyContext ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(EGLContext) != sizeof(context_handle) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_DESTROY_CONTEXT_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_destroy_context_payload_decode(payload,
            EXPRESS_GPU_EGL_DESTROY_CONTEXT_PAYLOAD_BYTES, &display_handle,
            &context_handle);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        ctx = (EGLContext)(uintptr_t)context_handle;
        d_eglDestroyContext(egl_context, dpy, ctx);
    }
    break;

    case FUNID_eglDestroySurface:
    {
        EGLDisplay dpy;
        EGLSurface surface;
        uint64_t display_handle = 0;
        uint64_t surface_handle = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglDestroySurface ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(EGLSurface) != sizeof(surface_handle) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_DESTROY_SURFACE_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_destroy_surface_payload_decode(payload,
            EXPRESS_GPU_EGL_DESTROY_SURFACE_PAYLOAD_BYTES, &display_handle,
            &surface_handle);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        surface = (EGLSurface)(uintptr_t)surface_handle;
        d_eglDestroySurface(egl_context, dpy, surface);
    }
    break;

    case FUNID_eglTerminate:
    {
        EGLDisplay dpy;
        uint64_t display_handle = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglTerminate ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_terminate_payload_decode(payload,
            EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_BYTES, &display_handle);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        d_eglTerminate(egl_context, dpy);
    }
    break;

    case FUNID_eglIamComposer:
    {
        EGLSurface surface;
        uint64_t surface_handle = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        unsigned int pid = call->process_id;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglIamComposer ||
            sizeof(EGLSurface) != sizeof(surface_handle) ||
            sizeof(uintptr_t) != sizeof(surface_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_iam_composer_payload_decode(payload,
            EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_BYTES, &surface_handle);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        surface = (EGLSurface)(uintptr_t)surface_handle;
        d_eglIamComposer(egl_context, surface, pid);
    }
    break;

    case FUNID_eglGetDisplay:
    {
        EGLNativeDisplayType display_id;
        EGLDisplay guest_display;
        uint64_t native_display_handle = 0;
        uint64_t guest_display_handle = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglGetDisplay ||
            sizeof(EGLNativeDisplayType) != sizeof(native_display_handle) ||
            sizeof(EGLDisplay) != sizeof(guest_display_handle) ||
            sizeof(uintptr_t) != sizeof(native_display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_get_display_payload_decode(payload,
            EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_BYTES,
            &native_display_handle, &guest_display_handle);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        display_id = (EGLNativeDisplayType)(uintptr_t)native_display_handle;
        guest_display = (EGLDisplay)(uintptr_t)guest_display_handle;
        d_eglGetDisplay(egl_context, display_id, guest_display);
    }
    break;

    case FUNID_eglBindTexImage:

    {

        EGLDisplay dpy;
        EGLSurface surface;
        EGLint buffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglBindTexImage)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        buffer = *(EGLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_eglBindTexImage(egl_context, dpy, surface, buffer);
    }
    break;

    case FUNID_eglReleaseTexImage:

    {

        EGLDisplay dpy;
        EGLSurface surface;
        EGLint buffer;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglReleaseTexImage)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        buffer = *(EGLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_eglReleaseTexImage(egl_context, dpy, surface, buffer);
    }
    break;

    case FUNID_eglSurfaceAttrib:

    {

        EGLDisplay dpy;
        EGLSurface surface;
        EGLint attribute;
        EGLint value;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglSurfaceAttrib)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        attribute = *(EGLint *)(temp + temp_loc);
        temp_loc += 4;

        value = *(EGLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_eglSurfaceAttrib(egl_context, dpy, surface, attribute, value);
    }
    break;

    case FUNID_eglSwapInterval:

    {

        EGLDisplay dpy;
        EGLint interval;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglSwapInterval)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        interval = *(EGLint *)(temp + temp_loc);
        temp_loc += 4;

        if (temp_len < temp_loc)
        {
            break;
        }

        d_eglSwapInterval(egl_context, dpy, interval);
    }
    break;

    case FUNID_eglReleaseThread:

    {

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglReleaseThread)
        {
            break;
        }

        d_eglReleaseThread(egl_context);
    }
    break;

    case FUNID_eglCreateSync:
    {
        EGLDisplay dpy;
        EGLenum type;
        EGLSync sync;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        size_t temp_len;
        size_t attrib_list_len = 0;
        unsigned char *temp;
        int payload_allocated = 0;
        unsigned int attrib_source_width = 0;
        EGLAttrib *attrib_list;

        if (para_num < PARA_NUM_MIN_eglCreateSync)
        {
            printf("[FF-TRACE] EGL_CREATE_SYNC_REJECT reason=parameter-count count=%d\n", para_num);
            break;
        }

        temp_len = all_para[0].data_len;
        if (temp_len < 20)
        {
            printf("[FF-TRACE] EGL_CREATE_SYNC_REJECT reason=short-header bytes=%zu\n", temp_len);
            break;
        }

        temp = (unsigned char *)egl_get_guest_payload(
            &all_para[0], temp_len, &payload_allocated);
        if (temp == NULL)
        {
            printf("[FF-TRACE] EGL_CREATE_SYNC_REJECT reason=unreadable-payload bytes=%zu\n", temp_len);
            break;
        }

        /* The packed record places EGLSync at byte offset 12, not aligned. */
        memcpy(&dpy, temp, sizeof(dpy));
        memcpy(&type, temp + 8, sizeof(type));
        memcpy(&sync, temp + 12, sizeof(sync));

        attrib_list = copy_egl_sync_attrib_list(
            temp + 20, temp_len - 20, &attrib_list_len,
            &attrib_source_width);
        if (attrib_list == NULL)
        {
            printf("[FF-TRACE] EGL_CREATE_SYNC_REJECT reason=invalid-attributes bytes=%zu guest=%p type=%x\n",
                temp_len - 20, (void *)(uintptr_t)sync, type);
            if (payload_allocated)
            {
                g_free(temp);
            }
            break;
        }

        printf("[FF-TRACE] EGL_CREATE_SYNC_DISPATCH process=%p thread=%p guest=%p type=%x attr_source_width=%u attr_copy_bytes=%zu\n",
            (void *)egl_context->process_context, (void *)egl_context,
            (void *)(uintptr_t)sync, type, attrib_source_width,
            attrib_list_len);
        fflush(stdout);

        d_eglCreateSync(egl_context, dpy, type, attrib_list, sync);
        g_free(attrib_list);
        if (payload_allocated)
        {
            g_free(temp);
        }
    }
    break;

    case FUNID_eglDestroySync:
    {
        EGLDisplay dpy;
        EGLSync sync;
        uint64_t display_handle = 0;
        uint64_t sync_handle = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglDestroySync ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(EGLSync) != sizeof(sync_handle) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_destroy_sync_payload_decode(payload,
            EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_BYTES, &display_handle,
            &sync_handle);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        sync = (EGLSync)(uintptr_t)sync_handle;
        d_eglDestroySync(egl_context, dpy, sync);
    }
    break;

    case FUNID_eglCreateImage:

    {

        EGLDisplay dpy;
        EGLContext ctx;
        EGLenum target;
        EGLClientBuffer buffer;
        EGLImage image;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglCreateImage)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        ctx = *(EGLContext *)(temp + temp_loc);
        temp_loc += 8;

        target = *(EGLenum *)(temp + temp_loc);
        temp_loc += 4;

        buffer = *(EGLClientBuffer *)(temp + temp_loc);
        temp_loc += 8;

        image = *(EGLImage *)(temp + temp_loc);
        temp_loc += 8;

        if (temp_loc > temp_len)
        {
            break;
        }

        EGLint *attrib_list = copy_bounded_egl_int_attrib_list(
            temp + temp_loc, temp_len - temp_loc);
        if (attrib_list == NULL)
        {
            break;
        }

        d_eglCreateImage(egl_context, dpy, ctx, target, buffer, attrib_list, image);
        g_free(attrib_list);
    }
    break;

    case FUNID_eglDestroyImage:
    {
        EGLDisplay dpy;
        EGLImage image;
        uint64_t display_handle = 0;
        uint64_t image_handle = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglDestroyImage ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(EGLImage) != sizeof(image_handle) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_DESTROY_IMAGE_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_destroy_image_payload_decode(payload,
            EXPRESS_GPU_EGL_DESTROY_IMAGE_PAYLOAD_BYTES, &display_handle,
            &image_handle);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        image = (EGLImage)(uintptr_t)image_handle;
        d_eglDestroyImage(egl_context, dpy, image);
    }
    break;

    case FUNID_eglWaitSync:
    {
        EGLDisplay dpy;
        EGLSync sync;
        EGLint flags;
        uint64_t display_handle = 0;
        uint64_t sync_handle = 0;
        int32_t decoded_flags = 0;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglWaitSync ||
            sizeof(EGLDisplay) != sizeof(display_handle) ||
            sizeof(EGLSync) != sizeof(sync_handle) ||
            sizeof(EGLint) != sizeof(decoded_flags) ||
            sizeof(uintptr_t) != sizeof(display_handle)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_wait_sync_payload_decode(payload,
            EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_BYTES, &display_handle,
            &sync_handle, &decoded_flags);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        dpy = (EGLDisplay)(uintptr_t)display_handle;
        sync = (EGLSync)(uintptr_t)sync_handle;
        flags = (EGLint)decoded_flags;
        d_eglWaitSync(egl_context, dpy, sync, flags);
    }
    break;

    case FUNID_eglQueueBuffer:
    {
        uint64_t gbuffer_id = 0;
        int32_t composer_value = 0;
        int is_composer;
        unsigned char *payload = NULL;
        int payload_allocated = 0;
        int decoded;
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num < PARA_NUM_MIN_eglQueueBuffer ||
            sizeof(is_composer) != sizeof(composer_value)) {
            break;
        }

        payload = egl_get_guest_payload(&all_para[0],
            EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_BYTES, &payload_allocated);
        if (payload == NULL) {
            break;
        }

        decoded = express_gpu_egl_queue_buffer_payload_decode(payload,
            EXPRESS_GPU_EGL_QUEUE_BUFFER_PAYLOAD_BYTES, &gbuffer_id,
            &composer_value);
        if (payload_allocated) {
            g_free(payload);
        }
        if (!decoded) {
            break;
        }

        is_composer = (int)composer_value;
        d_eglQueueBuffer(egl_context, gbuffer_id, is_composer);
    }
    break;

    case FUNID_eglSwapBuffers:

    {

        EGLDisplay dpy;
        EGLSurface surface;
        int64_t invoke_time;
        uint64_t gbuffer_id;
        int width;
        int height;
        int hal_format;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglSwapBuffers)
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

        dpy = *(EGLDisplay *)(temp + temp_loc);
        temp_loc += 8;

        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        invoke_time = *(int64_t *)(temp + temp_loc);
        temp_loc += 8;

        gbuffer_id = *(uint64_t *)(temp + temp_loc);
        temp_loc += 8;

        width = *(int *)(temp + temp_loc);
        temp_loc += 4;

        height = *(int *)(temp + temp_loc);
        temp_loc += 4;

        hal_format = *(int *)(temp + temp_loc);
        temp_loc += 4;

        if (all_para[1].data == NULL || all_para[2].data == NULL ||
            all_para[1].data_len < sizeof(int64_t) ||
            all_para[2].data_len < sizeof(int64_t))
        {
            break;
        }

        d_eglSwapBuffers(egl_context, dpy, surface, invoke_time, gbuffer_id,
                         width, height, hal_format, all_para[1].data, all_para[2].data);
    }
    break;

    case FUNID_eglTP:
    {
        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);

        if (para_num != 1)
        {
            break;
        }

        void *data = all_para[0].data;
        size_t len = all_para[0].data_len;
        test_no_copy(data, len);
        break;
    }

    case FUNID_eglSetGraphicBufferID:

    {

        EGLSurface surface;
        uint64_t gbuffer_id;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglQueueBuffer)
        {
            break;
        }

        size_t temp_len = 0;
        unsigned char *temp = NULL;

        temp_len = all_para[0].data_len;
        if (temp_len < sizeof(uint64_t) + sizeof(EGLSurface))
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
        surface = *(EGLSurface *)(temp + temp_loc);
        temp_loc += 8;

        gbuffer_id = *(uint64_t *)(temp + temp_loc);
        temp_loc += sizeof(uint64_t);

        if (temp_len < temp_loc)
        {
            break;
        }

        d_eglSetGraphicBufferID(egl_context, surface, gbuffer_id);
    }
    break;

    case FUNID_eglGetGBufferType:
    {
        uint64_t gbuffer_id;

        int para_num = get_para_from_call(call, all_para, MAX_PARA_NUM);
        if (para_num < PARA_NUM_MIN_eglGetSyncAttrib)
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

        gbuffer_id = *(uint64_t *)(temp + temp_loc);
        temp_loc += 8;

        int out_buf_len = all_para[1].data_len;
        if (out_buf_len != 4)
        {
            printf("error! get gbuffer type get >4 size\n");
            break;
        }

        int ret = get_global_gbuffer_type(gbuffer_id);

        guest_read(all_para[1].data, &ret, 0, out_buf_len);
    }
    break;

    default:
        break;
    }

    call->callback(call, 1);

    return;
}

#include "express-gpu/express_gpu_backend.h"
#include <string.h>

const Express_GPU_Backend *express_gpu_backend_gl(void);

static int backend_valid(const Express_GPU_Backend *backend)
{
    if (backend == NULL) return EXPRESS_GPU_BACKEND_ERROR_UNAVAILABLE;
    if (backend->abi_version != EXPRESS_GPU_BACKEND_ABI_VERSION ||
        backend->struct_size < (uint32_t)sizeof(Express_GPU_Backend))
        return EXPRESS_GPU_BACKEND_ERROR_ABI;
    if (backend->name == NULL || backend->initialize == NULL ||
        backend->create_context == NULL || backend->make_current == NULL ||
        backend->destroy_context == NULL || backend->query_identity == NULL)
        return EXPRESS_GPU_BACKEND_ERROR_UNAVAILABLE;
    return EXPRESS_GPU_BACKEND_OK;
}

static int mode_valid(Express_GPU_Context_Mode mode)
{
    return mode == EXPRESS_GPU_CONTEXT_SHARED_PBUFFER ||
           mode == EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW;
}

const Express_GPU_Backend *express_gpu_backend_current(void)
{
    return express_gpu_backend_gl();
}

int express_gpu_backend_initialize(void *main_window, void **sync_context)
{
    const Express_GPU_Backend *backend = express_gpu_backend_current();
    int rc = backend_valid(backend);
    if (rc != EXPRESS_GPU_BACKEND_OK) return rc;
    if (main_window == NULL || sync_context == NULL)
        return EXPRESS_GPU_BACKEND_ERROR_ARGUMENT;
    *sync_context = NULL;
    return backend->initialize(main_window, sync_context);
}

void *express_gpu_backend_create_context(Express_GPU_Context_Mode mode)
{
    const Express_GPU_Backend *backend = express_gpu_backend_current();
    if (!mode_valid(mode) ||
        backend_valid(backend) != EXPRESS_GPU_BACKEND_OK) return NULL;
    return backend->create_context(mode);
}

int express_gpu_backend_make_current(void *context, Express_GPU_Context_Mode mode)
{
    const Express_GPU_Backend *backend = express_gpu_backend_current();
    int rc = backend_valid(backend);
    if (rc != EXPRESS_GPU_BACKEND_OK) return rc;
    if (!mode_valid(mode)) return EXPRESS_GPU_BACKEND_ERROR_ARGUMENT;
    return backend->make_current(context, mode);
}

void express_gpu_backend_destroy_context(void *context, Express_GPU_Context_Mode mode)
{
    const Express_GPU_Backend *backend = express_gpu_backend_current();
    if (context == NULL || !mode_valid(mode) ||
        backend_valid(backend) != EXPRESS_GPU_BACKEND_OK) return;
    backend->destroy_context(context, mode);
}

int express_gpu_backend_query_identity(Express_GPU_Renderer_Identity *identity)
{
    const Express_GPU_Backend *backend = express_gpu_backend_current();
    int rc = backend_valid(backend);
    if (rc != EXPRESS_GPU_BACKEND_OK) return rc;
    if (identity == NULL) return EXPRESS_GPU_BACKEND_ERROR_ARGUMENT;
    memset(identity, 0, sizeof(*identity));
    return backend->query_identity(identity);
}

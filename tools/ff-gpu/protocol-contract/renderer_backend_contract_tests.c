#include "express-gpu/express_gpu_backend.h"
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

static int failures, init_calls, create_calls, current_calls, destroy_calls, identity_calls;
static void *last_main, *last_sync_out, *last_context;
static Express_GPU_Context_Mode last_mode;
static int current_result, identity_result;

static int mock_init(void *main, void **sync) {
    ++init_calls; last_main=main; last_sync_out=sync; *sync=(void *)(uintptr_t)0x2468u; return 0;
}
static void *mock_create(Express_GPU_Context_Mode mode) {
    ++create_calls; last_mode=mode;
    return mode==EXPRESS_GPU_CONTEXT_SHARED_PBUFFER ? (void *)(uintptr_t)0x1000u : (void *)(uintptr_t)0x2000u;
}
static int mock_current(void *context, Express_GPU_Context_Mode mode) {
    ++current_calls; last_context=context; last_mode=mode; return current_result;
}
static void mock_destroy(void *context, Express_GPU_Context_Mode mode) {
    ++destroy_calls; last_context=context; last_mode=mode;
}
static int mock_query_identity(Express_GPU_Renderer_Identity *identity) {
    ++identity_calls;
    if (identity_result != EXPRESS_GPU_BACKEND_OK) return identity_result;
    (void)snprintf(identity->gl_vendor, sizeof(identity->gl_vendor), "%s", "Mock Vendor");
    (void)snprintf(identity->gl_renderer, sizeof(identity->gl_renderer), "%s", "Mock Renderer");
    (void)snprintf(identity->gl_version, sizeof(identity->gl_version), "%s", "4.6 Mock");
    (void)snprintf(identity->glsl_version, sizeof(identity->glsl_version), "%s", "4.60 Mock");
    identity->context_dc_adapter.api_available = 1;
    identity->context_dc_adapter.mapping_succeeded = 1;
    identity->context_dc_adapter.open_status = 0;
    identity->context_dc_adapter.close_status = 0;
    identity->context_dc_adapter.luid_high = 0x11223344u;
    identity->context_dc_adapter.luid_low = 0x55667788u;
    identity->context_dc_adapter.vidpn_source_id = 7u;
    return EXPRESS_GPU_BACKEND_OK;
}
static Express_GPU_Backend mock_backend = {
    EXPRESS_GPU_BACKEND_ABI_VERSION, (uint32_t)sizeof(Express_GPU_Backend),
    "mock", mock_init, mock_create, mock_current, mock_destroy, mock_query_identity
};
const Express_GPU_Backend *express_gpu_backend_gl(void) { return &mock_backend; }

static void check(int ok, const char *message) {
    if (!ok) { fprintf(stderr,"FAIL: %s\n",message); ++failures; }
}

int main(void) {
    void *sync=NULL, *shared, *independent, *main=(void *)(uintptr_t)0x1234u;
    Express_GPU_Renderer_Identity identity;

    check(express_gpu_backend_current()==&mock_backend,"backend provider");
    check(express_gpu_backend_initialize(main,&sync)==0,"initialize dispatch");
    check(init_calls==1 && last_main==main && last_sync_out==&sync,"initialize arguments");
    check(sync==(void *)(uintptr_t)0x2468u,"sync context result");

    shared=express_gpu_backend_create_context(EXPRESS_GPU_CONTEXT_SHARED_PBUFFER);
    independent=express_gpu_backend_create_context(EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW);
    check(shared==(void *)(uintptr_t)0x1000u && independent==(void *)(uintptr_t)0x2000u,"both modes dispatched");
    check(create_calls==2,"context create count");
    check(express_gpu_backend_make_current(shared,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER)==0,"pbuffer make-current");
    check(last_context==shared && last_mode==EXPRESS_GPU_CONTEXT_SHARED_PBUFFER,"pbuffer args");
    check(express_gpu_backend_make_current(independent,EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW)==0,"GLFW make-current");
    check(last_context==independent && last_mode==EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW,"GLFW args");
    check(express_gpu_backend_make_current(NULL,EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW)==0 && last_context==NULL,"explicit unbind");

    current_result=-77;
    check(express_gpu_backend_make_current(shared,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER)==-77,"make-current error propagation");
    current_result=-78;
    check(express_gpu_backend_make_current(NULL,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER)==-78 &&
          last_context==NULL && last_mode==EXPRESS_GPU_CONTEXT_SHARED_PBUFFER,
          "unbind error propagation");
    current_result=0;
    express_gpu_backend_destroy_context(shared,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER);
    express_gpu_backend_destroy_context(independent,EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW);
    express_gpu_backend_destroy_context(NULL,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER);
    check(destroy_calls==2,"destruction and NULL no-op");
    check(express_gpu_backend_create_context((Express_GPU_Context_Mode)99)==NULL,"invalid create mode");
    check(express_gpu_backend_make_current(shared,(Express_GPU_Context_Mode)99)==EXPRESS_GPU_BACKEND_ERROR_ARGUMENT,"invalid current mode");

    memset(&identity,0xA5,sizeof(identity));
    check(express_gpu_backend_query_identity(&identity)==EXPRESS_GPU_BACKEND_OK,"identity query dispatch");
    check(identity_calls==1 && strcmp(identity.gl_vendor,"Mock Vendor")==0 &&
          strcmp(identity.gl_renderer,"Mock Renderer")==0 &&
          strcmp(identity.gl_version,"4.6 Mock")==0 &&
          strcmp(identity.glsl_version,"4.60 Mock")==0 &&
          identity.context_dc_adapter.api_available==1 &&
          identity.context_dc_adapter.mapping_succeeded==1 &&
          identity.context_dc_adapter.open_status==0 &&
          identity.context_dc_adapter.close_status==0 &&
          identity.context_dc_adapter.luid_high==0x11223344u &&
          identity.context_dc_adapter.luid_low==0x55667788u &&
          identity.context_dc_adapter.vidpn_source_id==7u,
          "GL strings and context-DC adapter metadata");

    identity_result=EXPRESS_GPU_BACKEND_ERROR_IDENTITY;
    memset(&identity,0xA5,sizeof(identity));
    check(express_gpu_backend_query_identity(&identity)==EXPRESS_GPU_BACKEND_ERROR_IDENTITY,"identity error propagation");
    check(identity.gl_vendor[0]=='\0' && identity.gl_renderer[0]=='\0' &&
          identity.context_dc_adapter.api_available==0 &&
          identity.context_dc_adapter.mapping_succeeded==0,
          "identity and optional DC metadata cleared on failure");
    check(express_gpu_backend_query_identity(NULL)==EXPRESS_GPU_BACKEND_ERROR_ARGUMENT,"NULL identity rejected");

    mock_backend.abi_version++;
    check(express_gpu_backend_initialize(main,&sync)==EXPRESS_GPU_BACKEND_ERROR_ABI,"ABI version rejection");
    mock_backend.abi_version=EXPRESS_GPU_BACKEND_ABI_VERSION;
    mock_backend.struct_size=(uint32_t)offsetof(Express_GPU_Backend,query_identity);
    check(express_gpu_backend_initialize(main,&sync)==EXPRESS_GPU_BACKEND_ERROR_ABI,"truncated vtable rejection");
    mock_backend.struct_size=(uint32_t)sizeof(Express_GPU_Backend);

    if(failures){fprintf(stderr,"%d renderer backend checks failed\n",failures);return 1;}
    puts("C99 renderer backend ABI, lifecycle and host-identity dispatch checks passed.");
    return 0;
}

#include "express-gpu/express_gpu_backend.h"
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
static int failures, init_calls, create_calls, current_calls, destroy_calls;
static void *last_main, *last_sync_out, *last_context;
static Express_GPU_Context_Mode last_mode;
static int current_result;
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
static Express_GPU_Backend mock_backend = {
    EXPRESS_GPU_BACKEND_ABI_VERSION, (uint32_t)sizeof(Express_GPU_Backend),
    "mock", mock_init, mock_create, mock_current, mock_destroy
};
const Express_GPU_Backend *express_gpu_backend_gl(void) { return &mock_backend; }
static void check(int ok, const char *message) {
    if (!ok) { fprintf(stderr,"FAIL: %s\n",message); ++failures; }
}
int main(void) {
    void *sync=NULL, *shared, *independent, *main=(void *)(uintptr_t)0x1234u;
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
    check(express_gpu_backend_make_current(shared,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER)==-77,"error propagation");
    current_result=0;
    express_gpu_backend_destroy_context(shared,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER);
    express_gpu_backend_destroy_context(independent,EXPRESS_GPU_CONTEXT_INDEPENDENT_WINDOW);
    express_gpu_backend_destroy_context(NULL,EXPRESS_GPU_CONTEXT_SHARED_PBUFFER);
    check(destroy_calls==2,"destruction and NULL no-op");
    check(express_gpu_backend_create_context((Express_GPU_Context_Mode)99)==NULL,"invalid create mode");
    check(express_gpu_backend_make_current(shared,(Express_GPU_Context_Mode)99)==EXPRESS_GPU_BACKEND_ERROR_ARGUMENT,"invalid current mode");
    mock_backend.abi_version++;
    check(express_gpu_backend_initialize(main,&sync)==EXPRESS_GPU_BACKEND_ERROR_ABI,"ABI version rejection");
    mock_backend.abi_version=EXPRESS_GPU_BACKEND_ABI_VERSION;
    mock_backend.struct_size=(uint32_t)offsetof(Express_GPU_Backend,destroy_context);
    check(express_gpu_backend_initialize(main,&sync)==EXPRESS_GPU_BACKEND_ERROR_ABI,"truncated vtable rejection");
    mock_backend.struct_size=(uint32_t)sizeof(Express_GPU_Backend);
    if(failures){fprintf(stderr,"%d renderer backend checks failed\n",failures);return 1;}
    puts("C99 renderer backend ABI and dispatch checks passed."); return 0;
}

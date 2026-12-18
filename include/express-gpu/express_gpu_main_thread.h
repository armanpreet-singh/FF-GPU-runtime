#ifndef EXPRESS_GPU_MAIN_THREAD_H
#define EXPRESS_GPU_MAIN_THREAD_H

/* Run a short operation on the QEMU main-loop thread and wait for it to finish.
 * The callback must not block waiting for work from the calling thread.
 */
typedef void (*Express_GPU_Main_Thread_Callback)(void *opaque);

void express_gpu_run_on_main_thread(Express_GPU_Main_Thread_Callback callback,
                                    void *opaque);

#endif /* EXPRESS_GPU_MAIN_THREAD_H */

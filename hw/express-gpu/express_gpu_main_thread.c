#include "qemu/osdep.h"
#include "block/aio.h"
#include "qemu/atomic.h"
#include "qemu/main-loop.h"
#include "qemu/thread.h"
#include "express-gpu/express_gpu_main_thread.h"

typedef struct Express_GPU_Main_Thread_Request {
    Express_GPU_Main_Thread_Callback callback;
    void *opaque;
    QemuMutex mutex;
    QemuCond cond;
    bool completed;
} Express_GPU_Main_Thread_Request;

static QemuThread main_loop_thread;
static int main_loop_thread_ready;

static void express_gpu_main_thread_bh(void *opaque)
{
    Express_GPU_Main_Thread_Request *request = opaque;

    /* The default QEMU AioContext is polled by the application main loop.
     * Remember that thread so callbacks invoked recursively from GLFW event
     * handlers can execute directly instead of scheduling and waiting on
     * their own event loop.
     */
    if (atomic_cmpxchg(&main_loop_thread_ready, 0, -1) == 0) {
        qemu_thread_get_self(&main_loop_thread);
        atomic_set(&main_loop_thread_ready, 1);
    }

    request->callback(request->opaque);

    qemu_mutex_lock(&request->mutex);
    request->completed = true;
    qemu_cond_signal(&request->cond);
    qemu_mutex_unlock(&request->mutex);
}

void express_gpu_run_on_main_thread(Express_GPU_Main_Thread_Callback callback,
                                    void *opaque)
{
    Express_GPU_Main_Thread_Request request = {
        .callback = callback,
        .opaque = opaque,
        .completed = false,
    };

    g_return_if_fail(callback != NULL);

    if (atomic_read(&main_loop_thread_ready) == 1 &&
        qemu_thread_is_self(&main_loop_thread)) {
        callback(opaque);
        return;
    }

    qemu_mutex_init(&request.mutex);
    qemu_cond_init(&request.cond);

    aio_bh_schedule_oneshot(qemu_get_aio_context(),
                            express_gpu_main_thread_bh, &request);

    qemu_mutex_lock(&request.mutex);
    while (!request.completed) {
        qemu_cond_wait(&request.cond, &request.mutex);
    }
    qemu_mutex_unlock(&request.mutex);

    qemu_cond_destroy(&request.cond);
    qemu_mutex_destroy(&request.mutex);
}

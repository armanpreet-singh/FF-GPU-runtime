#include "express-gpu/express_gpu_render_startup.h"

int express_gpu_render_startup_transition(int state, int event)
{
    switch (event) {
    case EXPRESS_GPU_RENDER_STARTUP_EVENT_BEGIN:
        return state == EXPRESS_GPU_RENDER_STARTUP_STOPPED
            ? EXPRESS_GPU_RENDER_STARTUP_STARTING : state;
    case EXPRESS_GPU_RENDER_STARTUP_EVENT_READY:
        return state == EXPRESS_GPU_RENDER_STARTUP_STARTING
            ? EXPRESS_GPU_RENDER_STARTUP_READY : state;
    case EXPRESS_GPU_RENDER_STARTUP_EVENT_FAILED:
        return state == EXPRESS_GPU_RENDER_STARTUP_STARTING
            ? EXPRESS_GPU_RENDER_STARTUP_FAILED : state;
    case EXPRESS_GPU_RENDER_STARTUP_EVENT_STOP:
        return state == EXPRESS_GPU_RENDER_STARTUP_READY
            ? EXPRESS_GPU_RENDER_STARTUP_STOPPED : state;
    default:
        return state;
    }
}

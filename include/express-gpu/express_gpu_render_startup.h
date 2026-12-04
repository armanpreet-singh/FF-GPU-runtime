#ifndef EXPRESS_GPU_RENDER_STARTUP_H
#define EXPRESS_GPU_RENDER_STARTUP_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum Express_GPU_Render_Startup_State {
    EXPRESS_GPU_RENDER_STARTUP_STOPPED = 0,
    EXPRESS_GPU_RENDER_STARTUP_STARTING = 1,
    EXPRESS_GPU_RENDER_STARTUP_READY = 2,
    EXPRESS_GPU_RENDER_STARTUP_FAILED = 3
} Express_GPU_Render_Startup_State;

typedef enum Express_GPU_Render_Startup_Event {
    EXPRESS_GPU_RENDER_STARTUP_EVENT_BEGIN = 0,
    EXPRESS_GPU_RENDER_STARTUP_EVENT_READY = 1,
    EXPRESS_GPU_RENDER_STARTUP_EVENT_FAILED = 2,
    EXPRESS_GPU_RENDER_STARTUP_EVENT_STOP = 3
} Express_GPU_Render_Startup_Event;

/*
 * Pure startup-state transition policy. Invalid events and transitions that
 * are not legal for the current state leave the state unchanged.
 */
int express_gpu_render_startup_transition(int state, int event);

#ifdef __cplusplus
}
#endif

#endif /* EXPRESS_GPU_RENDER_STARTUP_H */

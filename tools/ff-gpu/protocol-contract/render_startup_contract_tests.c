#include "express-gpu/express_gpu_render_startup.h"

#include <stdio.h>

static int failures;
static int checks;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

int main(void)
{
    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_STOPPED,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_BEGIN) ==
              EXPRESS_GPU_RENDER_STARTUP_STARTING,
          "stopped begins startup");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_STARTING,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_BEGIN) ==
              EXPRESS_GPU_RENDER_STARTUP_STARTING,
          "duplicate begin is idempotent");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_STARTING,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_READY) ==
              EXPRESS_GPU_RENDER_STARTUP_READY,
          "starting becomes ready");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_STOPPED,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_READY) ==
              EXPRESS_GPU_RENDER_STARTUP_STOPPED,
          "ready cannot skip startup");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_STARTING,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_FAILED) ==
              EXPRESS_GPU_RENDER_STARTUP_FAILED,
          "startup failure is published");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_FAILED,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_READY) ==
              EXPRESS_GPU_RENDER_STARTUP_FAILED,
          "late ready cannot overwrite failure");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_FAILED,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_BEGIN) ==
              EXPRESS_GPU_RENDER_STARTUP_FAILED,
          "failure is terminal without an explicit reset");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_READY,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_FAILED) ==
              EXPRESS_GPU_RENDER_STARTUP_READY,
          "late failure cannot revoke an established ready state");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_READY,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_STOP) ==
              EXPRESS_GPU_RENDER_STARTUP_STOPPED,
          "ready transitions to stopped on normal shutdown");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_STARTING,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_STOP) ==
              EXPRESS_GPU_RENDER_STARTUP_STARTING,
          "startup cannot be stopped through the ready-only event");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_STOPPED,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_STOP) ==
              EXPRESS_GPU_RENDER_STARTUP_STOPPED,
          "stopped ignores normal shutdown");

    check(express_gpu_render_startup_transition(
              EXPRESS_GPU_RENDER_STARTUP_READY, 99) ==
              EXPRESS_GPU_RENDER_STARTUP_READY,
          "unknown event leaves state unchanged");

    check(express_gpu_render_startup_transition(99,
              EXPRESS_GPU_RENDER_STARTUP_EVENT_READY) == 99,
          "unknown state is not rewritten by a transition");

    if (failures != 0) {
        fprintf(stderr, "%d/%d renderer startup contract checks failed\n",
                failures, checks);
        return 1;
    }

    printf("renderer startup contract: %d checks passed\n", checks);
    return 0;
}

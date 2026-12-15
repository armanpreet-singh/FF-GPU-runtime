#include "express-gpu/express_gpu_egl_wait_sync_payload.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_display_handle;
static uint64_t out_sync_handle;
static int32_t out_flags;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void reset_outputs(void)
{
    out_display_handle = UINT64_MAX;
    out_sync_handle = UINT64_MAX;
    out_flags = INT32_MAX;
}

static int outputs_cleared(void)
{
    return out_display_handle == 0 && out_sync_handle == 0 && out_flags == 0;
}

static void write_record(unsigned char *payload, uint64_t display_handle,
    uint64_t sync_handle, int32_t flags)
{
    memcpy(payload, &display_handle, sizeof(display_handle));
    memcpy(payload + 8u, &sync_handle, sizeof(sync_handle));
    memcpy(payload + 16u, &flags, sizeof(flags));
}

int main(void)
{
    const size_t required_bytes = EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_WAIT_SYNC_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t display_handle = UINT64_C(0x0102030405060708);
    uint64_t sync_handle = UINT64_C(0x1112131415161718);
    int32_t flags = INT32_C(0x12345678);

    check(required_bytes == 20u,
        "eglWaitSync record is exactly twenty bytes");

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, display_handle, sync_handle, flags);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync decodes an unaligned exact-size record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle && out_flags == flags,
        "eglWaitSync preserves display/sync/flags field order and values");

    reset_outputs();
    check(express_gpu_egl_wait_sync_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync ignores descriptor bytes after its fixed record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle && out_flags == flags,
        "descriptor tail bytes do not alter decoded wait-sync fields");

    flags = -1;
    write_record(unaligned, display_handle, sync_handle, flags);
    reset_outputs();
    check(express_gpu_egl_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync accepts a negative all-bits-set flag pattern");
    check(out_flags == -1, "eglWaitSync preserves negative flags");

    flags = INT32_MIN;
    write_record(unaligned, display_handle, sync_handle, flags);
    reset_outputs();
    check(express_gpu_egl_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync accepts INT32_MIN flags");
    check(out_flags == INT32_MIN, "eglWaitSync preserves INT32_MIN");

    flags = INT32_MAX;
    write_record(unaligned, display_handle, sync_handle, flags);
    reset_outputs();
    check(express_gpu_egl_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync accepts INT32_MAX flags");
    check(out_flags == INT32_MAX, "eglWaitSync preserves INT32_MAX");

    display_handle = UINT64_MAX;
    sync_handle = UINT64_C(0x8000000000000000);
    flags = 0;
    write_record(unaligned, display_handle, sync_handle, flags);
    reset_outputs();
    check(express_gpu_egl_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync accepts full-width unsigned handle boundaries");
    check(out_display_handle == UINT64_MAX &&
              out_sync_handle == UINT64_C(0x8000000000000000),
        "eglWaitSync preserves full-width display and sync handles");

    display_handle = 0;
    sync_handle = 0;
    write_record(unaligned, display_handle, sync_handle, 0);
    reset_outputs();
    check(express_gpu_egl_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync accepts zero handles and flags");
    check(out_display_handle == 0 && out_sync_handle == 0 && out_flags == 0,
        "eglWaitSync preserves zero field values");

    reset_outputs();
    check(!express_gpu_egl_wait_sync_payload_decode(unaligned,
              required_bytes - 1u, &out_display_handle, &out_sync_handle,
              &out_flags),
        "eglWaitSync rejects a one-byte truncated record");
    check(outputs_cleared(), "eglWaitSync clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_egl_wait_sync_payload_decode(unaligned, 16u,
              &out_display_handle, &out_sync_handle, &out_flags),
        "eglWaitSync rejects a record truncated before flags");
    check(outputs_cleared(),
        "eglWaitSync clears outputs after short-prefix rejection");

    reset_outputs();
    check(!express_gpu_egl_wait_sync_payload_decode(NULL, required_bytes,
              &out_display_handle, &out_sync_handle, &out_flags),
        "eglWaitSync rejects null input");
    check(outputs_cleared(), "eglWaitSync clears outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_wait_sync_payload_decode(unaligned, required_bytes,
              NULL, &out_sync_handle, &out_flags),
        "eglWaitSync rejects a missing display output");
    check(out_sync_handle == 0 && out_flags == 0,
        "eglWaitSync clears supplied outputs when display output is missing");

    reset_outputs();
    check(!express_gpu_egl_wait_sync_payload_decode(unaligned, required_bytes,
              &out_display_handle, NULL, &out_flags),
        "eglWaitSync rejects a missing sync output");
    check(out_display_handle == 0 && out_flags == 0,
        "eglWaitSync clears supplied outputs when sync output is missing");

    reset_outputs();
    check(!express_gpu_egl_wait_sync_payload_decode(unaligned, required_bytes,
              &out_display_handle, &out_sync_handle, NULL),
        "eglWaitSync rejects a missing flags output");
    check(out_display_handle == 0 && out_sync_handle == 0,
        "eglWaitSync clears supplied outputs when flags output is missing");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglWaitSync contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglWaitSync payload contract: %d checks passed\n", checks);
    return 0;
}

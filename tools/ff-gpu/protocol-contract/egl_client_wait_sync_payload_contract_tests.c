#include "express-gpu/express_gpu_egl_client_wait_sync_payload.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_display_handle;
static uint64_t out_sync_handle;
static int32_t out_flags;
static uint64_t out_timeout_ns;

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
    out_timeout_ns = UINT64_MAX;
}

static int outputs_cleared(void)
{
    return out_display_handle == 0 && out_sync_handle == 0 &&
        out_flags == 0 && out_timeout_ns == 0;
}

static void write_record(unsigned char *payload, uint64_t display_handle,
    uint64_t sync_handle, int32_t flags, uint64_t timeout_ns)
{
    memcpy(payload, &display_handle, sizeof(display_handle));
    memcpy(payload + 8u, &sync_handle, sizeof(sync_handle));
    memcpy(payload + 16u, &flags, sizeof(flags));
    memcpy(payload + 20u, &timeout_ns, sizeof(timeout_ns));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_CLIENT_WAIT_SYNC_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t display_handle = UINT64_C(0x0102030405060708);
    uint64_t sync_handle = UINT64_C(0x1112131415161718);
    int32_t flags = INT32_C(0x12345678);
    uint64_t timeout_ns = UINT64_C(0x2122232425262728);

    check(required_bytes == 28u,
        "eglClientWaitSync record is exactly twenty-eight bytes");

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, display_handle, sync_handle, flags, timeout_ns);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync decodes an unaligned exact-size record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle && out_flags == flags &&
              out_timeout_ns == timeout_ns,
        "eglClientWaitSync preserves all field offsets and values");

    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync ignores descriptor bytes after its fixed record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle && out_flags == flags &&
              out_timeout_ns == timeout_ns,
        "descriptor tail bytes do not change decoded client-wait fields");

    flags = -1;
    write_record(unaligned, display_handle, sync_handle, flags, timeout_ns);
    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync accepts an all-bits-set signed flag value");
    check(out_flags == -1, "eglClientWaitSync preserves negative flags");

    flags = INT32_MIN;
    write_record(unaligned, display_handle, sync_handle, flags, timeout_ns);
    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync accepts INT32_MIN flags");
    check(out_flags == INT32_MIN,
        "eglClientWaitSync preserves INT32_MIN flags");

    flags = INT32_MAX;
    write_record(unaligned, display_handle, sync_handle, flags, timeout_ns);
    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync accepts INT32_MAX flags");
    check(out_flags == INT32_MAX,
        "eglClientWaitSync preserves INT32_MAX flags");

    flags = 0;
    timeout_ns = UINT64_MAX;
    write_record(unaligned, display_handle, sync_handle, flags, timeout_ns);
    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync accepts UINT64_MAX timeout");
    check(out_timeout_ns == UINT64_MAX,
        "eglClientWaitSync preserves UINT64_MAX timeout");

    timeout_ns = UINT64_C(0x8000000000000000);
    write_record(unaligned, display_handle, sync_handle, flags, timeout_ns);
    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync accepts a high-bit timeout pattern");
    check(out_timeout_ns == UINT64_C(0x8000000000000000),
        "eglClientWaitSync preserves high-bit timeout values");

    timeout_ns = 0;
    display_handle = 0;
    sync_handle = 0;
    write_record(unaligned, display_handle, sync_handle, flags, timeout_ns);
    reset_outputs();
    check(express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync accepts zero handles and timeout");
    check(out_display_handle == 0 && out_sync_handle == 0 &&
              out_timeout_ns == 0,
        "eglClientWaitSync preserves zero-valued fields");

    reset_outputs();
    check(!express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes - 1u, &out_display_handle, &out_sync_handle,
              &out_flags, &out_timeout_ns),
        "eglClientWaitSync rejects a one-byte truncated record");
    check(outputs_cleared(),
        "eglClientWaitSync clears outputs after one-byte truncation");

    reset_outputs();
    check(!express_gpu_egl_client_wait_sync_payload_decode(unaligned, 20u,
              &out_display_handle, &out_sync_handle, &out_flags,
              &out_timeout_ns),
        "eglClientWaitSync rejects a record truncated before timeout");
    check(outputs_cleared(),
        "eglClientWaitSync clears outputs after missing timeout");

    reset_outputs();
    check(!express_gpu_egl_client_wait_sync_payload_decode(NULL, required_bytes,
              &out_display_handle, &out_sync_handle, &out_flags,
              &out_timeout_ns),
        "eglClientWaitSync rejects null input");
    check(outputs_cleared(),
        "eglClientWaitSync clears outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, NULL, &out_sync_handle, &out_flags,
              &out_timeout_ns),
        "eglClientWaitSync rejects a missing display output");
    check(out_sync_handle == 0 && out_flags == 0 && out_timeout_ns == 0,
        "eglClientWaitSync clears supplied outputs if display output is missing");

    reset_outputs();
    check(!express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, NULL, &out_flags,
              &out_timeout_ns),
        "eglClientWaitSync rejects a missing sync output");
    check(out_display_handle == 0 && out_flags == 0 && out_timeout_ns == 0,
        "eglClientWaitSync clears supplied outputs if sync output is missing");

    reset_outputs();
    check(!express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle, NULL,
              &out_timeout_ns),
        "eglClientWaitSync rejects a missing flags output");
    check(out_display_handle == 0 && out_sync_handle == 0 &&
              out_timeout_ns == 0,
        "eglClientWaitSync clears supplied outputs if flags output is missing");

    reset_outputs();
    check(!express_gpu_egl_client_wait_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle,
              &out_flags, NULL),
        "eglClientWaitSync rejects a missing timeout output");
    check(out_display_handle == 0 && out_sync_handle == 0 && out_flags == 0,
        "eglClientWaitSync clears supplied outputs if timeout output is missing");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglClientWaitSync contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglClientWaitSync payload contract: %d checks passed\n",
        checks);
    return 0;
}

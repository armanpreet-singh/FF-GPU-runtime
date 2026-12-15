#include "express-gpu/express_gpu_egl_destroy_sync_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_display_handle;
static uint64_t out_sync_handle;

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
}

static int outputs_cleared(void)
{
    return out_display_handle == 0 && out_sync_handle == 0;
}

static void write_record(unsigned char *payload, uint64_t display_handle,
    uint64_t sync_handle)
{
    memcpy(payload, &display_handle, sizeof(display_handle));
    memcpy(payload + 8u, &sync_handle, sizeof(sync_handle));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_DESTROY_SYNC_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t display_handle = UINT64_C(0x0102030405060708);
    uint64_t sync_handle = UINT64_C(0x1112131415161718);

    check(required_bytes == 16u,
        "eglDestroySync record is exactly sixteen bytes");

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, display_handle, sync_handle);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_destroy_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle),
        "eglDestroySync decodes an unaligned exact-size record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle,
        "eglDestroySync preserves display/sync field order and values");

    reset_outputs();
    check(express_gpu_egl_destroy_sync_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_display_handle, &out_sync_handle),
        "eglDestroySync ignores descriptor bytes after its fixed record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle,
        "descriptor tail bytes do not alter decoded handles");

    display_handle = UINT64_MAX;
    sync_handle = UINT64_C(0x8000000000000000);
    write_record(unaligned, display_handle, sync_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle),
        "eglDestroySync accepts unsigned 64-bit boundary patterns");
    check(out_display_handle == UINT64_MAX &&
              out_sync_handle == UINT64_C(0x8000000000000000),
        "eglDestroySync preserves UINT64_MAX and high-bit sync handles");

    display_handle = 0;
    sync_handle = 0;
    write_record(unaligned, display_handle, sync_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle),
        "eglDestroySync accepts null display and sync handles");
    check(out_display_handle == 0 && out_sync_handle == 0,
        "eglDestroySync preserves zero handle values");

    display_handle = UINT64_C(0xFEDCBA9876543210);
    sync_handle = UINT64_C(0x0123456789ABCDEF);
    write_record(unaligned, display_handle, sync_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_sync_handle),
        "eglDestroySync accepts arbitrary full-width handle bit patterns");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle,
        "eglDestroySync preserves all handle bits");

    reset_outputs();
    check(!express_gpu_egl_destroy_sync_payload_decode(unaligned,
              required_bytes - 1u, &out_display_handle, &out_sync_handle),
        "eglDestroySync rejects a one-byte truncated record");
    check(outputs_cleared(),
        "eglDestroySync clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_egl_destroy_sync_payload_decode(unaligned, 8u,
              &out_display_handle, &out_sync_handle),
        "eglDestroySync rejects a record truncated before sync handle");
    check(outputs_cleared(),
        "eglDestroySync clears outputs after short-prefix rejection");

    reset_outputs();
    check(!express_gpu_egl_destroy_sync_payload_decode(NULL, required_bytes,
              &out_display_handle, &out_sync_handle),
        "eglDestroySync rejects null input");
    check(outputs_cleared(),
        "eglDestroySync clears outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_destroy_sync_payload_decode(unaligned,
              required_bytes, NULL, &out_sync_handle),
        "eglDestroySync rejects a missing display output");
    check(out_sync_handle == 0,
        "eglDestroySync clears the supplied sync output on failure");

    reset_outputs();
    check(!express_gpu_egl_destroy_sync_payload_decode(unaligned,
              required_bytes, &out_display_handle, NULL),
        "eglDestroySync rejects a missing sync output");
    check(out_display_handle == 0,
        "eglDestroySync clears the supplied display output on failure");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglDestroySync contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglDestroySync payload contract: %d checks passed\n",
        checks);
    return 0;
}

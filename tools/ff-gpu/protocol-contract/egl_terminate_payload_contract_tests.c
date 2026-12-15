#include "express-gpu/express_gpu_egl_terminate_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_display_handle;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void reset_output(void)
{
    out_display_handle = UINT64_MAX;
}

int main(void)
{
    const size_t required_bytes = EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_TERMINATE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t display_handle = UINT64_C(0x0102030405060708);

    check(required_bytes == 8u,
        "eglTerminate record is exactly eight bytes");

    memset(storage, 0xCC, sizeof(storage));
    memcpy(unaligned, &display_handle, sizeof(display_handle));
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_output();
    check(express_gpu_egl_terminate_payload_decode(unaligned,
              required_bytes, &out_display_handle),
        "eglTerminate decodes an unaligned exact-size record");
    check(out_display_handle == display_handle,
        "eglTerminate preserves the full display handle");

    reset_output();
    check(express_gpu_egl_terminate_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_display_handle),
        "eglTerminate ignores descriptor bytes after its fixed record");
    check(out_display_handle == display_handle,
        "descriptor tail bytes do not alter the decoded display handle");

    display_handle = UINT64_MAX;
    memcpy(unaligned, &display_handle, sizeof(display_handle));
    reset_output();
    check(express_gpu_egl_terminate_payload_decode(unaligned,
              required_bytes, &out_display_handle),
        "eglTerminate accepts UINT64_MAX");
    check(out_display_handle == UINT64_MAX,
        "eglTerminate preserves the maximum 64-bit display value");

    display_handle = UINT64_C(0x8000000000000000);
    memcpy(unaligned, &display_handle, sizeof(display_handle));
    reset_output();
    check(express_gpu_egl_terminate_payload_decode(unaligned,
              required_bytes, &out_display_handle),
        "eglTerminate accepts a high-bit display handle");
    check(out_display_handle == display_handle,
        "eglTerminate preserves the display handle high bit");

    display_handle = 0;
    memcpy(unaligned, &display_handle, sizeof(display_handle));
    reset_output();
    check(express_gpu_egl_terminate_payload_decode(unaligned,
              required_bytes, &out_display_handle),
        "eglTerminate accepts a zero display handle");
    check(out_display_handle == 0,
        "eglTerminate preserves a zero display handle");

    display_handle = UINT64_C(0xFEDCBA9876543210);
    memcpy(unaligned, &display_handle, sizeof(display_handle));
    reset_output();
    check(express_gpu_egl_terminate_payload_decode(unaligned,
              required_bytes, &out_display_handle),
        "eglTerminate accepts arbitrary full-width display patterns");
    check(out_display_handle == display_handle,
        "eglTerminate preserves every display handle bit");

    reset_output();
    check(!express_gpu_egl_terminate_payload_decode(unaligned,
              required_bytes - 1u, &out_display_handle),
        "eglTerminate rejects a one-byte truncated record");
    check(out_display_handle == 0,
        "eglTerminate clears output after truncation");

    reset_output();
    check(!express_gpu_egl_terminate_payload_decode(unaligned, 0u,
              &out_display_handle),
        "eglTerminate rejects a zero-length record");
    check(out_display_handle == 0,
        "eglTerminate clears output after zero-length rejection");

    reset_output();
    check(!express_gpu_egl_terminate_payload_decode(NULL, required_bytes,
              &out_display_handle),
        "eglTerminate rejects null input");
    check(out_display_handle == 0,
        "eglTerminate clears output after null input");

    reset_output();
    check(!express_gpu_egl_terminate_payload_decode(unaligned,
              required_bytes, NULL),
        "eglTerminate rejects a missing output pointer");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglTerminate contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglTerminate payload contract: %d checks passed\n",
        checks);
    return 0;
}

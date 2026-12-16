#include "express-gpu/express_gpu_egl_get_display_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_native_display_handle;
static uint64_t out_guest_display_handle;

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
    out_native_display_handle = UINT64_MAX;
    out_guest_display_handle = UINT64_MAX;
}

int main(void)
{
    const size_t required_bytes = EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_GET_DISPLAY_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t native_display_handle = UINT64_C(0x0102030405060708);
    uint64_t guest_display_handle = UINT64_C(0x8877665544332211);

    check(required_bytes == 16u,
        "eglGetDisplay record is exactly sixteen bytes");

    memset(storage, 0xCC, sizeof(storage));
    memcpy(unaligned, &native_display_handle, sizeof(native_display_handle));
    memcpy(unaligned + sizeof(native_display_handle), &guest_display_handle,
        sizeof(guest_display_handle));
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_get_display_payload_decode(unaligned,
              required_bytes, &out_native_display_handle,
              &out_guest_display_handle),
        "eglGetDisplay decodes an unaligned exact-size record");
    check(out_native_display_handle == native_display_handle,
        "eglGetDisplay preserves the native display field at offset zero");
    check(out_guest_display_handle == guest_display_handle,
        "eglGetDisplay preserves the guest display field at offset eight");

    reset_outputs();
    check(express_gpu_egl_get_display_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_native_display_handle,
              &out_guest_display_handle),
        "eglGetDisplay ignores descriptor bytes after its fixed record");
    check(out_native_display_handle == native_display_handle &&
              out_guest_display_handle == guest_display_handle,
        "descriptor tail bytes do not alter either display handle");

    native_display_handle = UINT64_MAX;
    guest_display_handle = UINT64_C(0x8000000000000000);
    memcpy(unaligned, &native_display_handle, sizeof(native_display_handle));
    memcpy(unaligned + sizeof(native_display_handle), &guest_display_handle,
        sizeof(guest_display_handle));
    reset_outputs();
    check(express_gpu_egl_get_display_payload_decode(unaligned,
              required_bytes, &out_native_display_handle,
              &out_guest_display_handle),
        "eglGetDisplay accepts maximum and high-bit handle values");
    check(out_native_display_handle == UINT64_MAX,
        "eglGetDisplay preserves UINT64_MAX native display value");
    check(out_guest_display_handle == UINT64_C(0x8000000000000000),
        "eglGetDisplay preserves the guest display high bit");

    native_display_handle = 0;
    guest_display_handle = 0;
    memcpy(unaligned, &native_display_handle, sizeof(native_display_handle));
    memcpy(unaligned + sizeof(native_display_handle), &guest_display_handle,
        sizeof(guest_display_handle));
    reset_outputs();
    check(express_gpu_egl_get_display_payload_decode(unaligned,
              required_bytes, &out_native_display_handle,
              &out_guest_display_handle),
        "eglGetDisplay accepts zero-valued handles");
    check(out_native_display_handle == 0 && out_guest_display_handle == 0,
        "eglGetDisplay preserves zero in both fields");

    native_display_handle = UINT64_C(0xFEDCBA9876543210);
    guest_display_handle = UINT64_C(0x0123456789ABCDEF);
    memcpy(unaligned, &native_display_handle, sizeof(native_display_handle));
    memcpy(unaligned + sizeof(native_display_handle), &guest_display_handle,
        sizeof(guest_display_handle));
    reset_outputs();
    check(express_gpu_egl_get_display_payload_decode(unaligned,
              required_bytes, &out_native_display_handle,
              &out_guest_display_handle),
        "eglGetDisplay accepts arbitrary full-width bit patterns");
    check(out_native_display_handle == native_display_handle &&
              out_guest_display_handle == guest_display_handle,
        "eglGetDisplay preserves all bits and the field order");

    reset_outputs();
    check(!express_gpu_egl_get_display_payload_decode(unaligned,
              required_bytes - 1u, &out_native_display_handle,
              &out_guest_display_handle),
        "eglGetDisplay rejects a one-byte truncated record");
    check(out_native_display_handle == 0 && out_guest_display_handle == 0,
        "eglGetDisplay clears both outputs after truncation");

    reset_outputs();
    check(!express_gpu_egl_get_display_payload_decode(unaligned, 0u,
              &out_native_display_handle, &out_guest_display_handle),
        "eglGetDisplay rejects a zero-length record");
    check(out_native_display_handle == 0 && out_guest_display_handle == 0,
        "eglGetDisplay clears both outputs after zero-length rejection");

    reset_outputs();
    check(!express_gpu_egl_get_display_payload_decode(NULL, required_bytes,
              &out_native_display_handle, &out_guest_display_handle),
        "eglGetDisplay rejects null input");
    check(out_native_display_handle == 0 && out_guest_display_handle == 0,
        "eglGetDisplay clears both outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_get_display_payload_decode(unaligned,
              required_bytes, NULL, &out_guest_display_handle),
        "eglGetDisplay rejects a missing native display output");
    check(out_guest_display_handle == 0,
        "eglGetDisplay clears the supplied guest output on missing native output");

    reset_outputs();
    check(!express_gpu_egl_get_display_payload_decode(unaligned,
              required_bytes, &out_native_display_handle, NULL),
        "eglGetDisplay rejects a missing guest display output");
    check(out_native_display_handle == 0,
        "eglGetDisplay clears the supplied native output on missing guest output");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglGetDisplay contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglGetDisplay payload contract: %d checks passed\n",
        checks);
    return 0;
}

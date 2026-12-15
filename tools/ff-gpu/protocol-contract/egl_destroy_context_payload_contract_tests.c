#include "express-gpu/express_gpu_egl_destroy_context_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_display_handle;
static uint64_t out_context_handle;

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
    out_context_handle = UINT64_MAX;
}

static int outputs_cleared(void)
{
    return out_display_handle == 0 && out_context_handle == 0;
}

static void write_record(unsigned char *payload, uint64_t display_handle,
    uint64_t context_handle)
{
    memcpy(payload, &display_handle, sizeof(display_handle));
    memcpy(payload + 8u, &context_handle, sizeof(context_handle));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_EGL_DESTROY_CONTEXT_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_DESTROY_CONTEXT_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t display_handle = UINT64_C(0x0102030405060708);
    uint64_t context_handle = UINT64_C(0x1112131415161718);

    check(required_bytes == 16u,
        "eglDestroyContext record is exactly sixteen bytes");

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, display_handle, context_handle);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_destroy_context_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_context_handle),
        "eglDestroyContext decodes an unaligned exact-size record");
    check(out_display_handle == display_handle &&
              out_context_handle == context_handle,
        "eglDestroyContext preserves display/context field order and values");

    reset_outputs();
    check(express_gpu_egl_destroy_context_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_display_handle, &out_context_handle),
        "eglDestroyContext ignores descriptor bytes after its fixed record");
    check(out_display_handle == display_handle &&
              out_context_handle == context_handle,
        "descriptor tail bytes do not alter decoded handles");

    display_handle = UINT64_MAX;
    context_handle = UINT64_C(0x8000000000000000);
    write_record(unaligned, display_handle, context_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_context_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_context_handle),
        "eglDestroyContext accepts unsigned 64-bit boundary patterns");
    check(out_display_handle == UINT64_MAX &&
              out_context_handle == UINT64_C(0x8000000000000000),
        "eglDestroyContext preserves UINT64_MAX and high-bit context handles");

    display_handle = 0;
    context_handle = 0;
    write_record(unaligned, display_handle, context_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_context_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_context_handle),
        "eglDestroyContext accepts null display and context handles");
    check(out_display_handle == 0 && out_context_handle == 0,
        "eglDestroyContext preserves zero handle values");

    display_handle = UINT64_C(0xFEDCBA9876543210);
    context_handle = UINT64_C(0x0123456789ABCDEF);
    write_record(unaligned, display_handle, context_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_context_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_context_handle),
        "eglDestroyContext accepts arbitrary full-width handle bit patterns");
    check(out_display_handle == display_handle &&
              out_context_handle == context_handle,
        "eglDestroyContext preserves all handle bits");

    reset_outputs();
    check(!express_gpu_egl_destroy_context_payload_decode(unaligned,
              required_bytes - 1u, &out_display_handle, &out_context_handle),
        "eglDestroyContext rejects a one-byte truncated record");
    check(outputs_cleared(),
        "eglDestroyContext clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_egl_destroy_context_payload_decode(unaligned, 8u,
              &out_display_handle, &out_context_handle),
        "eglDestroyContext rejects a record truncated before context handle");
    check(outputs_cleared(),
        "eglDestroyContext clears outputs after short-prefix rejection");

    reset_outputs();
    check(!express_gpu_egl_destroy_context_payload_decode(NULL, required_bytes,
              &out_display_handle, &out_context_handle),
        "eglDestroyContext rejects null input");
    check(outputs_cleared(),
        "eglDestroyContext clears outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_destroy_context_payload_decode(unaligned,
              required_bytes, NULL, &out_context_handle),
        "eglDestroyContext rejects a missing display output");
    check(out_context_handle == 0,
        "eglDestroyContext clears the supplied context output on failure");

    reset_outputs();
    check(!express_gpu_egl_destroy_context_payload_decode(unaligned,
              required_bytes, &out_display_handle, NULL),
        "eglDestroyContext rejects a missing context output");
    check(out_display_handle == 0,
        "eglDestroyContext clears the supplied display output on failure");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglDestroyContext contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglDestroyContext payload contract: %d checks passed\n",
        checks);
    return 0;
}

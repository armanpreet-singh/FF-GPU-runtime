#include "express-gpu/express_gpu_egl_destroy_image_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_display_handle;
static uint64_t out_image_handle;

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
    out_image_handle = UINT64_MAX;
}

static int outputs_cleared(void)
{
    return out_display_handle == 0 && out_image_handle == 0;
}

static void write_record(unsigned char *payload, uint64_t display_handle,
    uint64_t image_handle)
{
    memcpy(payload, &display_handle, sizeof(display_handle));
    memcpy(payload + 8u, &image_handle, sizeof(image_handle));
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_EGL_DESTROY_IMAGE_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_DESTROY_IMAGE_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t display_handle = UINT64_C(0x0102030405060708);
    uint64_t image_handle = UINT64_C(0x1112131415161718);

    check(required_bytes == 16u,
        "eglDestroyImage record is exactly sixteen bytes");

    memset(storage, 0xCC, sizeof(storage));
    write_record(unaligned, display_handle, image_handle);
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_destroy_image_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_image_handle),
        "eglDestroyImage decodes an unaligned exact-size record");
    check(out_display_handle == display_handle &&
              out_image_handle == image_handle,
        "eglDestroyImage preserves display/image field order and values");

    reset_outputs();
    check(express_gpu_egl_destroy_image_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_display_handle, &out_image_handle),
        "eglDestroyImage ignores descriptor bytes after its fixed record");
    check(out_display_handle == display_handle &&
              out_image_handle == image_handle,
        "descriptor tail bytes do not alter decoded handles");

    display_handle = UINT64_MAX;
    image_handle = UINT64_C(0x8000000000000000);
    write_record(unaligned, display_handle, image_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_image_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_image_handle),
        "eglDestroyImage accepts unsigned 64-bit boundary patterns");
    check(out_display_handle == UINT64_MAX &&
              out_image_handle == UINT64_C(0x8000000000000000),
        "eglDestroyImage preserves UINT64_MAX and high-bit image handles");

    display_handle = 0;
    image_handle = 0;
    write_record(unaligned, display_handle, image_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_image_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_image_handle),
        "eglDestroyImage accepts null display and image handles");
    check(out_display_handle == 0 && out_image_handle == 0,
        "eglDestroyImage preserves zero handle values");

    display_handle = UINT64_C(0xFEDCBA9876543210);
    image_handle = UINT64_C(0x0123456789ABCDEF);
    write_record(unaligned, display_handle, image_handle);
    reset_outputs();
    check(express_gpu_egl_destroy_image_payload_decode(unaligned,
              required_bytes, &out_display_handle, &out_image_handle),
        "eglDestroyImage accepts arbitrary full-width handle bit patterns");
    check(out_display_handle == display_handle &&
              out_image_handle == image_handle,
        "eglDestroyImage preserves all handle bits");

    reset_outputs();
    check(!express_gpu_egl_destroy_image_payload_decode(unaligned,
              required_bytes - 1u, &out_display_handle, &out_image_handle),
        "eglDestroyImage rejects a one-byte truncated record");
    check(outputs_cleared(),
        "eglDestroyImage clears outputs after truncation");

    reset_outputs();
    check(!express_gpu_egl_destroy_image_payload_decode(unaligned, 8u,
              &out_display_handle, &out_image_handle),
        "eglDestroyImage rejects a record truncated before image handle");
    check(outputs_cleared(),
        "eglDestroyImage clears outputs after short-prefix rejection");

    reset_outputs();
    check(!express_gpu_egl_destroy_image_payload_decode(NULL, required_bytes,
              &out_display_handle, &out_image_handle),
        "eglDestroyImage rejects null input");
    check(outputs_cleared(),
        "eglDestroyImage clears outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_destroy_image_payload_decode(unaligned,
              required_bytes, NULL, &out_image_handle),
        "eglDestroyImage rejects a missing display output");
    check(out_image_handle == 0,
        "eglDestroyImage clears the supplied image output on failure");

    reset_outputs();
    check(!express_gpu_egl_destroy_image_payload_decode(unaligned,
              required_bytes, &out_display_handle, NULL),
        "eglDestroyImage rejects a missing image output");
    check(out_display_handle == 0,
        "eglDestroyImage clears the supplied display output on failure");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglDestroyImage contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglDestroyImage payload contract: %d checks passed\n",
        checks);
    return 0;
}

#include "express-gpu/express_gpu_egl_iam_composer_payload.h"

#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_surface_handle;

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
    out_surface_handle = UINT64_MAX;
}

int main(void)
{
    const size_t required_bytes =
        EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_BYTES;
    unsigned char storage[EXPRESS_GPU_EGL_IAM_COMPOSER_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t surface_handle = UINT64_C(0x0102030405060708);

    check(required_bytes == 8u,
        "eglIamComposer record is exactly eight bytes");

    memset(storage, 0xCC, sizeof(storage));
    memcpy(unaligned, &surface_handle, sizeof(surface_handle));
    memset(unaligned + required_bytes, 0x5A,
        sizeof(storage) - required_bytes - 1u);

    reset_output();
    check(express_gpu_egl_iam_composer_payload_decode(unaligned,
              required_bytes, &out_surface_handle),
        "eglIamComposer decodes an unaligned exact-size record");
    check(out_surface_handle == surface_handle,
        "eglIamComposer preserves the full surface handle");

    reset_output();
    check(express_gpu_egl_iam_composer_payload_decode(unaligned,
              sizeof(storage) - 1u, &out_surface_handle),
        "eglIamComposer ignores descriptor bytes after its fixed record");
    check(out_surface_handle == surface_handle,
        "descriptor tail bytes do not alter the decoded surface handle");

    surface_handle = UINT64_MAX;
    memcpy(unaligned, &surface_handle, sizeof(surface_handle));
    reset_output();
    check(express_gpu_egl_iam_composer_payload_decode(unaligned,
              required_bytes, &out_surface_handle),
        "eglIamComposer accepts UINT64_MAX");
    check(out_surface_handle == UINT64_MAX,
        "eglIamComposer preserves the maximum 64-bit surface value");

    surface_handle = UINT64_C(0x8000000000000000);
    memcpy(unaligned, &surface_handle, sizeof(surface_handle));
    reset_output();
    check(express_gpu_egl_iam_composer_payload_decode(unaligned,
              required_bytes, &out_surface_handle),
        "eglIamComposer accepts a high-bit surface handle");
    check(out_surface_handle == surface_handle,
        "eglIamComposer preserves the surface handle high bit");

    surface_handle = 0;
    memcpy(unaligned, &surface_handle, sizeof(surface_handle));
    reset_output();
    check(express_gpu_egl_iam_composer_payload_decode(unaligned,
              required_bytes, &out_surface_handle),
        "eglIamComposer accepts a zero surface handle");
    check(out_surface_handle == 0,
        "eglIamComposer preserves a zero surface handle");

    surface_handle = UINT64_C(0xFEDCBA9876543210);
    memcpy(unaligned, &surface_handle, sizeof(surface_handle));
    reset_output();
    check(express_gpu_egl_iam_composer_payload_decode(unaligned,
              required_bytes, &out_surface_handle),
        "eglIamComposer accepts arbitrary full-width surface patterns");
    check(out_surface_handle == surface_handle,
        "eglIamComposer preserves every surface handle bit");

    reset_output();
    check(!express_gpu_egl_iam_composer_payload_decode(unaligned,
              required_bytes - 1u, &out_surface_handle),
        "eglIamComposer rejects a one-byte truncated record");
    check(out_surface_handle == 0,
        "eglIamComposer clears output after truncation");

    reset_output();
    check(!express_gpu_egl_iam_composer_payload_decode(unaligned, 0u,
              &out_surface_handle),
        "eglIamComposer rejects a zero-length record");
    check(out_surface_handle == 0,
        "eglIamComposer clears output after zero-length rejection");

    reset_output();
    check(!express_gpu_egl_iam_composer_payload_decode(NULL, required_bytes,
              &out_surface_handle),
        "eglIamComposer rejects null input");
    check(out_surface_handle == 0,
        "eglIamComposer clears output after null input");

    reset_output();
    check(!express_gpu_egl_iam_composer_payload_decode(unaligned,
              required_bytes, NULL),
        "eglIamComposer rejects a missing output pointer");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglIamComposer contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglIamComposer payload contract: %d checks passed\n",
        checks);
    return 0;
}

#include "express-gpu/express_gpu_egl_get_sync_attrib_payload.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static uint64_t out_display_handle;
static uint64_t out_sync_handle;
static int32_t out_attribute;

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
    out_attribute = INT32_MAX;
}

static int outputs_cleared(void)
{
    return out_display_handle == 0 && out_sync_handle == 0 &&
        out_attribute == 0;
}

static void write_input(unsigned char *payload, uint64_t display_handle,
    uint64_t sync_handle, int32_t attribute)
{
    memcpy(payload, &display_handle, sizeof(display_handle));
    memcpy(payload + 8u, &sync_handle, sizeof(sync_handle));
    memcpy(payload + 16u, &attribute, sizeof(attribute));
}

int main(void)
{
    const size_t input_bytes = EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_INPUT_BYTES;
    const size_t output_bytes = EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_OUTPUT_BYTES;
    unsigned char input_storage[EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_INPUT_BYTES + 8u];
    unsigned char output_storage[EXPRESS_GPU_EGL_GET_SYNC_ATTRIB_OUTPUT_BYTES + 8u];
    unsigned char *unaligned_input = input_storage + 1u;
    unsigned char *unaligned_output = output_storage + 1u;
    uint64_t display_handle = UINT64_C(0x0102030405060708);
    uint64_t sync_handle = UINT64_C(0x1112131415161718);
    int32_t attribute = INT32_C(0x12345678);
    uint64_t decoded_value = 0;
    uint32_t decoded_result = 0;
    uint64_t value_bits = UINT64_C(0x8877665544332211);
    uint32_t result_bits = UINT32_C(0xA1B2C3D4);

    check(input_bytes == 20u,
        "eglGetSyncAttrib input record is exactly twenty bytes");
    check(output_bytes == 12u,
        "eglGetSyncAttrib packed result is twelve bytes");

    memset(input_storage, 0xCC, sizeof(input_storage));
    write_input(unaligned_input, display_handle, sync_handle, attribute);
    memset(unaligned_input + input_bytes, 0x5A,
        sizeof(input_storage) - input_bytes - 1u);

    reset_outputs();
    check(express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes, &out_display_handle, &out_sync_handle,
              &out_attribute),
        "eglGetSyncAttrib decodes an unaligned exact-size input record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle && out_attribute == attribute,
        "eglGetSyncAttrib preserves display/sync/attribute field order");

    reset_outputs();
    check(express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              sizeof(input_storage) - 1u, &out_display_handle,
              &out_sync_handle, &out_attribute),
        "eglGetSyncAttrib ignores bytes after the fixed input record");
    check(out_display_handle == display_handle &&
              out_sync_handle == sync_handle && out_attribute == attribute,
        "input descriptor tail does not alter decoded fields");

    display_handle = UINT64_MAX;
    sync_handle = UINT64_C(0x8000000000000000);
    attribute = INT32_MIN;
    write_input(unaligned_input, display_handle, sync_handle, attribute);
    reset_outputs();
    check(express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes, &out_display_handle, &out_sync_handle,
              &out_attribute),
        "eglGetSyncAttrib accepts full-width handle and signed attribute boundaries");
    check(out_display_handle == UINT64_MAX &&
              out_sync_handle == UINT64_C(0x8000000000000000) &&
              out_attribute == INT32_MIN,
        "eglGetSyncAttrib preserves handle bits and INT32_MIN attribute");

    attribute = INT32_MAX;
    write_input(unaligned_input, display_handle, sync_handle, attribute);
    reset_outputs();
    check(express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes, &out_display_handle, &out_sync_handle,
              &out_attribute),
        "eglGetSyncAttrib accepts INT32_MAX attribute");
    check(out_attribute == INT32_MAX,
        "eglGetSyncAttrib preserves INT32_MAX attribute");

    write_input(unaligned_input, 0, 0, 0);
    reset_outputs();
    check(express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes, &out_display_handle, &out_sync_handle,
              &out_attribute),
        "eglGetSyncAttrib accepts zero handles and attribute");
    check(outputs_cleared(),
        "eglGetSyncAttrib preserves zero-valued input fields");

    reset_outputs();
    check(!express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes - 1u, &out_display_handle, &out_sync_handle,
              &out_attribute),
        "eglGetSyncAttrib rejects a one-byte truncated input record");
    check(outputs_cleared(),
        "eglGetSyncAttrib clears outputs after input truncation");

    reset_outputs();
    check(!express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              16u, &out_display_handle, &out_sync_handle, &out_attribute),
        "eglGetSyncAttrib rejects input truncated before attribute");
    check(outputs_cleared(),
        "eglGetSyncAttrib clears outputs after short input");

    reset_outputs();
    check(!express_gpu_egl_get_sync_attrib_payload_decode(NULL, input_bytes,
              &out_display_handle, &out_sync_handle, &out_attribute),
        "eglGetSyncAttrib rejects null input");
    check(outputs_cleared(),
        "eglGetSyncAttrib clears outputs after null input");

    reset_outputs();
    check(!express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes, NULL, &out_sync_handle, &out_attribute),
        "eglGetSyncAttrib rejects a missing display output");
    check(out_sync_handle == 0 && out_attribute == 0,
        "eglGetSyncAttrib clears supplied outputs when display output is missing");

    reset_outputs();
    check(!express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes, &out_display_handle, NULL, &out_attribute),
        "eglGetSyncAttrib rejects a missing sync output");
    check(out_display_handle == 0 && out_attribute == 0,
        "eglGetSyncAttrib clears supplied outputs when sync output is missing");

    reset_outputs();
    check(!express_gpu_egl_get_sync_attrib_payload_decode(unaligned_input,
              input_bytes, &out_display_handle, &out_sync_handle, NULL),
        "eglGetSyncAttrib rejects a missing attribute output");
    check(out_display_handle == 0 && out_sync_handle == 0,
        "eglGetSyncAttrib clears supplied outputs when attribute output is missing");

    memset(output_storage, 0xCC, sizeof(output_storage));
    check(express_gpu_egl_get_sync_attrib_result_encode(value_bits,
              result_bits, unaligned_output, output_bytes),
        "eglGetSyncAttrib encodes an unaligned exact-size result");
    memcpy(&decoded_value, unaligned_output, sizeof(decoded_value));
    memcpy(&decoded_result, unaligned_output + 8u, sizeof(decoded_result));
    check(decoded_value == value_bits && decoded_result == result_bits,
        "eglGetSyncAttrib preserves packed value and EGLBoolean result order");

    memset(output_storage, 0xCC, sizeof(output_storage));
    check(express_gpu_egl_get_sync_attrib_result_encode(value_bits,
              result_bits, unaligned_output, sizeof(output_storage) - 1u),
        "eglGetSyncAttrib accepts extra output descriptor capacity");
    memcpy(&decoded_value, unaligned_output, sizeof(decoded_value));
    memcpy(&decoded_result, unaligned_output + 8u, sizeof(decoded_result));
    check(decoded_value == value_bits && decoded_result == result_bits,
        "extra output capacity does not change the fixed packed result");

    memset(output_storage, 0xCC, sizeof(output_storage));
    check(!express_gpu_egl_get_sync_attrib_result_encode(value_bits,
              result_bits, unaligned_output, output_bytes - 1u),
        "eglGetSyncAttrib rejects a one-byte-short output buffer");
    check(unaligned_output[0] == 0xCC && unaligned_output[output_bytes - 2u] == 0xCC,
        "eglGetSyncAttrib leaves the output untouched after capacity rejection");

    check(!express_gpu_egl_get_sync_attrib_result_encode(value_bits,
              result_bits, NULL, output_bytes),
        "eglGetSyncAttrib rejects null output storage");

    if (failures != 0) {
        fprintf(stderr, "%d/%d eglGetSyncAttrib contract checks failed\n",
            failures, checks);
        return 1;
    }

    printf("bounded eglGetSyncAttrib payload contract: %d checks passed\n",
        checks);
    return 0;
}

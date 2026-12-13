#include "express-gpu/express_gpu_gl_graphic_buffer_data_payload.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int checks;
static int failures;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void write_record(unsigned char *payload, uint64_t context,
    uint64_t buffer_id, int32_t width, int32_t height,
    int32_t buffer_length, int32_t row_byte_length, int32_t stride)
{
    size_t offset = 0;
    memcpy(payload + offset, &context, sizeof(context));
    offset += sizeof(context);
    memcpy(payload + offset, &buffer_id, sizeof(buffer_id));
    offset += sizeof(buffer_id);
    memcpy(payload + offset, &width, sizeof(width));
    offset += sizeof(width);
    memcpy(payload + offset, &height, sizeof(height));
    offset += sizeof(height);
    memcpy(payload + offset, &buffer_length, sizeof(buffer_length));
    offset += sizeof(buffer_length);
    memcpy(payload + offset, &row_byte_length, sizeof(row_byte_length));
    offset += sizeof(row_byte_length);
    memcpy(payload + offset, &stride, sizeof(stride));
}

int main(void)
{
    const size_t header_bytes =
        EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_BYTES;
    unsigned char storage[
        EXPRESS_GPU_GL_GRAPHIC_BUFFER_DATA_PAYLOAD_BYTES + 8u];
    unsigned char *unaligned = storage + 1;
    uint64_t context = UINT64_C(0x8123456789ABCDEF);
    uint64_t buffer_id = UINT64_C(0xFEDCBA9876543210);
    uint64_t out_context = UINT64_MAX;
    uint64_t out_buffer_id = UINT64_MAX;
    int32_t width = 10, height = 3, buffer_length = 136;
    int32_t row_byte_length = 40, stride = 4;
    int32_t out_width = -1, out_height = -1, out_buffer_length = -1;
    int32_t out_row_byte_length = -1, out_stride = -1;
    size_t mapped_bytes = 0, guest_output_bytes = 0;
    int ok;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, context, buffer_id, width, height,
        buffer_length, row_byte_length, stride);

    check(header_bytes == 36u,
        "glReadGraphicBuffer uses the shared 36-byte header");
    ok = express_gpu_gl_graphic_buffer_data_payload_layout(unaligned,
        header_bytes, &out_context, &out_buffer_id, &out_width, &out_height,
        &out_buffer_length, &out_row_byte_length, &out_stride);
    check(ok, "readback header decodes from an unaligned exact-size record");
    check(out_context == context && out_buffer_id == buffer_id &&
        out_width == width && out_height == height &&
        out_buffer_length == buffer_length &&
        out_row_byte_length == row_byte_length && out_stride == stride,
        "readback header preserves all seven fields");

    ok = express_gpu_gl_graphic_buffer_data_sizes(width, height, buffer_length,
        row_byte_length, stride, 136u, &mapped_bytes, &guest_output_bytes);
    check(ok && mapped_bytes == 120u && guest_output_bytes == 136u,
        "padded readback validates mapped rows and final guest output extent");

    mapped_bytes = guest_output_bytes = 99u;
    check(!express_gpu_gl_graphic_buffer_data_sizes(width, height, buffer_length,
        row_byte_length, stride, 135u, &mapped_bytes, &guest_output_bytes),
        "readback rejects an output allocation one byte too small");
    check(mapped_bytes == 0 && guest_output_bytes == 0,
        "readback extents clear on insufficient output capacity");

    mapped_bytes = guest_output_bytes = 0;
    ok = express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, 64, 4,
        192u, &mapped_bytes, &guest_output_bytes);
    check(ok && mapped_bytes == 192u && guest_output_bytes == 192u,
        "unpadded readback uses equal mapped and guest output extents");

    check(!express_gpu_gl_graphic_buffer_data_sizes(10, 3, 120, 40, 4,
        136u, &mapped_bytes, &guest_output_bytes),
        "readback rejects buffer length shorter than padded guest output");
    check(!express_gpu_gl_graphic_buffer_data_sizes(10, 3, 136, 40, 0,
        136u, &mapped_bytes, &guest_output_bytes),
        "readback rejects zero stride before legacy modulo");
    check(!express_gpu_gl_graphic_buffer_data_sizes(10, 0, 136, 40, 4,
        136u, &mapped_bytes, &guest_output_bytes),
        "readback rejects zero height before legacy arithmetic");
    check(!express_gpu_gl_graphic_buffer_data_sizes(INT32_MAX, INT32_MAX,
        INT32_MAX, INT32_MAX, 1, (size_t)-1, &mapped_bytes,
        &guest_output_bytes),
        "readback rejects overflowing mapped and output extents");

    if (failures != 0) {
        fprintf(stderr, "%d/%d glReadGraphicBuffer checks failed\n",
            failures, checks);
        return 1;
    }
    printf("bounded glReadGraphicBuffer contract: %d checks passed\n",
        checks);
    return 0;
}
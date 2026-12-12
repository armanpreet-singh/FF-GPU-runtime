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
#define WRITE_FIELD(value) do { \
    memcpy(payload + offset, &(value), sizeof(value)); \
    offset += sizeof(value); \
} while (0)
    WRITE_FIELD(context);
    WRITE_FIELD(buffer_id);
    WRITE_FIELD(width);
    WRITE_FIELD(height);
    WRITE_FIELD(buffer_length);
    WRITE_FIELD(row_byte_length);
    WRITE_FIELD(stride);
#undef WRITE_FIELD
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
    int32_t width = 10;
    int32_t height = 3;
    int32_t buffer_length = 136;
    int32_t row_byte_length = 40;
    int32_t stride = 4;
    uint64_t out_context = UINT64_MAX;
    uint64_t out_buffer_id = UINT64_MAX;
    int32_t out_width = -1, out_height = -1, out_buffer_length = -1;
    int32_t out_row_byte_length = -1, out_stride = -1;
    size_t mapped = 0, source = 0;
    int ok;

    memset(storage, 0xA5, sizeof(storage));
    write_record(unaligned, context, buffer_id, width, height,
        buffer_length, row_byte_length, stride);
    memset(unaligned + header_bytes, 0x5A,
        sizeof(storage) - header_bytes - 1u);

    check(header_bytes == 36u, "header is exactly 36 bytes");
    ok = express_gpu_gl_graphic_buffer_data_payload_layout(unaligned,
        header_bytes, &out_context, &out_buffer_id, &out_width, &out_height,
        &out_buffer_length, &out_row_byte_length, &out_stride);
    check(ok, "decoder accepts unaligned exact-size header");
    check(out_context == context && out_buffer_id == buffer_id &&
        out_width == width && out_height == height &&
        out_buffer_length == buffer_length &&
        out_row_byte_length == row_byte_length && out_stride == stride,
        "decoder preserves all seven fields and their order");

    ok = express_gpu_gl_graphic_buffer_data_payload_layout(unaligned,
        sizeof(storage) - 1u, &out_context, &out_buffer_id, &out_width,
        &out_height, &out_buffer_length, &out_row_byte_length, &out_stride);
    check(ok, "decoder accepts descriptor capacity beyond the fixed header");
    check(out_context == context && out_buffer_id == buffer_id,
        "descriptor tail does not change decoded handle fields");

    out_context = UINT64_MAX;
    out_buffer_id = UINT64_MAX;
    out_width = out_height = out_buffer_length = -1;
    out_row_byte_length = out_stride = -1;
    check(!express_gpu_gl_graphic_buffer_data_payload_layout(unaligned,
        header_bytes - 1u, &out_context, &out_buffer_id, &out_width,
        &out_height, &out_buffer_length, &out_row_byte_length, &out_stride),
        "decoder rejects truncated header");
    check(out_context == 0 && out_buffer_id == 0 && out_width == 0 &&
        out_height == 0 && out_buffer_length == 0 &&
        out_row_byte_length == 0 && out_stride == 0,
        "decoder clears every output after truncation");

    out_context = UINT64_MAX;
    out_buffer_id = UINT64_MAX;
    out_width = out_height = out_buffer_length = -1;
    out_row_byte_length = out_stride = -1;
    check(!express_gpu_gl_graphic_buffer_data_payload_layout(NULL,
        header_bytes, &out_context, &out_buffer_id, &out_width, &out_height,
        &out_buffer_length, &out_row_byte_length, &out_stride),
        "decoder rejects null input");
    check(out_context == 0 && out_buffer_id == 0 && out_width == 0 &&
        out_height == 0 && out_buffer_length == 0 &&
        out_row_byte_length == 0 && out_stride == 0,
        "decoder clears every output after null input");

    out_context = UINT64_MAX;
    out_buffer_id = UINT64_MAX;
    out_width = out_height = out_buffer_length = -1;
    out_row_byte_length = out_stride = -1;
    check(!express_gpu_gl_graphic_buffer_data_payload_layout(unaligned,
        header_bytes, &out_context, &out_buffer_id, &out_width, NULL,
        &out_buffer_length, &out_row_byte_length, &out_stride),
        "decoder rejects a missing output pointer");
    check(out_context == 0 && out_buffer_id == 0 && out_width == 0 &&
        out_buffer_length == 0 && out_row_byte_length == 0 && out_stride == 0,
        "decoder clears all supplied outputs when an output pointer is missing");

    mapped = source = 99u;
    ok = express_gpu_gl_graphic_buffer_data_sizes(10, 3, 136, 40, 4,
        136u, &mapped, &source);
    check(ok && mapped == 120u && source == 136u,
        "padded rows validate the full final guest read extent");

    mapped = source = 99u;
    check(!express_gpu_gl_graphic_buffer_data_sizes(10, 3, 120, 40, 4,
        136u, &mapped, &source),
        "padded rows reject a header buffer length shorter than guest reads");
    check(mapped == 0 && source == 0,
        "size outputs are cleared after invalid padded-row length");

    check(express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, 64, 4,
        192u, &mapped, &source) && mapped == 192u && source == 192u,
        "unpadded rows preserve equal mapped and source extents");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, 64, 0,
        192u, &mapped, &source), "zero stride is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(0, 3, 192, 64, 4,
        192u, &mapped, &source), "zero width is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 0, 192, 64, 4,
        192u, &mapped, &source), "zero height is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, 0, 4,
        192u, &mapped, &source), "zero row pitch is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, 64, -4,
        192u, &mapped, &source), "negative stride is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(-16, 3, 192, 64, 4,
        192u, &mapped, &source), "negative width is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, -3, 192, 64, 4,
        192u, &mapped, &source), "negative height is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, -192, 64, 4,
        192u, &mapped, &source), "negative buffer length is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, -64, 4,
        192u, &mapped, &source), "negative row pitch is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, 15, 4,
        192u, &mapped, &source), "row pitch smaller than width is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(2000000000, 1,
        INT32_MAX, 2000000000, 1500000000, (size_t)-1, &mapped, &source),
        "stride padding that exceeds the signed legacy width is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, 192, 64, 4,
        191u, &mapped, &source), "guest allocation shorter than source reads is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(16, 3, 191, 64, 4,
        192u, &mapped, &source), "header buffer length shorter than mapped bytes is rejected");
    check(!express_gpu_gl_graphic_buffer_data_sizes(INT32_MAX, INT32_MAX,
        INT32_MAX, INT32_MAX, 1, (size_t)-1, &mapped, &source),
        "signed multiplication overflow is rejected");

    if (failures != 0) {
        fprintf(stderr, "%d/%d graphic-buffer payload checks failed\n",
            failures, checks);
        return 1;
    }
    printf("bounded glGraphicBufferData payload contract: %d checks passed\n",
        checks);
    return 0;
}

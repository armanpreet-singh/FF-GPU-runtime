#include "express-gpu/express_gpu_gl_query_output.h"
#include <stdint.h>
#include <stdio.h>
static int checks, failures;
static void check(int condition, const char *message) {
    ++checks;
    if (!condition) { ++failures; fprintf(stderr, "FAIL: %s\n", message); }
}
int main(void) {
    size_t required = 99;
    const size_t binary_prefix = sizeof(int32_t) + sizeof(uint32_t);
    const size_t length_prefix = sizeof(int32_t);

    check(express_gpu_gl_query_output_bytes(8, 12, 20, &required),
          "metadata plus requested string capacity is accepted");
    check(required == 20, "required size includes fixed header");
    check(express_gpu_gl_query_output_bytes(0, 12, 12, &required),
          "zero-length variable output is accepted when header fits");
    check(required == 12, "zero-length output still reserves metadata");
    check(!express_gpu_gl_query_output_bytes(8, 12, 19, &required),
          "short result descriptor is rejected");
    check(required == 0, "rejected descriptor clears required size");
    check(!express_gpu_gl_query_output_bytes(-1, 4, 16, &required),
          "negative GL buffer size is rejected");
    check(!express_gpu_gl_query_output_bytes(1, SIZE_MAX, SIZE_MAX, &required),
          "fixed header plus variable result overflow is rejected");
    check(!express_gpu_gl_query_output_bytes(1, 4, 5, NULL),
          "missing result-size output pointer is rejected");

    check(express_gpu_gl_query_output_bytes(256, binary_prefix,
          binary_prefix + 256, &required),
          "program-binary capacity includes length and format metadata");
    check(required == binary_prefix + 256,
          "program-binary result size is exact");
    check(!express_gpu_gl_query_output_bytes(256, binary_prefix,
          binary_prefix + 255, &required),
          "truncated program-binary output is rejected");
    check(express_gpu_gl_query_output_bytes(64, length_prefix,
          length_prefix + 64, &required),
          "shader-source capacity includes length metadata");
    check(required == length_prefix + 64,
          "shader-source result size is exact");
    check(express_gpu_gl_query_output_bytes(0, length_prefix,
          length_prefix, &required) && required == length_prefix,
          "empty pipeline info log still reserves length metadata");
    check(!express_gpu_gl_query_output_bytes(0, length_prefix,
          length_prefix - 1, &required),
          "short pipeline log header is rejected");

    if (failures != 0) {
        fprintf(stderr, "%d/%d GL query-output checks failed\n", failures, checks);
        return 1;
    }
    printf("bounded GL query-output contract: %d checks passed\n", checks);
    return 0;
}

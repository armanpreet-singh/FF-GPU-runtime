#include "express-gpu/express_gpu_gl_fixed_query.h"
#include "glad/glad.h"
#include <stdint.h>
#include <stdio.h>
static int checks, failures;
static void check(int ok, const char *message) {
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", message); }
}
static void query_cases(void) {
    size_t bytes = 99;
    check(express_gpu_gl_fixed_query_output_bytes(GL_MODELVIEW_MATRIX, 4, 64, &bytes) && bytes == 64,
        "matrix result accepts exact 16-element capacity");
    check(!express_gpu_gl_fixed_query_output_bytes(GL_MODELVIEW_MATRIX, 4, 63, &bytes) && bytes == 0,
        "matrix result rejects truncated capacity");
    check(express_gpu_gl_fixed_query_output_bytes(GL_CURRENT_COLOR, 4, 20, &bytes) && bytes == 16,
        "four-component vector excludes unused descriptor tail");
    check(!express_gpu_gl_fixed_query_output_bytes(GL_CURRENT_COLOR, 4, 15, &bytes) && bytes == 0,
        "four-component vector rejects short capacity");
    check(express_gpu_gl_fixed_query_output_bytes(GL_CURRENT_NORMAL, 4, 12, &bytes) && bytes == 12,
        "current normal uses three components");
    check(!express_gpu_gl_fixed_query_output_bytes(GL_CURRENT_NORMAL, 4, 11, &bytes) && bytes == 0,
        "current normal rejects truncated three-component capacity");
    check(express_gpu_gl_fixed_query_output_bytes(GL_DEPTH_RANGE, 4, 8, &bytes) && bytes == 8,
        "depth range uses two components");
    check(!express_gpu_gl_fixed_query_output_bytes(GL_DEPTH_RANGE, 4, 7, &bytes) && bytes == 0,
        "depth range rejects truncated two-component capacity");
    check(express_gpu_gl_fixed_query_output_bytes(GL_SPOT_DIRECTION, 4, 12, &bytes) && bytes == 12,
        "spot direction uses three components");
    check(express_gpu_gl_fixed_query_output_bytes(GL_OBJECT_PLANE, 4, 16, &bytes) && bytes == 16,
        "generic object plane uses four components");
    check(express_gpu_gl_fixed_query_output_bytes(GL_TEXTURE_BORDER_COLOR, 4, 16, &bytes) && bytes == 16,
        "texture border color uses four components");
    check(express_gpu_gl_fixed_query_output_bytes(GL_COLOR_INDEXES, 4, 12, &bytes) && bytes == 12,
        "generic color indexes uses three components");
    check(express_gpu_gl_fixed_query_output_bytes(GL_CURRENT_INDEX, 4, 4, &bytes) && bytes == 4,
        "scalar query accepts one element");
    check(!express_gpu_gl_fixed_query_output_bytes(0xdeadbeefU, 4, 64, &bytes) && bytes == 0,
        "unknown pname is rejected");
    check(!express_gpu_gl_fixed_query_output_bytes(GL_CURRENT_COLOR, 8, 64, &bytes) && bytes == 0,
        "unsupported element width is rejected");
    check(!express_gpu_gl_fixed_query_output_bytes(GL_CURRENT_COLOR, 4, 15, NULL),
        "missing output size pointer is rejected");
}
static void light_cases(void) {
    size_t bytes = 99;
    check(express_gpu_gl_fixed_light_query_output_bytes(GL_SPOT_DIRECTION, 4, 12, &bytes) && bytes == 12,
        "light spot direction uses three fixed values");
    check(express_gpu_gl_fixed_light_query_output_bytes(GL_POSITION, 4, 16, &bytes) && bytes == 16,
        "light position uses four fixed values");
    check(express_gpu_gl_fixed_light_query_output_bytes(GL_SPOT_CUTOFF, 4, 4, &bytes) && bytes == 4,
        "light cutoff uses one fixed value");
    check(!express_gpu_gl_fixed_light_query_output_bytes(GL_SPOT_DIRECTION, 4, 11, &bytes) && bytes == 0,
        "light vector rejects truncated capacity");
    check(!express_gpu_gl_fixed_light_query_output_bytes(GL_SHININESS, 4, 4, &bytes) && bytes == 0,
        "light query rejects a material-only pname");
}
static void material_cases(void) {
    size_t bytes = 99;
    check(express_gpu_gl_fixed_material_query_output_bytes(GL_AMBIENT_AND_DIFFUSE, 4, 16, &bytes) && bytes == 16,
        "material ambient-and-diffuse uses four values");
    check(express_gpu_gl_fixed_material_query_output_bytes(GL_COLOR_INDEXES, 4, 12, &bytes) && bytes == 12,
        "material color indexes uses three values");
    check(express_gpu_gl_fixed_material_query_output_bytes(GL_SHININESS, 4, 4, &bytes) && bytes == 4,
        "material shininess uses one value");
    check(!express_gpu_gl_fixed_material_query_output_bytes(GL_POSITION, 4, 16, &bytes) && bytes == 0,
        "material query rejects a light-only pname");
}
static void texgen_cases(void) {
    size_t bytes = 99;
    check(express_gpu_gl_fixed_texgen_query_output_bytes(GL_TEXTURE_GEN_MODE, 4, 4, &bytes) && bytes == 4,
        "texture generation mode uses one value");
    check(express_gpu_gl_fixed_texgen_query_output_bytes(GL_OBJECT_PLANE, 4, 16, &bytes) && bytes == 16,
        "object plane uses four values");
    check(!express_gpu_gl_fixed_texgen_query_output_bytes(GL_EYE_PLANE, 4, 15, &bytes) && bytes == 0,
        "eye plane rejects truncated capacity");
    check(!express_gpu_gl_fixed_texgen_query_output_bytes(GL_AMBIENT, 4, 16, &bytes) && bytes == 0,
        "texgen query rejects unrelated pname");
}
int main(void) {
    query_cases();
    light_cases();
    material_cases();
    texgen_cases();
    if (failures) {
        fprintf(stderr, "%d/%d fixed GL query checks failed\n", failures, checks);
        return 1;
    }
    printf("%d fixed GL query checks passed\n", checks);
    return 0;
}

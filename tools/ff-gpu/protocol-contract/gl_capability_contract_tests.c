#include "express-gpu/express_gpu_gl_capabilities.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", name);
        ++failures;
    }
}

static void expect_version(
    const char *value,
    int expected_result,
    uint32_t expected_major,
    uint32_t expected_minor,
    const char *name)
{
    uint32_t major = 777u;
    uint32_t minor = 888u;
    int result = express_gpu_gl_parse_version(value, &major, &minor);

    check(result == expected_result, name);
    if (expected_result)
    {
        check(major == expected_major, "parsed major component");
        check(minor == expected_minor, "parsed minor component");
    }
}

int main(void)
{
    Express_GPU_GL_Capabilities capabilities;

    expect_version("4.6.0 NVIDIA 560.12", 1, 4u, 6u,
                   "desktop driver version");
    expect_version("4.10 Vendor suffix", 1, 4u, 10u,
                   "multi-digit minor version");
    expect_version("OpenGL ES 3.2 V@145.0", 1, 3u, 2u,
                   "OpenGL ES prefix");
    expect_version("Vendor driver 123 build, OpenGL 4.5", 1, 4u, 5u,
                   "skip unrelated numeric tokens");
    expect_version("", 0, 0u, 0u, "empty version rejected");
    expect_version(NULL, 0, 0u, 0u, "null version rejected");
    expect_version("OpenGL 4", 0, 0u, 0u, "missing minor component rejected");
    expect_version("OpenGL 4.x", 0, 0u, 0u, "invalid minor component rejected");
    expect_version("4.6vendor", 0, 0u, 0u,
                   "missing version-token delimiter rejected");
    expect_version("42949672960.1", 0, 0u, 0u,
                   "major overflow rejected");
    expect_version("4.42949672960", 0, 0u, 0u,
                   "minor overflow rejected");

    check(express_gpu_gl_extension_name_is(
              "GL_ARB_direct_state_access", "GL_ARB_direct_state_access"),
          "exact ARB DSA token");
    check(!express_gpu_gl_extension_name_is(
              "GL_ARB_direct_state_access_extra", "GL_ARB_direct_state_access"),
          "ARB extension prefix does not match");
    check(!express_gpu_gl_extension_name_is(
              "GL_EXT_direct_state_access", "GL_ARB_direct_state_access"),
          "EXT and ARB DSA are distinct tokens");
    check(!express_gpu_gl_extension_name_is(NULL, "GL_ARB_direct_state_access"),
          "null extension rejected");
    check(!express_gpu_gl_extension_name_is("", "GL_ARB_direct_state_access"),
          "empty extension rejected");

    check(express_gpu_gl_capabilities_init(&capabilities, "4.5 Mock"),
          "capability init accepts valid version");
    express_gpu_gl_capabilities_finalize(&capabilities);
    check(capabilities.core_dsa_enabled == 1u,
          "OpenGL 4.5 core enables core DSA");
    check(capabilities.ext_dsa_enabled == 0u,
          "core DSA does not imply EXT DSA");

    check(express_gpu_gl_capabilities_init(&capabilities, "4.4 Mock"),
          "OpenGL 4.4 capability init");
    express_gpu_gl_capabilities_observe_extension(
        &capabilities, "GL_ARB_direct_state_access");
    express_gpu_gl_capabilities_finalize(&capabilities);
    check(capabilities.has_arb_direct_state_access == 1u &&
          capabilities.core_dsa_enabled == 1u,
          "ARB DSA enables the core-named entry-point path");

    check(express_gpu_gl_capabilities_init(&capabilities, "4.4 Mock"),
          "EXT-only capability init");
    express_gpu_gl_capabilities_observe_extension(
        &capabilities, "GL_EXT_direct_state_access");
    express_gpu_gl_capabilities_finalize(&capabilities);
    check(capabilities.has_ext_direct_state_access == 1u &&
          capabilities.ext_dsa_enabled == 1u,
          "EXT DSA enables the EXT entry-point path");
    check(capabilities.core_dsa_enabled == 0u,
          "EXT DSA alone does not enable core-named entry points");

    check(express_gpu_gl_capabilities_init(&capabilities, "4.4 Mock"),
          "no-DSA capability init");
    express_gpu_gl_capabilities_observe_extension(
        &capabilities, "GL_EXT_direct_state_access_extra");
    express_gpu_gl_capabilities_finalize(&capabilities);
    check(capabilities.core_dsa_enabled == 0u &&
          capabilities.ext_dsa_enabled == 0u,
          "near-match extension does not enable either path");

    check(!express_gpu_gl_capabilities_init(&capabilities, "invalid"),
          "invalid capability version rejected");
    check(capabilities.major_version == 0u &&
          capabilities.minor_version == 0u &&
          capabilities.has_arb_direct_state_access == 0u &&
          capabilities.has_ext_direct_state_access == 0u &&
          capabilities.core_dsa_enabled == 0u &&
          capabilities.ext_dsa_enabled == 0u,
          "invalid version leaves all capabilities disabled");

    {
        Express_GPU_GL_EXT_DSA_EntryPoints entrypoints = {
            1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u
        };
        uint32_t *required[] = {
            &entrypoints.texture_image_2d,
            &entrypoints.texture_image_3d,
            &entrypoints.compressed_texture_image_2d,
            &entrypoints.compressed_texture_image_3d,
            &entrypoints.vertex_attrib_offset,
            &entrypoints.vertex_attrib_i_offset,
            &entrypoints.vertex_attrib_divisor,
            &entrypoints.enable_vertex_array_attrib,
            &entrypoints.disable_vertex_array_attrib
        };
        size_t index;

        check(express_gpu_gl_ext_dsa_entrypoints_complete(&entrypoints),
              "complete EXT DSA entry-point set is accepted");
        for (index = 0; index < sizeof(required) / sizeof(required[0]); ++index)
        {
            *required[index] = 0u;
            check(!express_gpu_gl_ext_dsa_entrypoints_complete(&entrypoints),
                  "any missing renderer-used EXT DSA entry point disables the path");
            *required[index] = 1u;
        }
        check(!express_gpu_gl_ext_dsa_entrypoints_complete(NULL),
              "null EXT DSA entry-point set is rejected");
    }

    if (failures != 0)
    {
        fprintf(stderr, "%d OpenGL capability contract check(s) failed\n",
                failures);
        return 1;
    }

    puts("Host OpenGL version parsing and DSA fallback capability checks passed.");
    return 0;
}

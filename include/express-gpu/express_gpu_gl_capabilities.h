#ifndef QEMU_EXPRESS_GPU_GL_CAPABILITIES_H
#define QEMU_EXPRESS_GPU_GL_CAPABILITIES_H

/*
 * QEMU-independent interpretation of host OpenGL version and DSA extension
 * tokens. These flags describe entry-point families, not GPU selection.
 */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Express_GPU_GL_Capabilities {
    uint32_t major_version;
    uint32_t minor_version;
    uint32_t has_arb_direct_state_access;
    uint32_t has_ext_direct_state_access;
    uint32_t core_dsa_enabled;
    uint32_t ext_dsa_enabled;
} Express_GPU_GL_Capabilities;

typedef struct Express_GPU_GL_EXT_DSA_EntryPoints {
    uint32_t texture_image_2d;
    uint32_t texture_image_3d;
    uint32_t compressed_texture_image_2d;
    uint32_t compressed_texture_image_3d;
    uint32_t vertex_attrib_offset;
    uint32_t vertex_attrib_i_offset;
    uint32_t vertex_attrib_divisor;
    uint32_t enable_vertex_array_attrib;
    uint32_t disable_vertex_array_attrib;
} Express_GPU_GL_EXT_DSA_EntryPoints;

/* Accepts desktop and OpenGL ES version strings, including vendor suffixes. */
int express_gpu_gl_parse_version(
    const char *version_string,
    uint32_t *major_version,
    uint32_t *minor_version);

/* Exact, case-sensitive extension-name comparison. */
int express_gpu_gl_extension_name_is(
    const char *candidate,
    const char *expected);

/* Clears the record before parsing. Returns 1 on a valid version. */
int express_gpu_gl_capabilities_init(
    Express_GPU_GL_Capabilities *capabilities,
    const char *version_string);

/* Adds only the two DSA extension tokens understood by this host renderer. */
void express_gpu_gl_capabilities_observe_extension(
    Express_GPU_GL_Capabilities *capabilities,
    const char *extension_name);

/* Core/ARB and EXT DSA entry-point families are evaluated independently. */
void express_gpu_gl_capabilities_finalize(
    Express_GPU_GL_Capabilities *capabilities);

int express_gpu_gl_ext_dsa_entrypoints_complete(
    const Express_GPU_GL_EXT_DSA_EntryPoints *entrypoints);

#ifdef __cplusplus
}
#endif

#endif /* QEMU_EXPRESS_GPU_GL_CAPABILITIES_H */

#include "express-gpu/express_gpu_gl_capabilities.h"

#include <stddef.h>
#include <string.h>

static int ascii_digit(char value)
{
    return value >= '0' && value <= '9';
}

static int parse_component(
    const char **cursor,
    uint32_t *value)
{
    const char *position = *cursor;
    uint32_t parsed = 0;

    if (!ascii_digit(*position))
    {
        return 0;
    }

    while (ascii_digit(*position))
    {
        uint32_t digit = (uint32_t)(*position - '0');
        if (parsed > (UINT32_MAX - digit) / 10u)
        {
            return 0;
        }
        parsed = parsed * 10u + digit;
        ++position;
    }

    *cursor = position;
    *value = parsed;
    return 1;
}

int express_gpu_gl_parse_version(
    const char *version_string,
    uint32_t *major_version,
    uint32_t *minor_version)
{
    const char *position;

    if (version_string == NULL ||
        major_version == NULL ||
        minor_version == NULL)
    {
        return 0;
    }

    position = version_string;
    while (*position != '\0')
    {
        const char *candidate;
        const char *minor_start;
        const char *after_minor;
        uint32_t major = 0;
        uint32_t minor = 0;

        if (!ascii_digit(*position))
        {
            ++position;
            continue;
        }

        candidate = position;
        if (!parse_component(&candidate, &major) || *candidate != '.')
        {
            /* Skip the complete numeric token; do not re-parse a suffix of
             * an overflowing token as if it were a new version number. */
            while (ascii_digit(*position))
            {
                ++position;
            }
            continue;
        }

        minor_start = ++candidate;
        if (!parse_component(&candidate, &minor))
        {
            while (ascii_digit(*minor_start))
            {
                ++minor_start;
            }
            position = minor_start;
            continue;
        }

        after_minor = candidate;
        if (*after_minor != '\0' &&
            *after_minor != '.' &&
            *after_minor != ' ' &&
            *after_minor != '\t' &&
            *after_minor != '(' &&
            *after_minor != '-')
        {
            position = candidate;
            continue;
        }

        *major_version = major;
        *minor_version = minor;
        return 1;
    }

    return 0;
}

int express_gpu_gl_extension_name_is(
    const char *candidate,
    const char *expected)
{
    return candidate != NULL &&
           expected != NULL &&
           candidate[0] != '\0' &&
           expected[0] != '\0' &&
           strcmp(candidate, expected) == 0;
}

int express_gpu_gl_capabilities_init(
    Express_GPU_GL_Capabilities *capabilities,
    const char *version_string)
{
    if (capabilities == NULL)
    {
        return 0;
    }

    memset(capabilities, 0, sizeof(*capabilities));
    if (!express_gpu_gl_parse_version(
            version_string,
            &capabilities->major_version,
            &capabilities->minor_version))
    {
        return 0;
    }
    return 1;
}

void express_gpu_gl_capabilities_observe_extension(
    Express_GPU_GL_Capabilities *capabilities,
    const char *extension_name)
{
    if (capabilities == NULL || extension_name == NULL)
    {
        return;
    }

    if (express_gpu_gl_extension_name_is(
            extension_name, "GL_ARB_direct_state_access"))
    {
        capabilities->has_arb_direct_state_access = 1;
    }
    else if (express_gpu_gl_extension_name_is(
                 extension_name, "GL_EXT_direct_state_access"))
    {
        capabilities->has_ext_direct_state_access = 1;
    }
}

void express_gpu_gl_capabilities_finalize(
    Express_GPU_GL_Capabilities *capabilities)
{
    if (capabilities == NULL)
    {
        return;
    }

    capabilities->core_dsa_enabled =
        (capabilities->major_version > 4u ||
         (capabilities->major_version == 4u &&
          capabilities->minor_version >= 5u) ||
         capabilities->has_arb_direct_state_access != 0u) ? 1u : 0u;

    capabilities->ext_dsa_enabled =
        capabilities->has_ext_direct_state_access != 0u ? 1u : 0u;
}

int express_gpu_gl_ext_dsa_entrypoints_complete(
    const Express_GPU_GL_EXT_DSA_EntryPoints *entrypoints)
{
    return entrypoints != NULL &&
           entrypoints->texture_image_2d != 0u &&
           entrypoints->texture_image_3d != 0u &&
           entrypoints->compressed_texture_image_2d != 0u &&
           entrypoints->compressed_texture_image_3d != 0u &&
           entrypoints->vertex_attrib_offset != 0u &&
           entrypoints->vertex_attrib_i_offset != 0u &&
           entrypoints->vertex_attrib_divisor != 0u &&
           entrypoints->enable_vertex_array_attrib != 0u &&
           entrypoints->disable_vertex_array_attrib != 0u;
}

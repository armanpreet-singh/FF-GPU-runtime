#include "express-gpu/express_gpu_wgl_capabilities.h"

static int is_wgl_whitespace(char value)
{
    return value == ' ' || value == '\t' || value == '\r' ||
           value == '\n' || value == '\f' || value == '\v';
}

int express_gpu_wgl_proc_address_is_valid(uintptr_t address)
{
    return address != (uintptr_t)0 &&
           address != (uintptr_t)1 &&
           address != (uintptr_t)2 &&
           address != (uintptr_t)3 &&
           address != (uintptr_t)-1;
}

int express_gpu_wgl_extension_string_has(
    const char *extension_string,
    const char *extension_name)
{
    const char *position;

    if (extension_string == 0 || extension_name == 0 ||
        extension_name[0] == '\0')
    {
        return 0;
    }

    for (position = extension_name; *position != '\0'; ++position)
    {
        if (is_wgl_whitespace(*position))
        {
            return 0;
        }
    }

    position = extension_string;
    while (*position != '\0')
    {
        const char *token_start;
        const char *name_position;
        const char *token_position;

        while (*position != '\0' && is_wgl_whitespace(*position))
        {
            ++position;
        }
        if (*position == '\0')
        {
            break;
        }

        token_start = position;
        while (*position != '\0' && !is_wgl_whitespace(*position))
        {
            ++position;
        }

        name_position = extension_name;
        token_position = token_start;
        while (*name_position != '\0' &&
               token_position < position &&
               *name_position == *token_position)
        {
            ++name_position;
            ++token_position;
        }

        if (*name_position == '\0' && token_position == position)
        {
            return 1;
        }
    }

    return 0;
}

static int normalize_extension_state(int state)
{
    if (state == EXPRESS_GPU_WGL_CAPABILITY_PRESENT ||
        state == EXPRESS_GPU_WGL_CAPABILITY_ABSENT)
    {
        return state;
    }
    return EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
}

int express_gpu_wgl_evaluate_bootstrap(
    const Express_GPU_WGL_Bootstrap_Input *input,
    Express_GPU_WGL_Bootstrap_Result *result)
{
    int extension_string_available;

    if (input == 0 || result == 0)
    {
        return 0;
    }

    extension_string_available = input->extension_string_available == 1;

    result->pixel_format_extension_advertised =
        extension_string_available
            ? normalize_extension_state(input->pixel_format_extension_advertised)
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
    result->pbuffer_extension_advertised =
        extension_string_available
            ? normalize_extension_state(input->pbuffer_extension_advertised)
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
    result->create_context_extension_advertised =
        extension_string_available
            ? normalize_extension_state(input->create_context_extension_advertised)
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;
    result->swap_control_extension_advertised =
        extension_string_available
            ? normalize_extension_state(input->swap_control_extension_advertised)
            : EXPRESS_GPU_WGL_CAPABILITY_UNKNOWN;

    result->choose_pixel_format_entrypoint_available =
        input->choose_pixel_format_entrypoint_available == 1;
    result->pbuffer_entrypoints_complete =
        input->pbuffer_entrypoints_complete == 1;

    result->create_context_attribs_available =
        extension_string_available &&
        result->create_context_extension_advertised ==
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT &&
        input->create_context_attribs_entrypoint_available == 1;
    result->swap_control_available =
        extension_string_available &&
        result->swap_control_extension_advertised ==
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT &&
        input->swap_control_entrypoint_available == 1;

    result->startup_ready =
        extension_string_available &&
        result->pixel_format_extension_advertised ==
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT &&
        result->pbuffer_extension_advertised ==
            EXPRESS_GPU_WGL_CAPABILITY_PRESENT &&
        result->choose_pixel_format_entrypoint_available &&
        result->pbuffer_entrypoints_complete;
    result->legacy_context_fallback =
        result->startup_ready && !result->create_context_attribs_available;

    return 1;
}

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

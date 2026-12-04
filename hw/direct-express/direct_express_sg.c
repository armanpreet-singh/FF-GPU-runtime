#include "direct-express/direct_express_sg.h"

#include <stdint.h>
#include <string.h>

int direct_express_descriptor_shape_valid(
    unsigned int out_num, unsigned int in_num, int is_header)
{
    if (is_header != 0 && is_header != 1)
    {
        return 0;
    }
    if (is_header)
    {
        return out_num == 0 && in_num == 1;
    }
    return out_num > 0 && in_num == 0;
}

Direct_Express_Sg_Result direct_express_sg_total(
    const Scatter_Data *segments, size_t segment_count, size_t *total_length)
{
    size_t total = 0;

    if (segments == NULL || segment_count == 0 || total_length == NULL)
    {
        return DIRECT_EXPRESS_SG_ERROR_ARGUMENT;
    }
    for (size_t i = 0; i < segment_count; ++i)
    {
        if (segments[i].len != 0 && segments[i].data == NULL)
        {
            return DIRECT_EXPRESS_SG_ERROR_SEGMENT;
        }
        if (segments[i].len > SIZE_MAX - total)
        {
            return DIRECT_EXPRESS_SG_ERROR_OVERFLOW;
        }
        total += segments[i].len;
    }
    *total_length = total;
    return DIRECT_EXPRESS_SG_OK;
}

Direct_Express_Sg_Result direct_express_sg_copy(
    const Scatter_Data *segments, size_t segment_count, size_t start_offset,
    void *host_buffer, size_t length, int guest_to_host)
{
    size_t total_length = 0;
    size_t offset = start_offset;
    size_t host_offset = 0;
    size_t remaining = length;
    Direct_Express_Sg_Result result;

    if (guest_to_host != 0 && guest_to_host != 1)
    {
        return DIRECT_EXPRESS_SG_ERROR_ARGUMENT;
    }
    result = direct_express_sg_total(segments, segment_count, &total_length);
    if (result != DIRECT_EXPRESS_SG_OK)
    {
        return result;
    }
    if (start_offset > total_length || length > total_length - start_offset)
    {
        return DIRECT_EXPRESS_SG_ERROR_RANGE;
    }
    if (length == 0)
    {
        return DIRECT_EXPRESS_SG_OK;
    }
    if (host_buffer == NULL)
    {
        return DIRECT_EXPRESS_SG_ERROR_ARGUMENT;
    }

    for (size_t i = 0; i < segment_count && remaining != 0; ++i)
    {
        size_t available;
        size_t copy_length;

        if (segments[i].len == 0)
        {
            continue;
        }
        if (offset >= segments[i].len)
        {
            offset -= segments[i].len;
            continue;
        }
        available = segments[i].len - offset;
        copy_length = available < remaining ? available : remaining;
        if (guest_to_host)
        {
            memcpy((unsigned char *)host_buffer + host_offset,
                   segments[i].data + offset, copy_length);
        }
        else
        {
            memcpy(segments[i].data + offset,
                   (const unsigned char *)host_buffer + host_offset,
                   copy_length);
        }
        host_offset += copy_length;
        remaining -= copy_length;
        offset = 0;
    }
    return remaining == 0 ? DIRECT_EXPRESS_SG_OK
                          : DIRECT_EXPRESS_SG_ERROR_RANGE;
}

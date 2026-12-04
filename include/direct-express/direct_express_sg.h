#ifndef QEMU_DIRECT_EXPRESS_SG_H
#define QEMU_DIRECT_EXPRESS_SG_H

/* QEMU-independent helpers for the host-side Direct Express SG contract.
 * They do not establish the proprietary guest producer's ABI.
 */
#include <stddef.h>

typedef struct Scatter_Data
{
    unsigned char *data;
    size_t len;
} Scatter_Data;

typedef enum Direct_Express_Sg_Result
{
    DIRECT_EXPRESS_SG_OK = 0,
    DIRECT_EXPRESS_SG_ERROR_ARGUMENT = -1,
    DIRECT_EXPRESS_SG_ERROR_SEGMENT = -2,
    DIRECT_EXPRESS_SG_ERROR_OVERFLOW = -3,
    DIRECT_EXPRESS_SG_ERROR_RANGE = -4
} Direct_Express_Sg_Result;

int direct_express_descriptor_shape_valid(
    unsigned int out_num, unsigned int in_num, int is_header);

Direct_Express_Sg_Result direct_express_sg_total(
    const Scatter_Data *segments, size_t segment_count, size_t *total_length);

/* guest_to_host=1 reads descriptor bytes into host_buffer; 0 writes host
 * bytes to descriptor memory. Range and segment validation precede copying.
 */
Direct_Express_Sg_Result direct_express_sg_copy(
    const Scatter_Data *segments, size_t segment_count, size_t start_offset,
    void *host_buffer, size_t length, int guest_to_host);

#endif /* QEMU_DIRECT_EXPRESS_SG_H */

#ifndef QEMU_DIRECT_EXPRESS_PROTOCOL_H
#define QEMU_DIRECT_EXPRESS_PROTOCOL_H

/*
 * Host-side Express protocol definitions extracted from the inherited
 * Trinity/QEMU implementation so the expectations can be tested without
 * pulling in the QEMU and GLib headers.
 *
 * This header describes what the published host decoder expects. It does
 * NOT establish that the proprietary/unpublished guest producer uses the
 * same ABI. Do not change these definitions or claim guest compatibility
 * without the matching guest-side implementation or an end-to-end fixture.
 */

#include <stdint.h>

/* Packed function-id layout used by express_device_common.h. */
#define GET_DEVICE_ID(id) ((id) >> 32)
#define GET_FUN_ID(id) ((id) & 0xffffff)
#define FUN_NEED_SYNC(id) (((id) >> 24) & 0x1)
#define FUN_HAS_HOST_SYNC(id) (((id) >> 24) & 0x2)

/*
 * Guest-memory call metadata read by the host from the header descriptor.
 * The current host source declares this as a naturally aligned C structure:
 * seven 64-bit fields, with no packed attribute.
 */
typedef struct Direct_Express_Flag_Buf
{
    uint64_t flag;
    int64_t mem_spend_time;
    uint64_t id;
    uint64_t para_num;
    uint64_t thread_id;
    uint64_t process_id;
    uint64_t unique_id;
} Direct_Express_Flag_Buf;

#endif /* QEMU_DIRECT_EXPRESS_PROTOCOL_H */

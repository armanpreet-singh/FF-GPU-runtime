#include "direct-express/direct_express_protocol.h"

#include <cstddef>
#include <cstdint>
#include <iostream>

static_assert(sizeof(Direct_Express_Flag_Buf) == 56,
              "Host protocol metadata size changed");
static_assert(alignof(Direct_Express_Flag_Buf) == 8,
              "Host protocol metadata alignment changed");
static_assert(offsetof(Direct_Express_Flag_Buf, flag) == 0);
static_assert(offsetof(Direct_Express_Flag_Buf, mem_spend_time) == 8);
static_assert(offsetof(Direct_Express_Flag_Buf, id) == 16);
static_assert(offsetof(Direct_Express_Flag_Buf, para_num) == 24);
static_assert(offsetof(Direct_Express_Flag_Buf, thread_id) == 32);
static_assert(offsetof(Direct_Express_Flag_Buf, process_id) == 40);
static_assert(offsetof(Direct_Express_Flag_Buf, unique_id) == 48);

namespace
{
int failures = 0;

void expect_equal(const char *name, std::uint64_t actual,
                  std::uint64_t expected)
{
    if (actual != expected)
    {
        std::cerr << name << ": expected 0x" << std::hex << expected
                  << ", got 0x" << actual << std::dec << '\n';
        ++failures;
    }
}
} // namespace

int main()
{
    /*
     * Device id is the high 32 bits; the operation id is the low 24 bits.
     * Bits 24 and 25 carry flags and are deliberately excluded from GET_FUN_ID.
     */
    constexpr std::uint64_t device_id = UINT64_C(0xA1B2C3D4);
    constexpr std::uint64_t operation_id = UINT64_C(0x00654321);
    constexpr std::uint64_t encoded =
        (device_id << 32) | (UINT64_C(0x3) << 24) | operation_id;

    expect_equal("GET_DEVICE_ID", GET_DEVICE_ID(encoded), device_id);
    expect_equal("GET_FUN_ID", GET_FUN_ID(encoded), operation_id);
    expect_equal("FUN_NEED_SYNC", FUN_NEED_SYNC(encoded), 1);
    expect_equal("FUN_HAS_HOST_SYNC", FUN_HAS_HOST_SYNC(encoded), 2);

    constexpr std::uint64_t no_flags =
        (UINT64_C(2) << 32) | UINT64_C(0x00001234);
    expect_equal("GET_DEVICE_ID without flags", GET_DEVICE_ID(no_flags), 2);
    expect_equal("GET_FUN_ID without flags", GET_FUN_ID(no_flags),
                 UINT64_C(0x1234));
    expect_equal("FUN_NEED_SYNC without flags", FUN_NEED_SYNC(no_flags), 0);
    expect_equal("FUN_HAS_HOST_SYNC without flags", FUN_HAS_HOST_SYNC(no_flags),
                 0);

    Direct_Express_Flag_Buf header{};
    header.flag = UINT64_C(0x11);
    header.mem_spend_time = -7;
    header.id = encoded;
    header.para_num = 3;
    header.thread_id = 5;
    header.process_id = 7;
    header.unique_id = 9;

    expect_equal("metadata flag", header.flag, UINT64_C(0x11));
    expect_equal("metadata id", header.id, encoded);
    expect_equal("metadata para_num", header.para_num, 3);
    expect_equal("metadata thread_id", header.thread_id, 5);
    expect_equal("metadata process_id", header.process_id, 7);
    expect_equal("metadata unique_id", header.unique_id, 9);
    if (header.mem_spend_time != -7)
    {
        std::cerr << "metadata mem_spend_time: expected -7, got "
                  << header.mem_spend_time << '\n';
        ++failures;
    }

    if (failures != 0)
    {
        std::cerr << failures << " protocol contract check(s) failed\n";
        return 1;
    }

    std::cout << "Host-side Express protocol contract checks passed. "
                 "Guest-side ABI compatibility remains unverified.\n";
    return 0;
}

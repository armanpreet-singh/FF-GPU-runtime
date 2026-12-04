# Express protocol contract — host expectations and guest ABI status

**Status:** host-side contract extracted and testable; guest-side ABI is not publicly available and remains unverified.

## 1. Guest-source investigation result

The official Trinity project documentation states that the guest-side implementation is proprietary, while the public repository releases the host emulator source and guest Android system images. The upstream project website's Codebase section says this directly:

- [Trinity project Codebase documentation](https://github.com/TrinityEmulator/TrinityEmulator.github.io/blob/main/index.md)
- [Official Trinity host source repository](https://github.com/TrinityEmulator/TrinityEmulator)
- [Official Trinity README](https://github.com/TrinityEmulator/TrinityEmulator/blob/main/README.md)

The official GitHub organization currently exposes the host emulator repository, a launcher repository, an evaluation repository and the project website; no public guest-driver source repository was found. GitHub code searches for `Direct_Express_Flag_Buf`, `FUNID_eglSwapBuffers_sync` and `EXPRESS_GPU_FUN_ID` locate host-side files, not a guest-side producer.

**Conclusion:** there is no public guest-side source revision to pin. The guest producer/driver ABI cannot honestly be claimed compatible from the public artifacts. The distributed Android system image is a binary artifact, not a published driver source tree. This project will not infer the missing guest ABI from names or reverse engineer undocumented assumptions into a compatibility claim.

## 2. Host-source provenance checked

The public host source's current `main` was checked at:

- Upstream repository: [TrinityEmulator/TrinityEmulator](https://github.com/TrinityEmulator/TrinityEmulator)
- Upstream main commit: [`a570269885e296d22e58b14a4a8b100775679b9b`](https://github.com/TrinityEmulator/TrinityEmulator/commit/a570269885e296d22e58b14a4a8b100775679b9b)
- Commit date returned by GitHub: 2025-03-02

The imported host-side files relevant to the call header and function-ID decoding were compared with that upstream revision:

| File | Comparison |
| --- | --- |
| `include/direct-express/direct_express_distribute.h` | Exact blob match |
| `hw/direct-express/direct_express_distribute.c` | Exact blob match |
| `include/direct-express/express_device_common.h` | Text identical after normalizing CRLF/LF |
| `include/express-gpu/egl_trans.h` | Text identical after normalizing CRLF/LF |
| `include/express-gpu/glv3_trans.h` | Text identical after normalizing CRLF/LF |

This pins the **host-side reference snapshot** for the inspected protocol definitions. It does not pin the unavailable guest implementation.

## 3. Host-side call identifier contract

The current host macros in `include/direct-express/express_device_common.h` define the 64-bit identifier as follows:

| Bits | Host interpretation |
| --- | --- |
| 63–32 | Express device type ID |
| 31–26 | Unassigned by the inspected extraction macros |
| 25 | Host-sync flag (`FUN_HAS_HOST_SYNC` returns value `2`, not boolean `1`) |
| 24 | Synchronous-call flag (`FUN_NEED_SYNC`) |
| 23–0 | Function/operation ID (`GET_FUN_ID`) |

The registered host IDs include `EXPRESS_GPU_FUN_ID = 1` and `EXPRESS_LOG_FUN_ID = 2`. The `express-gpu` decoder then interprets its low-24-bit operation ID as EGL, GL v1/v3, cluster/batched or test operations.

These definitions are moved without semantic change into the QEMU-independent
`include/direct-express/direct_express_protocol.h` so the same macros can be
compiled and tested separately from the full QEMU build.

## 4. Host-declared guest-memory header

The host declares `Direct_Express_Flag_Buf` with these fields, in order:

| Field | Type | Host offset |
| --- | --- | ---: |
| `flag` | `uint64_t` | 0 |
| `mem_spend_time` | `int64_t` | 8 |
| `id` | `uint64_t` | 16 |
| `para_num` | `uint64_t` | 24 |
| `thread_id` | `uint64_t` | 32 |
| `process_id` | `uint64_t` | 40 |
| `unique_id` | `uint64_t` | 48 |

Under the current host's natural 64-bit structure alignment this is 56 bytes,
with 8-byte alignment and no packed attribute. The host code reads the first
call element into this declaration to obtain ID, parameter count, thread ID,
process ID and unique ID.

This table documents the **host's expected in-memory layout**. Without the
guest source or a trusted, versioned protocol specification, it is not proof
that the guest producer uses identical C types, alignment, endianness or field
order.

## 5. Descriptor and buffer handling observed in the host

The host `fill_direct_express_queue_elem()` validates the first/header element
with `in_num == 1` and `out_num == 0`. Subsequent parameter elements are
accepted only when `out_num > 0` and `in_num == 0`. The code also supports
scatter/gather segments inside these elements.

The helper names must not be read as ordinary-language direction labels:
`guest_write()` copies bytes from guest descriptor memory into a host buffer;
`guest_read()` copies bytes from a host buffer back into guest descriptor
memory. The host's actual implementation and descriptor checks should be
preserved as evidence rather than replacing them with an inferred protocol.

`Direct_Express_Call`, `Direct_Express_Queue_Elem`, `Guest_Mem` and
`Scatter_Data` include QEMU-internal pointers and queue objects. They are
host bookkeeping types, not flat guest wire structures to copy into a new
backend ABI.

## 6. Descriptor and scatter/gather contract hardening

The queue packer validates the host-side descriptor roles before allocating
payload state:

- A call header must contain exactly one `in_sg` segment and no `out_sg`
  segments.
- Each parameter descriptor must contain one or more `out_sg` segments and
  no `in_sg` segments.
- The declared parameter count is bounded by the host's existing
  `MAX_PARA_NUM` value (60).
- The header is copied into a local `Direct_Express_Flag_Buf` only after the
  full 56-byte host structure is available; a short header is rejected.
- Scatter segment pointers and lengths are checked, aggregate length addition
  is overflow-safe, and each copy range is validated before any bytes move.
  Empty segments are permitted; a non-empty segment with a null pointer is
  rejected.

The guest-to-host and host-to-guest helper directions remain unchanged. The
buffer-upload path now supplies the actual scatter count, and its direct
single-segment path is used only when the parameter is one complete segment.
Failed guest-memory/call allocations and malformed queue elements are returned
through the existing recycle path rather than being dereferenced or leaked.

These tests and checks exercise the public **host implementation** only. They
are not a packet fixture from the proprietary guest driver and do not prove
end-to-end guest/host compatibility or justify changing the wire protocol.

## 7. Versioning gap

The inspected public host tree has no explicit Express protocol version field
in `Direct_Express_Flag_Buf`, no version negotiation operation has been
identified, and the corresponding guest producer source is unavailable.
Therefore:

- No guest ABI version is pinned.
- No end-to-end guest/host structure compatibility is claimed.
- No VirtIO descriptor layout, field order or function ID will be changed
  based only on the host-side reconstruction.
- A supported ABI version must be established from source supplied by the
  upstream authors, an official versioned protocol specification, or a
  controlled end-to-end capture/test with provenance.

## 8. Automated host-contract tests

The standalone test at
[`tools/ff-gpu/protocol-contract`](../../tools/ff-gpu/protocol-contract/README.md)
compiles the extracted host header and checks:

- field offsets, size and alignment of `Direct_Express_Flag_Buf`;
- device and function ID extraction;
- the distinct return values of the sync flag macros;
- the descriptor-direction and bounded byte-copy behavior of the host
  scatter/gather helpers.

The test intentionally does not fabricate guest-side packets or claim a
guest compatibility check. A passing test means only that the extracted
host-side definitions retain their documented layout and bit semantics.

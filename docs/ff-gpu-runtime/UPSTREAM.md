# Upstream and Licensing Notes

## Source foundation

FF-GPU Runtime is a downstream project based on the public [Trinity Emulator](https://github.com/TrinityEmulator/TrinityEmulator) source tree. The imported baseline includes QEMU-derived code and Trinity-specific graphics/data-transfer components.

The root `VERSION` file in the imported snapshot reports QEMU version `5.0.50`.

The initial FF-GPU Runtime Git history starts with a snapshot import. It does not reproduce the Trinity repository's commit history. That history choice is not a claim that the imported code was authored for FF-GPU Runtime.

## Important inherited components

- `hw/direct-express` — Trinity guest/host transport component.
- `hw/express-gpu` — Trinity graphics-projection and host rendering component.
- QEMU core and device-model code.
- Third-party repositories referenced by `.gitmodules`.

Retain the original source headers, file-level copyright notices and third-party attribution. When modifying an inherited file, do not remove or rewrite its original authorship notice.

## Academic reference

The Trinity project is described in:

> Di Gao, Hao Lin, Zhenhua Li, Chengen Huang, Yunhao Liu, Feng Qian, Liangyi Gong, and Tianyin Xu. “Trinity: High-Performance Mobile Emulation through Graphics Projection.” 16th USENIX Symposium on Operating Systems Design and Implementation (OSDI 22), 2022.

Project/source: https://github.com/TrinityEmulator/TrinityEmulator

## Licensing

The imported tree contains QEMU license documents, including `LICENSE`, `COPYING` and `COPYING.LIB`, as well as source files and submodules with their own notices and terms.

Do not infer that every file, firmware image or submodule has one identical license. Before distributing a source bundle or binary:

1. Review the top-level license documents.
2. Review file-level headers for every modified or redistributed component.
3. Inventory each submodule and bundled firmware dependency.
4. Preserve required notices and source-offer or corresponding-source obligations.
5. Record any new dependency and verify license compatibility.

This document is project provenance guidance, not legal advice and not a substitute for a complete file-level license audit.

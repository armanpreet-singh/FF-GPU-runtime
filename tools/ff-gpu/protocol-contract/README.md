# FF-GPU Express protocol contract checks

This standalone C++20 test target validates selected **host-side expectations**
from the imported Trinity/QEMU Express implementation without depending on
QEMU, GLib, OpenGL or Vulkan build dependencies.

It checks:

- the packed function-id extraction macros: device id (high 32 bits), function
  id (low 24 bits), and the two flag bits at positions 24 and 25;
- the current host declaration of `Direct_Express_Flag_Buf`: seven 64-bit
  fields, 56-byte size, 8-byte alignment and the field offsets.

## Build and run on Windows

From the repository root in a Visual Studio developer PowerShell:

```powershell
cmake -S tools/ff-gpu/protocol-contract -B build/ff-gpu-protocol-contract -A x64
cmake --build build/ff-gpu-protocol-contract --config Release
ctest --test-dir build/ff-gpu-protocol-contract -C Release --output-on-failure
```

## Important compatibility limit

The Trinity project documentation says the guest-side implementation is
proprietary and is not part of the public host source release. Consequently,
these tests validate only the imported host's declared expectations. They do
**not** prove that an Android guest producer writes this exact structure,
uses the same descriptor conventions, or implements the same operation IDs.
No guest ABI version or protocol negotiation mechanism is available to pin
from the public source. Do not change the guest/host protocol or claim
end-to-end compatibility based on this test alone.

See [the source and ABI investigation](../../../docs/ff-gpu-runtime/PROTOCOL_CONTRACT.md).

# FF-GPU LUID-bound Vulkan validation runner

This opt-in Python runner connects the consolidated host inventory and Chunk 32 readiness report to the existing standalone Vulkan logical-device probe. It does not select a GPU for QEMU.

## Build the standalone probe

From Visual Studio 2022 Developer PowerShell at the repository root (vcpkg must be configured):

~~~powershell
cmake -S tools/ff-gpu/vulkan-probe -B build/ff-gpu-vulkan-probe -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/ff-gpu-vulkan-probe --config Release
~~~

## Capture inventory and prepare readiness

Capture DXGI, Vulkan and WGL JSON reports, then assemble them using tools/ff-gpu/host-inventory/README.md. Use one exact adapter LUID from that inventory to create the readiness report:

~~~powershell
python tools/ff-gpu/selection-readiness/evaluate_selection.py --inventory ff-gpu-host-inventory.json --backend vulkan --prefer-render-luid 0x00000001:0x00000002 --output ff-gpu-selection-readiness.json
~~~

Replace the example LUID with a real LUID from the captured inventory. The runner rejects a readiness report if it was generated from different inventory bytes or if the evaluator did not mark the requested candidate ready.

## Run the LUID-bound device-creation test

~~~powershell
python tools/ff-gpu/vulkan-validation/run_selected_probe.py --inventory ff-gpu-host-inventory.json --readiness ff-gpu-selection-readiness.json --probe .\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --output ff-gpu-vulkan-device-validation.json
~~~

Exit code 0 requires a successful probe process, valid JSON, Vulkan availability, the same requested and returned LUID, one matching selected-device record, matching vendor/device IDs, a graphics queue, and logical-device creation with VkResult 0. A timeout or failed probe still writes a JSON report with captured output and failed checks. The timeout defaults to 120 seconds and is bounded to 1–600 seconds.

The executable is called with an argument array and no shell. The report includes SHA-256 hashes for the input inventory, readiness report and probe executable, plus stdout/stderr and the exact verification checks.

## What success does and does not prove

Success establishes that the standalone Vulkan probe created and retrieved a graphics queue from the physical device matching the requested Windows LUID on the machine where it ran. It does not make that device the QEMU renderer; no QEMU renderer switch, WGL affinity call, frame rendering, swapchain presentation or display routing is performed by this wrapper. Presentation-adapter identity remains unresolved.

CI uses a mocked process response to verify orchestration and failure handling. It does not execute Vulkan or certify a physical GPU. Run the command on physical Windows laptops with their installed vendor drivers for Intel, AMD and NVIDIA coverage.

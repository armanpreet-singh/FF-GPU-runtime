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

## LUID-bound Win32 presentation validation runner

After capturing the host inventory and creating a candidate-ready Vulkan readiness report (instructions above), invoke the native Win32 presentation probe through the provenance-checking wrapper:

~~~powershell
python tools/ff-gpu/vulkan-validation/run_present_probe.py --inventory ff-gpu-host-inventory.json --readiness ff-gpu-selection-readiness.json --probe .\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-present-probe.exe --output ff-gpu-vulkan-presentation-validation.json
~~~

The wrapper requires the exact inventory SHA-256 stored in the readiness file and an explicit LUID. It checks the native probe's returned LUID and vendor/device IDs, surface/swapchain creation, submitted/presented frame flags, both queue-family indices, swapchain image count and extent, clear method, VkResult and process exit status. It records SHA-256 provenance, stdout/stderr, timeout information and each verification result in JSON.

Success means the standalone probe reported a successful Vulkan clear/submit/present path to its Win32 surface and the presentation queue became idle. It does not prove a human-visible frame on the intended monitor, physical MUX wiring, presentation-adapter identity or QEMU renderer integration. The report intentionally keeps visual verification false and display routing unresolved. CI mocks the native process; run on real Windows laptops for physical driver/display evidence.


## Cross-report Vulkan evidence pack (Chunk 35)

After running both standalone validation runners, join their outputs with the exact inventory and readiness files used for those captures:

~~~powershell
python tools/ff-gpu/vulkan-validation/assemble_evidence_pack.py --inventory ff-gpu-host-inventory.json --readiness ff-gpu-selection-readiness.json --device-validation ff-gpu-vulkan-device-validation.json --presentation-validation ff-gpu-vulkan-presentation-validation.json --output ff-gpu-vulkan-evidence-pack.json
~~~

The aggregator checks the inventory and readiness schemas, byte-exact inventory/readiness SHA-256 provenance, common adapter LUID, PCI vendor/device identity, the device runner's verified selected-device checks, the presentation runner's surface/swapchain/submit/present checks, and consistency between the presentation probe payload and its summary metadata. It requires both input runner reports to retain the non-claim flags for QEMU selection, human-visible output and physical display routing.

Exit code 0 means the two standalone API evidence reports are internally consistent and successful. Exit code 1 writes a report with failed checks when evidence is incomplete or inconsistent. Exit code 2 indicates an unreadable or invalid input or output error. The output includes all four input SHA-256 values, per-check results, the graphics/present queue-family indices and clear method.

These are separate probe captures linked by common inventory/readiness hashes and adapter identity. The aggregator does not claim they ran in the same process/session or workload. A successful Vulkan present call is not human-visible-output verification, display-route identification or QEMU renderer integration. CI tests use synthetic report fixtures and do not execute a physical GPU or display. The Windows Python workflow passed compileall, the existing 10 host-inventory, 9 matcher and 16 readiness tests, and all 48 combined Vulkan validation tests (including 16 new evidence-pack tests) in [run 47265703454](https://github.com/armanpreet-singh/FF-GPU-runtime/actions/runs/47265703454).

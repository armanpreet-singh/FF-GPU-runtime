# FF-GPU host graphics inventory assembler

This standard-library Python tool combines the existing DXGI adapter, Vulkan physical-device and WGL capability probe reports into one provenance-aware JSON report.

## Capture the source reports

Build and run the DXGI probe:

~~~powershell
cmake -S tools/ff-gpu/adapter-probe -B build/ff-gpu-adapter-probe -A x64
cmake --build build/ff-gpu-adapter-probe --config Release
.\build\ff-gpu-adapter-probe\Release\ff-gpu-adapter-probe.exe --json |
    Set-Content -Encoding utf8 dxgi-report.json
~~~

Build and run the Vulkan probe (requires vcpkg and the Vulkan setup described in the Vulkan probe README):

~~~powershell
cmake -S tools/ff-gpu/vulkan-probe -B build/ff-gpu-vulkan-probe -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build/ff-gpu-vulkan-probe --config Release
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --json |
    Set-Content -Encoding utf8 vulkan-report.json
~~~

Build and run the WGL capability probe:

~~~powershell
cmake -S tools/ff-gpu/wgl-capability-probe -B build/ff-gpu-wgl-capability-probe -A x64
cmake --build build/ff-gpu-wgl-capability-probe --config Release
.\build\ff-gpu-wgl-capability-probe\Release\ff-gpu-wgl-capability-probe.exe --json |
    Set-Content -Encoding utf8 wgl-report.json
~~~

## Assemble

Run from the repository root:

~~~powershell
python tools/ff-gpu/host-inventory/assemble_host_report.py --dxgi dxgi-report.json --vulkan vulkan-report.json --wgl wgl-report.json --output ff-gpu-host-inventory.json
~~~

The report records SHA-256 hashes and source filenames for each input, UTC assembly time, full DXGI/Vulkan device records, exact LUID correlations, all unmatched/ambiguous/conflicting records, WGL context identity/capability state, and DXGI attached-output counts.

## Interpretation

- DXGI/Vulkan correlation is accepted only on a unique exact adapter LUID plus matching vendor/device IDs. The assembler invokes the existing matcher; no display name, vendor-only or enumeration-index fallback is introduced.
- dxgi_output_inventory is only an inventory of DXGI output attachment counts. It is not a mapping of the emulator HWND to the monitor or presentation adapter.
- The GL vendor/renderer strings stay attached to the default WGL context and are not joined to a DXGI adapter by name. Its render-adapter LUID remains null.
- An unavailable WGL extension string preserves affinity capability as JSON null (unknown); it is not converted to false.
- The report always leaves emulator_render_adapter_luid and emulator_presentation_adapter_luid null. An exact DXGI/Vulkan match proves API identity correlation only, not QEMU renderer selection, rendering or presentation.

## Tests

~~~powershell
python -m unittest discover -s tools/ff-gpu/host-inventory/tests -v
~~~

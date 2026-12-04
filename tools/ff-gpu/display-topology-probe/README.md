# FF-GPU Windows display topology probe

A Windows-only C++20 diagnostic that captures the active desktop source-to-target display paths with the Windows Connecting and Configuring Displays (CCD) APIs.

## Build

From Visual Studio 2022 Developer PowerShell at the repository root:

~~~powershell
cmake -S tools/ff-gpu/display-topology-probe -B build/ff-gpu-display-topology-probe -A x64
cmake --build build/ff-gpu-display-topology-probe --config Release
~~~

## Run

~~~powershell
.\\build\\ff-gpu-display-topology-probe\\Release\\ff-gpu-display-topology-probe.exe --json |
    Set-Content -Encoding utf8 display-topology-report.json
~~~

Run this from the interactive Windows desktop session whose topology is being captured. The probe calls `GetDisplayConfigBufferSizes` and `QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)`; if topology changes between the size query and capture, it retries the buffer allocation. It then calls `DisplayConfigGetDeviceInfo` for source names, target names and adapter device paths.

The version-1 JSON includes each active path's source adapter LUID and source ID, source GDI device name, target adapter LUID and target ID, monitor friendly name/device path, output technology, rotation/scaling, reported refresh rate, target availability, path/target status flags and per-query Win32 error codes. The monitor friendly name and device path may be empty when Windows cannot provide them. The API may return access denied outside the console desktop session or not supported when the active display driver is not WDDM.

## Join it to the host GPU inventory

~~~powershell
python tools/ff-gpu/host-inventory/assemble_host_report.py --dxgi dxgi-report.json --vulkan vulkan-report.json --wgl wgl-report.json --display-topology display-topology-report.json --output ff-gpu-host-inventory.json
~~~

Source and target adapter LUIDs are joined to DXGI records using exact normalized LUIDs only. The report marks duplicate LUIDs ambiguous and unmatched LUIDs unresolved. PCI IDs are not added or inferred from the display topology response.

## Interpretation and limits

- These are the Windows active desktop source-to-target paths, not all possible paths and not a per-window rendering trace.
- The source adapter LUID describes the adapter owning that Windows display source. The target adapter LUID is recorded separately.
- A matched display source does not prove that a particular QEMU/GLFW HWND renders on that adapter or that Vulkan uses the same one.
- This does not identify physical HDMI/USB-C wiring, MUX mode, firmware routing or cross-adapter-copy/synchronization behaviour.
- The project continues to leave emulator render and presentation LUIDs unresolved.
- Repeat the capture with only the internal display, each external display, and combinations of displays.

## Windows API references

- [QueryDisplayConfig](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-querydisplayconfig)
- [GetDisplayConfigBufferSizes](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdisplayconfigbuffersizes)
- [DisplayConfigGetDeviceInfo](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-displayconfiggetdeviceinfo)
- [DISPLAYCONFIG_PATH_SOURCE_INFO](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-displayconfig_path_source_info)
- [DISPLAYCONFIG_PATH_TARGET_INFO](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-displayconfig_path_target_info)

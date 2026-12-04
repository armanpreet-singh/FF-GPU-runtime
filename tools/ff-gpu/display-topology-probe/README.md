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


## Map a particular window to its active desktop display path

The probe can now add optional per-window monitor information to the same JSON report.

Use a process ID to locate its largest visible, unowned top-level window. Start by listing the QEMU process:

~~~powershell
Get-Process qemu-system-x86_64* | Select-Object Id, MainWindowHandle, MainWindowTitle
~~~

Then replace `1234` below with the matching process ID:

~~~powershell
.\\build\\ff-gpu-display-topology-probe\\Release\\ff-gpu-display-topology-probe.exe --json --pid 1234 |
    Set-Content -Encoding utf8 qemu-window-display-path.json
~~~ For an exact window, supply its HWND instead:

~~~powershell
.\\build\\ff-gpu-display-topology-probe\\Release\\ff-gpu-display-topology-probe.exe --json --hwnd 0x00123456 |
    Set-Content -Encoding utf8 qemu-window-display-path.json
~~~

`MonitorFromWindow` chooses the display with the largest intersection with the window rectangle; if the window intersects no display, the nearest monitor is selected. The probe records the HWND, process ID, title/class, window and monitor rectangles, GDI display name, primary-display state, and any active QueryDisplayConfig source paths whose GDI source name matches that monitor. The process-ID mode chooses the largest visible unowned top-level window; use `--hwnd` when the process has multiple relevant windows.

Join this report using the optional `--display-topology` argument to the host inventory assembler. The resulting `windows_display_topology.window_context.matched_active_paths` contains the source and target LUID correlations for the selected window monitor.

**Interpretation:** this identifies the Windows monitor and desktop source path associated with the target window's position. It does not identify the GPU that rendered the window's OpenGL context, a QEMU renderer adapter, or a per-HWND Vulkan presentation queue. If a window spans monitors, the OS-selected dominant-intersection monitor is the one reported; this is not a multi-monitor coverage map. [Microsoft MonitorFromWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-monitorfromwindow) and [GetMonitorInfoW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getmonitorinfow).

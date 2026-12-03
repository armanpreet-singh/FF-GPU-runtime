# FF-GPU DXGI / Vulkan Adapter Matcher

This tool correlates a DXGI adapter-inventory JSON report with a Vulkan physical-device JSON report.

## Matching policy

A match is accepted only when:

1. The Vulkan record has device_luid_valid set to true.
2. The Vulkan device LUID and DXGI adapter LUID normalize to the same 64-bit Windows LUID.
3. The vendor ID and device ID agree between the DXGI and Vulkan records.

The matcher does not pair devices by display name, list position, GPU vendor alone or device ID alone. These are not reliable unique identifiers on multi-GPU laptops.

## Diagnostics

The JSON report separates:

- matches — unique exact-LUID pairs whose vendor/device IDs agree.
- unmatched_dxgi — DXGI adapters without a unique Vulkan pair.
- unmatched_vulkan — Vulkan devices with missing/invalid LUIDs or no DXGI pair.
- ambiguous — one LUID appears more than once in either inventory.
- identity_conflicts — an exact LUID pair whose vendor/device IDs disagree.

The --strict option returns exit code 1 when any unmatched, ambiguous or conflicting record exists. Input/schema/output errors return exit code 2.

## Run

Build and run the DXGI and Vulkan probes first, then execute from the repository root:

~~~powershell
.\build\ff-gpu-adapter-probe\Release\ff-gpu-adapter-probe.exe --json > dxgi-report.json
.\build\ff-gpu-vulkan-probe\Release\ff-gpu-vulkan-probe.exe --json > vulkan-report.json

python tools/ff-gpu/match-adapters/match_adapters.py --dxgi dxgi-report.json --vulkan vulkan-report.json --output gpu-match-report.json
~~~

Add --strict to fail automation unless all records have unique identity matches.

## Tests

The matcher uses only the Python standard library:

~~~powershell
python -m unittest discover -s tools/ff-gpu/match-adapters/tests -v
~~~

Synthetic tests cover exact matches, normalized LUIDs, missing LUIDs, duplicate/ambiguous LUIDs, vendor/device conflicts, invalid schemas and strict-mode exit codes.

## Limitations

- The matcher correlates two inventory snapshots; it does not select a rendering device.
- A Vulkan driver may not expose a valid device LUID. Such a record remains unmatched rather than being guessed from its name.
- DXGI and Vulkan reports should be captured close together on the same Windows boot/session.
- A successful match proves identity correlation between the APIs, not successful logical-device creation, rendering or presentation.

# FF-GPU selection-readiness evaluator

This standard-library Python tool evaluates whether an explicitly requested adapter is a defensible candidate for the existing standalone Vulkan device probe. It consumes the consolidated host inventory report.

The tool is read-only: it does not create a graphics device, alter Windows graphics preferences, change QEMU, call WGL affinity APIs, or set a runtime adapter.

## Usage

From the repository root, request a Vulkan candidate using an LUID from the captured DXGI/Vulkan inventory:

~~~powershell
python tools/ff-gpu/selection-readiness/evaluate_selection.py --inventory ff-gpu-host-inventory.json --backend vulkan --prefer-render-luid 0x00000001:0x00000002 --output ff-gpu-selection-readiness.json
~~~

A candidate is marked candidate-ready for the standalone Vulkan probe only when there is one exact LUID match, DXGI/Vulkan vendor and device IDs agree, the Vulkan LUID is valid, and a graphics queue is reported. Pass that same LUID to the standalone Vulkan probe's --select-luid option to test actual logical-device creation.

Omitting the preference deliberately returns explicit_preference_required and lists candidates without ranking or choosing one. The evaluator never falls back by GPU name, vendor, enumeration order, memory size or attached-output count.

## WGL interpretation

The WGL backend always reports wgl_runtime_selection_not_implemented. NVIDIA/AMD affinity extension advertisement is only a capability signal; this tool does not call affinity APIs or create a context on that adapter. A missing extension string remains unknown (null). It does not infer an Intel WGL adapter-selection mechanism.

## Output contract

The report includes the inventory SHA-256, requested backend/LUID, candidate resolution, candidates and warnings. runtime_adapter_selection_applied is always false; render-adapter and presentation-adapter LUIDs are always null.

A ready result is not proof that vkCreateDevice succeeds or that QEMU is integrated. Only the standalone Vulkan probe's actual result validates that limited operation.

## Tests

~~~powershell
python -m compileall -q tools/ff-gpu/selection-readiness
python -m unittest discover -s tools/ff-gpu/selection-readiness/tests -v
~~~

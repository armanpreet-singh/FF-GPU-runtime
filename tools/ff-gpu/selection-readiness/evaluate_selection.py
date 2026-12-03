#!/usr/bin/env python3
"""Evaluate explicit GPU candidate readiness without changing runtime selection."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from datetime import datetime, timezone
from pathlib import Path


class PolicyError(ValueError):
    """Invalid or inconsistent host inventory or policy input."""


_LUID = re.compile(r"^(?:0x)?([0-9a-f]{1,8}):(?:0x)?([0-9a-f]{1,8})$", re.I)


def normalize_luid(value):
    if not isinstance(value, str):
        return None
    match = _LUID.fullmatch(value.strip())
    if not match:
        return None
    high, low = (int(part, 16) for part in match.groups())
    return f"0x{high:08X}:0x{low:08X}"


def uint32(value, label):
    if isinstance(value, bool):
        raise PolicyError(f"{label} must be a uint32")
    try:
        number = value if isinstance(value, int) else int(value.strip(), 0)
    except (TypeError, ValueError, AttributeError) as exc:
        raise PolicyError(f"{label} must be an integer or 0x-prefixed hexadecimal") from exc
    if not 0 <= number <= 0xFFFFFFFF:
        raise PolicyError(f"{label} is outside the uint32 range")
    return number


def object_list(value, label):
    if not isinstance(value, list) or any(not isinstance(item, dict) for item in value):
        raise PolicyError(f"{label} must be an array of objects")
    return value


def candidates_from(inventory):
    correlation = inventory.get("dxgi_vulkan_correlation")
    if not isinstance(correlation, dict):
        raise PolicyError("inventory must contain dxgi_vulkan_correlation")

    candidates = []
    for index, match in enumerate(object_list(correlation.get("matches"), "correlation.matches")):
        label = f"correlation.matches[{index}]"
        luid = normalize_luid(match.get("luid"))
        dxgi, vulkan = match.get("dxgi"), match.get("vulkan")
        if not luid or match.get("match_method") != "exact_adapter_luid" or match.get("identity_check") != "vendor_and_device_ids_agree":
            raise PolicyError(f"{label} is not a validated exact-LUID match")
        if not isinstance(dxgi, dict) or not isinstance(vulkan, dict):
            raise PolicyError(f"{label} must contain DXGI and Vulkan records")
        if normalize_luid(dxgi.get("adapter_luid")) != luid or vulkan.get("device_luid_valid") is not True or normalize_luid(vulkan.get("device_luid")) != luid:
            raise PolicyError(f"{label} LUID identity is inconsistent")

        dxgi_ids = (
            uint32(dxgi.get("vendor_id"), f"{label}.dxgi.vendor_id"),
            uint32(dxgi.get("device_id"), f"{label}.dxgi.device_id"),
        )
        vk_ids = (
            uint32(vulkan.get("vendor_id"), f"{label}.vulkan.vendor_id"),
            uint32(vulkan.get("device_id"), f"{label}.vulkan.device_id"),
        )
        if dxgi_ids != vk_ids:
            raise PolicyError(f"{label} vendor/device IDs conflict")

        has_graphics = vulkan.get("has_graphics_queue")
        if not isinstance(has_graphics, bool):
            raise PolicyError(f"{label}.vulkan.has_graphics_queue must be boolean")

        candidates.append({
            "adapter_luid": luid,
            "description": dxgi.get("description", ""),
            "vulkan_name": vulkan.get("name", ""),
            "vendor_id": f"0x{dxgi_ids[0]:04X}",
            "device_id": f"0x{dxgi_ids[1]:04X}",
            "has_graphics_queue": has_graphics,
        })
    return candidates


def wgl_capability(inventory, vendor_id):
    context = inventory.get("default_wgl_context")
    if not isinstance(context, dict):
        raise PolicyError("inventory must contain default_wgl_context")
    available = context.get("extension_string_available")
    capabilities = context.get("capabilities")
    if not isinstance(available, bool) or not isinstance(capabilities, dict):
        raise PolicyError("invalid WGL extension/capabilities contract")

    key = {
        "0x10DE": "wgl_nv_gpu_affinity_advertised",
        "0x1002": "wgl_amd_gpu_association_advertised",
    }.get(vendor_id)
    if key is None:
        return {"vendor_extension": None, "advertised": None,
                "interpretation": "no_vendor_specific_affinity_signal_in_this_probe"}
    if not available:
        return {"vendor_extension": key, "advertised": None,
                "interpretation": "unknown_extension_string_unavailable"}
    value = capabilities.get(key)
    if not isinstance(value, bool):
        raise PolicyError(f"WGL {key} must be boolean when extension data is available")
    interpretation = "advertised_but_selection_not_implemented" if value else "not_advertised_by_default_wgl_context"
    return {"vendor_extension": key, "advertised": value, "interpretation": interpretation}


def evaluate(inventory, backend, preferred_luid=None, source_hash=None):
    if not isinstance(inventory, dict) or inventory.get("schema_version") != 1 or inventory.get("report_kind") != "ff-gpu-host-graphics-inventory":
        raise PolicyError("input must be an FF-GPU host graphics inventory, schema_version=1")
    if backend not in ("vulkan", "wgl"):
        raise PolicyError("backend must be vulkan or wgl")

    candidates = candidates_from(inventory)
    preferred = None
    if preferred_luid is not None:
        preferred = normalize_luid(preferred_luid)
        if preferred is None:
            raise PolicyError("preferred LUID must use HIGH:LOW hexadecimal form")

    correlation = inventory["dxgi_vulkan_correlation"]
    resolution = "not_requested" if preferred is None else "preferred_adapter_not_found"
    candidate = None
    if preferred is not None:
        for key, failure in (
            ("ambiguous", "ambiguous_adapter_identity"),
            ("identity_conflicts", "adapter_identity_conflict"),
        ):
            for item in object_list(correlation.get(key, []), f"correlation.{key}"):
                if normalize_luid(item.get("luid")) == preferred:
                    resolution = failure
                    break
            if resolution == failure:
                break
        else:
            hits = [item for item in candidates if item["adapter_luid"] == preferred]
            if len(hits) == 1:
                candidate, resolution = hits[0], "unique_exact_luid_match"
            elif len(hits) > 1:
                resolution = "ambiguous_adapter_identity"

    if backend == "vulkan":
        if preferred is None:
            status = "explicit_preference_required"
        elif resolution != "unique_exact_luid_match":
            status = resolution
        elif not candidate["has_graphics_queue"]:
            status = "selected_adapter_has_no_graphics_queue"
        else:
            status = "candidate_ready_for_standalone_vulkan_probe"
        ready = status == "candidate_ready_for_standalone_vulkan_probe"
        wgl = None
    else:
        status, ready = "wgl_runtime_selection_not_implemented", False
        vendor_id = candidate["vendor_id"] if candidate else None
        wgl = wgl_capability(inventory, vendor_id)

    warnings = [
        "This report evaluates candidate readiness only; it does not create a device or change a renderer.",
        "DXGI/Vulkan LUID correlation does not prove which GPU QEMU uses for rendering.",
        "No automatic vendor, enumeration-order, name-based or display-output-count fallback is permitted.",
        "Render-adapter and presentation-adapter identities remain unresolved and null.",
    ]
    if backend == "wgl":
        warnings.append("An advertised WGL vendor extension is only a capability signal; WGL adapter selection is not implemented.")
    elif ready:
        warnings.append("A ready candidate must still be tested by the standalone Vulkan probe.")

    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-selection-readiness",
        "generated_at_utc": datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z"),
        "inventory_sha256": source_hash,
        "request": {"backend": backend, "preferred_render_adapter_luid": preferred},
        "decision": {
            "status": status,
            "candidate_resolution": resolution,
            "candidate": candidate,
            "candidate_for_standalone_vulkan_probe": ready,
            "wgl_affinity_capability": wgl,
            "runtime_adapter_selection_applied": False,
            "render_adapter_luid": None,
            "presentation_adapter_luid": None,
        },
        "available_exact_luid_candidates": candidates,
        "warnings": warnings,
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description="Evaluate explicit GPU candidate readiness without changing runtime selection.")
    parser.add_argument("--inventory", required=True)
    parser.add_argument("--backend", required=True, choices=("vulkan", "wgl"))
    parser.add_argument("--prefer-render-luid")
    parser.add_argument("--output", required=True)
    args = parser.parse_args(argv)

    try:
        raw = Path(args.inventory).read_bytes()
        inventory = json.loads(raw.decode("utf-8-sig"))
        report = evaluate(
            inventory, args.backend, args.prefer_render_luid,
            hashlib.sha256(raw).hexdigest(),
        )
        target = Path(args.output)
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    except (OSError, UnicodeDecodeError, json.JSONDecodeError, PolicyError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    print(f"Selection readiness: {report['decision']['status']}")
    print("Runtime adapter selection applied: false")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

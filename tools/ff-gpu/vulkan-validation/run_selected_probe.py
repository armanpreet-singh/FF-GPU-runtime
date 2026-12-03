#!/usr/bin/env python3
"""Run the standalone Vulkan LUID probe only after an explicit readiness gate."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


class ProbeRunnerError(ValueError):
    """Raised when preflight inputs or the executable path are invalid."""


_LUID = re.compile(r"^(?:0x)?([0-9a-f]{1,8}):(?:0x)?([0-9a-f]{1,8})$", re.I)


def normalize_luid(value: Any) -> str | None:
    if not isinstance(value, str):
        return None
    match = _LUID.fullmatch(value.strip())
    if match is None:
        return None
    high, low = (int(part, 16) for part in match.groups())
    return f"0x{high:08X}:0x{low:08X}"


def _sha256_bytes(value: bytes) -> str:
    return hashlib.sha256(value).hexdigest()


def _json_file(path: Path, label: str) -> tuple[dict[str, Any], bytes]:
    try:
        raw = path.read_bytes()
    except OSError as exc:
        raise ProbeRunnerError(f"cannot read {label} file {path}: {exc}") from exc
    try:
        value = json.loads(raw.decode("utf-8-sig"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        raise ProbeRunnerError(f"{label} file {path} is not valid UTF-8 JSON: {exc}") from exc
    if not isinstance(value, dict):
        raise ProbeRunnerError(f"{label} file must contain a JSON object")
    return value, raw


def _uint32(value: Any, label: str) -> int:
    if isinstance(value, bool):
        raise ProbeRunnerError(f"{label} must be a uint32")
    try:
        number = value if isinstance(value, int) else int(value.strip(), 0)
    except (TypeError, ValueError, AttributeError) as exc:
        raise ProbeRunnerError(f"{label} must be an integer or 0x-prefixed hexadecimal") from exc
    if not 0 <= number <= 0xFFFFFFFF:
        raise ProbeRunnerError(f"{label} is outside the uint32 range")
    return number


def _preflight(
    inventory: dict[str, Any],
    inventory_raw: bytes,
    readiness: dict[str, Any],
    readiness_raw: bytes,
) -> tuple[str, dict[str, Any]]:
    if inventory.get("schema_version") != 1 or inventory.get("report_kind") != "ff-gpu-host-graphics-inventory":
        raise ProbeRunnerError("inventory must be an FF-GPU host graphics inventory, schema_version=1")

    expected_inventory_hash = _sha256_bytes(inventory_raw)
    if readiness.get("schema_version") != 1 or readiness.get("report_kind") != "ff-gpu-selection-readiness":
        raise ProbeRunnerError("readiness file must be an FF-GPU selection-readiness report, schema_version=1")
    if readiness.get("inventory_sha256") != expected_inventory_hash:
        raise ProbeRunnerError("readiness report does not reference the exact supplied inventory bytes")

    request = readiness.get("request")
    decision = readiness.get("decision")
    if not isinstance(request, dict) or not isinstance(decision, dict):
        raise ProbeRunnerError("readiness report is missing request/decision objects")
    if request.get("backend") != "vulkan":
        raise ProbeRunnerError("readiness report backend must be vulkan")
    preferred = normalize_luid(request.get("preferred_render_adapter_luid"))
    if preferred is None:
        raise ProbeRunnerError("readiness report must contain an explicit preferred render-adapter LUID")
    if decision.get("status") != "candidate_ready_for_standalone_vulkan_probe":
        raise ProbeRunnerError("readiness decision is not candidate-ready for the standalone Vulkan probe")
    if decision.get("candidate_for_standalone_vulkan_probe") is not True:
        raise ProbeRunnerError("readiness decision does not authorize a standalone Vulkan probe")
    if decision.get("runtime_adapter_selection_applied") is not False:
        raise ProbeRunnerError("readiness report must not claim runtime adapter selection")
    if decision.get("render_adapter_luid") is not None or decision.get("presentation_adapter_luid") is not None:
        raise ProbeRunnerError("readiness report must leave runtime render/presentation LUIDs unresolved")

    candidate = decision.get("candidate")
    if not isinstance(candidate, dict) or normalize_luid(candidate.get("adapter_luid")) != preferred:
        raise ProbeRunnerError("readiness candidate does not match the explicitly requested LUID")
    vendor_id = _uint32(candidate.get("vendor_id"), "readiness candidate.vendor_id")
    device_id = _uint32(candidate.get("device_id"), "readiness candidate.device_id")
    candidate = {
        "adapter_luid": preferred,
        "description": candidate.get("description", ""),
        "vulkan_name": candidate.get("vulkan_name", ""),
        "vendor_id": vendor_id,
        "device_id": device_id,
    }
    return preferred, {
        "inventory_sha256": expected_inventory_hash,
        "readiness_sha256": _sha256_bytes(readiness_raw),
        "candidate": candidate,
    }


def _decode_output(value: str | bytes | None) -> str:
    if value is None:
        return ""
    if isinstance(value, bytes):
        return value.decode("utf-8", errors="replace")
    return value


def _verify_probe_output(
    stdout: str,
    exit_code: int | None,
    timed_out: bool,
    requested_luid: str,
    candidate: dict[str, Any],
) -> tuple[dict[str, bool], dict[str, Any] | None]:
    checks = {
        "process_exit_code_zero": exit_code == 0 and not timed_out,
        "json_valid": False,
        "vulkan_available": False,
        "selection_present": False,
        "requested_luid_matches": False,
        "logical_device_created": False,
        "selected_device_record_found": False,
        "selected_device_luid_matches": False,
        "vendor_device_ids_match_inventory": False,
        "graphics_queue_present": False,
    }
    try:
        payload = json.loads(stdout)
    except (json.JSONDecodeError, TypeError):
        return checks, None
    if not isinstance(payload, dict):
        return checks, None
    checks["json_valid"] = payload.get("schema_version") == 1
    checks["vulkan_available"] = payload.get("vulkan_available") is True

    selection = payload.get("selection")
    if not isinstance(selection, dict):
        return checks, payload
    checks["selection_present"] = True
    checks["requested_luid_matches"] = normalize_luid(selection.get("requested_luid")) == requested_luid
    vk_result = selection.get("vk_result")
    checks["logical_device_created"] = (
        selection.get("success") is True
        and selection.get("logical_device_created") is True
        and isinstance(vk_result, int)
        and not isinstance(vk_result, bool)
        and vk_result == 0
    )

    index = selection.get("device_index")
    devices = payload.get("devices")
    if isinstance(index, int) and not isinstance(index, bool) and isinstance(devices, list) and 0 <= index < len(devices):
        selected = devices[index]
        if isinstance(selected, dict):
            luid_records = [
                item for item in devices
                if isinstance(item, dict)
                and item.get("device_luid_valid") is True
                and normalize_luid(item.get("device_luid")) == requested_luid
            ]
            checks["selected_device_record_found"] = (
                len(luid_records) == 1
                and luid_records[0] is selected
                and selected.get("index") == index
            )
            checks["selected_device_luid_matches"] = (
                selected.get("device_luid_valid") is True
                and normalize_luid(selected.get("device_luid")) == requested_luid
            )
            try:
                actual_ids = (
                    _uint32(selected.get("vendor_id"), "probe device.vendor_id"),
                    _uint32(selected.get("device_id"), "probe device.device_id"),
                )
            except ProbeRunnerError:
                actual_ids = None
            checks["vendor_device_ids_match_inventory"] = actual_ids == (
                candidate["vendor_id"], candidate["device_id"]
            )
            queue_index = selection.get("graphics_queue_family_index")
            checks["graphics_queue_present"] = (
                selected.get("has_graphics_queue") is True
                and isinstance(queue_index, int)
                and not isinstance(queue_index, bool)
                and queue_index >= 0
                and queue_index == selected.get("graphics_queue_family_index")
            )
            if selection.get("device_name") != selected.get("name"):
                checks["selected_device_record_found"] = False
    return checks, payload


def run_selected_probe(
    inventory_path: str | Path,
    readiness_path: str | Path,
    probe_path: str | Path,
    output_path: str | Path,
    *,
    timeout_seconds: int = 120,
) -> tuple[dict[str, Any], int]:
    if isinstance(timeout_seconds, bool) or not 1 <= timeout_seconds <= 600:
        raise ProbeRunnerError("timeout_seconds must be between 1 and 600")

    inventory, inventory_raw = _json_file(Path(inventory_path), "inventory")
    readiness, readiness_raw = _json_file(Path(readiness_path), "readiness")
    requested_luid, provenance = _preflight(inventory, inventory_raw, readiness, readiness_raw)

    executable = Path(probe_path).expanduser().resolve()
    if not executable.is_file():
        raise ProbeRunnerError(f"Vulkan probe executable does not exist: {executable}")
    try:
        probe_hash = hashlib.sha256(executable.read_bytes()).hexdigest()
    except OSError as exc:
        raise ProbeRunnerError(f"cannot hash Vulkan probe executable {executable}: {exc}") from exc

    command = [str(executable), "--json", "--select-luid", requested_luid]
    process: dict[str, Any] = {
        "command": command,
        "probe_path": str(executable),
        "probe_sha256": probe_hash,
        "timeout_seconds": timeout_seconds,
        "exit_code": None,
        "timed_out": False,
        "stdout": "",
        "stderr": "",
    }

    try:
        completed = subprocess.run(
            command,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout_seconds,
            check=False,
        )
        process.update({
            "exit_code": completed.returncode,
            "stdout": completed.stdout or "",
            "stderr": completed.stderr or "",
        })
    except subprocess.TimeoutExpired as exc:
        process.update({
            "timed_out": True,
            "stdout": _decode_output(exc.stdout),
            "stderr": _decode_output(exc.stderr),
        })
    except OSError as exc:
        raise ProbeRunnerError(f"cannot start Vulkan probe {executable}: {exc}") from exc

    checks, probe_payload = _verify_probe_output(
        process["stdout"], process["exit_code"], process["timed_out"],
        requested_luid, provenance["candidate"],
    )
    success = all(checks.values())
    report = {
        "schema_version": 1,
        "report_kind": "ff-gpu-vulkan-device-creation-validation",
        "generated_at_utc": datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z"),
        "inventory_sha256": provenance["inventory_sha256"],
        "readiness_sha256": provenance["readiness_sha256"],
        "request": {"backend": "vulkan", "preferred_render_adapter_luid": requested_luid},
        "candidate": {
            "adapter_luid": provenance["candidate"]["adapter_luid"],
            "description": provenance["candidate"]["description"],
            "vulkan_name_from_inventory": provenance["candidate"]["vulkan_name"],
            "vendor_id": f"0x{provenance['candidate']['vendor_id']:04X}",
            "device_id": f"0x{provenance['candidate']['device_id']:04X}",
        },
        "probe_process": process,
        "probe_selection": probe_payload.get("selection") if isinstance(probe_payload, dict) else None,
        "verification": checks,
        "result": {
            "success": success,
            "logical_device_and_graphics_queue_creation_verified": success,
            "runtime_adapter_selection_applied": False,
            "render_adapter_luid": None,
            "presentation_adapter_luid": None,
        },
        "limitations": [
            "This validates the standalone Vulkan probe's logical-device and graphics-queue creation only.",
            "It does not connect the Vulkan device to QEMU or the inherited OpenGL/WGL renderer.",
            "It does not prove frame rendering, swapchain presentation, display routing or Free Fire MAX compatibility.",
        ],
    }

    target = Path(output_path)
    try:
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(json.dumps(report, indent=2, sort_keys=True) + "\\n", encoding="utf-8")
    except OSError as exc:
        raise ProbeRunnerError(f"cannot write output report {target}: {exc}") from exc
    return report, 0 if success else 1


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description="Run a LUID-selected Vulkan device-creation probe after readiness validation."
    )
    parser.add_argument("--inventory", required=True, help="Consolidated FF-GPU host inventory JSON")
    parser.add_argument("--readiness", required=True, help="Selection-readiness report for the exact inventory")
    parser.add_argument("--probe", required=True, help="Path to ff-gpu-vulkan-probe.exe")
    parser.add_argument("--output", required=True, help="Output device-creation validation report")
    parser.add_argument("--timeout-seconds", type=int, default=120)
    args = parser.parse_args(argv)

    try:
        _, exit_code = run_selected_probe(
            args.inventory, args.readiness, args.probe, args.output,
            timeout_seconds=args.timeout_seconds,
        )
    except ProbeRunnerError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    print(f"Vulkan LUID device-creation verification exit code: {exit_code}")
    print("QEMU runtime adapter selection applied: false")
    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())

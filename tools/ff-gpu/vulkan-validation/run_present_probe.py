#!/usr/bin/env python3
"""Run the Win32 Vulkan present probe only after an explicit readiness gate."""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

from run_selected_probe import (
    ProbeRunnerError,
    _decode_output,
    _json_file,
    _preflight,
    _uint32,
    normalize_luid as _normalize_luid,
)


def _positive_int(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool) and value > 0


def _nonnegative_int(value: Any) -> bool:
    return isinstance(value, int) and not isinstance(value, bool) and value >= 0


def _verify_present_output(
    stdout: str,
    exit_code: int | None,
    timed_out: bool,
    requested_luid: str,
    candidate: dict[str, Any],
) -> tuple[dict[str, bool], dict[str, Any] | None]:
    checks = {
        "process_exit_code_zero": exit_code == 0 and not timed_out,
        "json_valid": False,
        "probe_success": False,
        "requested_luid_matches": False,
        "vendor_device_ids_match_inventory": False,
        "surface_created": False,
        "swapchain_created": False,
        "frame_submitted": False,
        "frame_presented": False,
        "graphics_queue_family_valid": False,
        "present_queue_family_valid": False,
        "swapchain_images_available": False,
        "positive_extent": False,
        "clear_method_supported": False,
        "vk_result_success": False,
    }

    try:
        payload = json.loads(stdout)
    except (json.JSONDecodeError, TypeError):
        return checks, None
    if not isinstance(payload, dict):
        return checks, None

    checks["json_valid"] = payload.get("schema_version") == 1
    checks["probe_success"] = payload.get("success") is True
    checks["requested_luid_matches"] = (
        _normalize_luid(payload.get("requested_luid")) == requested_luid
    )

    try:
        actual_ids = (
            _uint32(payload.get("vendor_id"), "present probe.vendor_id"),
            _uint32(payload.get("device_id"), "present probe.device_id"),
        )
    except ProbeRunnerError:
        actual_ids = None
    checks["vendor_device_ids_match_inventory"] = actual_ids == (
        candidate["vendor_id"], candidate["device_id"]
    )

    for field in ("surface_created", "swapchain_created", "frame_submitted", "frame_presented"):
        checks[field] = payload.get(field) is True

    checks["graphics_queue_family_valid"] = _nonnegative_int(
        payload.get("graphics_queue_family")
    )
    checks["present_queue_family_valid"] = _nonnegative_int(
        payload.get("present_queue_family")
    )
    checks["swapchain_images_available"] = _positive_int(
        payload.get("swapchain_image_count")
    )

    extent = payload.get("extent")
    checks["positive_extent"] = (
        isinstance(extent, dict)
        and _positive_int(extent.get("width"))
        and _positive_int(extent.get("height"))
    )
    checks["clear_method_supported"] = payload.get("clear_method") in (
        "transfer_clear",
        "color_attachment_render_pass",
    )
    vk_result = payload.get("vk_result")
    checks["vk_result_success"] = (
        isinstance(vk_result, int)
        and not isinstance(vk_result, bool)
        and vk_result == 0
    )
    return checks, payload


def run_present_probe(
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
    requested_luid, provenance = _preflight(
        inventory, inventory_raw, readiness, readiness_raw
    )

    executable = Path(probe_path).expanduser().resolve()
    if not executable.is_file():
        raise ProbeRunnerError(f"Vulkan presentation probe does not exist: {executable}")
    try:
        probe_hash = hashlib.sha256(executable.read_bytes()).hexdigest()
    except OSError as exc:
        raise ProbeRunnerError(f"cannot hash Vulkan presentation probe {executable}: {exc}") from exc

    command = [str(executable), "--json", "--luid", requested_luid]
    process: dict[str, Any] = {
        "command": command,
        "probe_path": str(executable),
        "probe_sha256": probe_hash,
        "timeout_seconds": timeout_seconds,
        "exit_code": None,
        "timed_out": False,
        "spawn_error": None,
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
        process["spawn_error"] = str(exc)

    checks, probe_payload = _verify_present_output(
        process["stdout"], process["exit_code"], process["timed_out"],
        requested_luid, provenance["candidate"],
    )
    success = all(checks.values())
    extent = probe_payload.get("extent") if isinstance(probe_payload, dict) else None
    report = {
        "schema_version": 1,
        "report_kind": "ff-gpu-vulkan-presentation-validation",
        "generated_at_utc": datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z"),
        "inventory_sha256": provenance["inventory_sha256"],
        "readiness_sha256": provenance["readiness_sha256"],
        "request": {
            "backend": "vulkan_win32_present",
            "preferred_render_adapter_luid": requested_luid,
        },
        "candidate": {
            "adapter_luid": provenance["candidate"]["adapter_luid"],
            "description": provenance["candidate"]["description"],
            "vulkan_name_from_inventory": provenance["candidate"]["vulkan_name"],
            "vendor_id": f"0x{provenance['candidate']['vendor_id']:04X}",
            "device_id": f"0x{provenance['candidate']['device_id']:04X}",
        },
        "probe_process": process,
        "probe_result": probe_payload,
        "verification": checks,
        "result": {
            "success": success,
            "luid_bound_surface_swapchain_submit_present_verified": success,
            "clear_method": probe_payload.get("clear_method") if isinstance(probe_payload, dict) else None,
            "graphics_queue_family": probe_payload.get("graphics_queue_family") if isinstance(probe_payload, dict) else None,
            "present_queue_family": probe_payload.get("present_queue_family") if isinstance(probe_payload, dict) else None,
            "extent": extent,
            "runtime_adapter_selection_applied": False,
            "qemu_render_adapter_luid": None,
            "qemu_presentation_adapter_luid": None,
            "visual_output_human_verified": False,
            "display_routing_identity": "unresolved",
        },
        "limitations": [
            "This validates the standalone Vulkan Win32 surface/swapchain/clear/submit/present diagnostic only.",
            "A successful vkQueuePresentKHR path and present-queue idle do not prove a human-visible frame on the intended physical display.",
            "It does not connect the Vulkan device to QEMU or the inherited OpenGL/WGL renderer.",
            "It does not identify laptop panel wiring, MUX routing or the Windows presentation adapter.",
        ],
    }

    target = Path(output_path)
    try:
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    except OSError as exc:
        raise ProbeRunnerError(f"cannot write output report {target}: {exc}") from exc
    return report, 0 if success else 1


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description="Run the LUID-selected Win32 Vulkan presentation probe after readiness validation."
    )
    parser.add_argument("--inventory", required=True)
    parser.add_argument("--readiness", required=True)
    parser.add_argument("--probe", required=True, help="Path to ff-gpu-vulkan-present-probe.exe")
    parser.add_argument("--output", required=True)
    parser.add_argument("--timeout-seconds", type=int, default=120)
    args = parser.parse_args(argv)

    try:
        _, exit_code = run_present_probe(
            args.inventory, args.readiness, args.probe, args.output,
            timeout_seconds=args.timeout_seconds,
        )
    except ProbeRunnerError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    print(f"Vulkan LUID presentation verification exit code: {exit_code}")
    print("QEMU runtime adapter selection applied: false")
    print("Visual output and physical display routing human-verified: false")
    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())

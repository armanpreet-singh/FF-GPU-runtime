#!/usr/bin/env python3
"""Join standalone Vulkan device and Win32 presentation evidence without overstating it."""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

from run_selected_probe import ProbeRunnerError, _json_file, _uint32, normalize_luid


_DEVICE_VERIFICATION_KEYS = (
    "process_exit_code_zero",
    "json_valid",
    "vulkan_available",
    "selection_present",
    "requested_luid_matches",
    "logical_device_created",
    "selected_device_record_found",
    "selected_device_luid_matches",
    "vendor_device_ids_match_inventory",
    "graphics_queue_present",
)

_PRESENTATION_VERIFICATION_KEYS = (
    "process_exit_code_zero",
    "json_valid",
    "probe_success",
    "requested_luid_matches",
    "vendor_device_ids_match_inventory",
    "surface_created",
    "swapchain_created",
    "frame_submitted",
    "frame_presented",
    "graphics_queue_family_valid",
    "present_queue_family_valid",
    "swapchain_images_available",
    "positive_extent",
    "clear_method_supported",
    "vk_result_success",
)


def _mapping(value: Any) -> dict[str, Any]:
    return value if isinstance(value, dict) else {}


def _valid_ids(value: Any) -> tuple[int, int] | None:
    record = _mapping(value)
    try:
        return (
            _uint32(record.get("vendor_id"), "vendor_id"),
            _uint32(record.get("device_id"), "device_id"),
        )
    except ProbeRunnerError:
        return None


def _all_required_checks_pass(report: dict[str, Any], keys: tuple[str, ...]) -> bool:
    verification = report.get("verification")
    if not isinstance(verification, dict):
        return False
    return all(verification.get(key) is True for key in keys)


def _write_report(path: Path, report: dict[str, Any]) -> None:
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    except OSError as exc:
        raise ProbeRunnerError(f"cannot write evidence-pack report {path}: {exc}") from exc


def assemble_evidence_pack(
    inventory_path: str | Path,
    readiness_path: str | Path,
    device_validation_path: str | Path,
    presentation_validation_path: str | Path,
    output_path: str | Path,
) -> tuple[dict[str, Any], int]:
    """Cross-check all four reports and emit a conservative aggregate evidence record."""
    inventory, inventory_raw = _json_file(Path(inventory_path), "inventory")
    readiness, readiness_raw = _json_file(Path(readiness_path), "readiness")
    device, device_raw = _json_file(Path(device_validation_path), "device-validation")
    presentation, presentation_raw = _json_file(
        Path(presentation_validation_path), "presentation-validation"
    )

    inventory_hash = hashlib.sha256(inventory_raw).hexdigest()
    readiness_hash = hashlib.sha256(readiness_raw).hexdigest()
    device_hash = hashlib.sha256(device_raw).hexdigest()
    presentation_hash = hashlib.sha256(presentation_raw).hexdigest()

    decision = _mapping(readiness.get("decision"))
    request = _mapping(readiness.get("request"))
    readiness_candidate = _mapping(decision.get("candidate"))
    expected_luid = normalize_luid(request.get("preferred_render_adapter_luid"))
    expected_ids = _valid_ids(readiness_candidate)

    device_request = _mapping(device.get("request"))
    device_candidate = _mapping(device.get("candidate"))
    device_result = _mapping(device.get("result"))
    device_selection = _mapping(device.get("probe_selection"))

    presentation_request = _mapping(presentation.get("request"))
    presentation_candidate = _mapping(presentation.get("candidate"))
    presentation_result = _mapping(presentation.get("result"))
    presentation_probe = _mapping(presentation.get("probe_result"))

    device_candidate_luid = normalize_luid(device_candidate.get("adapter_luid"))
    presentation_candidate_luid = normalize_luid(presentation_candidate.get("adapter_luid"))
    device_probe_luid = normalize_luid(device_selection.get("requested_luid"))
    presentation_probe_luid = normalize_luid(presentation_probe.get("requested_luid"))

    device_ids = _valid_ids(device_candidate)
    presentation_ids = _valid_ids(presentation_candidate)
    device_probe_ids = _valid_ids(device_selection)
    presentation_probe_ids = _valid_ids(presentation_probe)

    device_graphics_queue = device_selection.get("graphics_queue_family_index")
    present_graphics_queue = presentation_probe.get("graphics_queue_family")
    present_queue = presentation_probe.get("present_queue_family")
    extent = presentation_probe.get("extent")
    extent = _mapping(extent)
    queue_values_valid = (
        isinstance(present_graphics_queue, int)
        and not isinstance(present_graphics_queue, bool)
        and present_graphics_queue >= 0
        and isinstance(present_queue, int)
        and not isinstance(present_queue, bool)
        and present_queue >= 0
    )
    device_queue_valid = (
        isinstance(device_graphics_queue, int)
        and not isinstance(device_graphics_queue, bool)
        and device_graphics_queue >= 0
    )

    device_metadata_matches = (
        presentation_result.get("graphics_queue_family") == presentation_probe.get("graphics_queue_family")
        and presentation_result.get("present_queue_family") == presentation_probe.get("present_queue_family")
        and presentation_result.get("clear_method") == presentation_probe.get("clear_method")
        and presentation_result.get("extent") == presentation_probe.get("extent")
    )

    checks = {
        "inventory_schema_valid": (
            inventory.get("schema_version") == 1
            and inventory.get("report_kind") == "ff-gpu-host-graphics-inventory"
        ),
        "readiness_schema_valid": (
            readiness.get("schema_version") == 1
            and readiness.get("report_kind") == "ff-gpu-selection-readiness"
        ),
        "readiness_inventory_hash_matches": readiness.get("inventory_sha256") == inventory_hash,
        "readiness_candidate_is_explicit_and_ready": (
            request.get("backend") == "vulkan"
            and expected_luid is not None
            and decision.get("status") == "candidate_ready_for_standalone_vulkan_probe"
            and decision.get("candidate_for_standalone_vulkan_probe") is True
            and decision.get("runtime_adapter_selection_applied") is False
            and decision.get("render_adapter_luid") is None
            and decision.get("presentation_adapter_luid") is None
        ),
        "readiness_candidate_identity_valid": (
            expected_luid is not None and expected_ids is not None
            and normalize_luid(readiness_candidate.get("adapter_luid")) == expected_luid
        ),
        "device_report_schema_valid": (
            device.get("schema_version") == 1
            and device.get("report_kind") == "ff-gpu-vulkan-device-creation-validation"
        ),
        "presentation_report_schema_valid": (
            presentation.get("schema_version") == 1
            and presentation.get("report_kind") == "ff-gpu-vulkan-presentation-validation"
        ),
        "device_inventory_hash_matches": device.get("inventory_sha256") == inventory_hash,
        "presentation_inventory_hash_matches": presentation.get("inventory_sha256") == inventory_hash,
        "device_readiness_hash_matches": device.get("readiness_sha256") == readiness_hash,
        "presentation_readiness_hash_matches": presentation.get("readiness_sha256") == readiness_hash,
        "device_request_luid_matches": (
            device_request.get("backend") == "vulkan"
            and expected_luid is not None
            and normalize_luid(device_request.get("preferred_render_adapter_luid")) == expected_luid
        ),
        "presentation_request_luid_matches": (
            presentation_request.get("backend") == "vulkan_win32_present"
            and expected_luid is not None
            and normalize_luid(presentation_request.get("preferred_render_adapter_luid")) == expected_luid
        ),
        "device_candidate_identity_matches": (
            expected_luid is not None and expected_ids is not None
            and device_candidate_luid == expected_luid and device_ids == expected_ids
        ),
        "presentation_candidate_identity_matches": (
            expected_luid is not None and expected_ids is not None
            and presentation_candidate_luid == expected_luid and presentation_ids == expected_ids
        ),
        "device_probe_selection_matches_candidate": (
            expected_luid is not None and expected_ids is not None
            and device_probe_luid == expected_luid and device_probe_ids == expected_ids
            and device_selection.get("logical_device_created") is True
            and device_selection.get("success") is True
            and isinstance(device_selection.get("vk_result"), int)
            and not isinstance(device_selection.get("vk_result"), bool)
            and device_selection.get("vk_result") == 0
            and device_queue_valid
        ),
        "presentation_probe_result_matches_candidate": (
            expected_luid is not None and expected_ids is not None
            and presentation_probe_luid == expected_luid
            and presentation_probe_ids == expected_ids
            and presentation_probe.get("success") is True
            and presentation_probe.get("surface_created") is True
            and presentation_probe.get("swapchain_created") is True
            and presentation_probe.get("frame_submitted") is True
            and presentation_probe.get("frame_presented") is True
            and queue_values_valid
            and isinstance(presentation_probe.get("vk_result"), int)
            and not isinstance(presentation_probe.get("vk_result"), bool)
            and presentation_probe.get("vk_result") == 0
            and isinstance(extent.get("width"), int)
            and not isinstance(extent.get("width"), bool)
            and extent.get("width") > 0
            and isinstance(extent.get("height"), int)
            and not isinstance(extent.get("height"), bool)
            and extent.get("height") > 0
            and presentation_probe.get("clear_method") in (
                "transfer_clear", "color_attachment_render_pass"
            )
        ),
        "device_runner_verification_passed": _all_required_checks_pass(
            device, _DEVICE_VERIFICATION_KEYS
        ),
        "presentation_runner_verification_passed": _all_required_checks_pass(
            presentation, _PRESENTATION_VERIFICATION_KEYS
        ),
        "device_result_reports_success": (
            device_result.get("success") is True
            and device_result.get("logical_device_and_graphics_queue_creation_verified") is True
        ),
        "presentation_result_reports_success": (
            presentation_result.get("success") is True
            and presentation_result.get("luid_bound_surface_swapchain_submit_present_verified") is True
            and device_candidate_luid == presentation_candidate_luid
        ),
        "device_result_keeps_qemu_selection_unapplied": (
            device_result.get("runtime_adapter_selection_applied") is False
            and device_result.get("render_adapter_luid") is None
            and device_result.get("presentation_adapter_luid") is None
        ),
        "presentation_result_keeps_qemu_selection_unapplied": (
            presentation_result.get("runtime_adapter_selection_applied") is False
            and presentation_result.get("qemu_render_adapter_luid") is None
            and presentation_result.get("qemu_presentation_adapter_luid") is None
        ),
        "presentation_result_keeps_human_visibility_unverified": (
            presentation_result.get("visual_output_human_verified") is False
        ),
        "presentation_result_keeps_display_route_unresolved": (
            presentation_result.get("display_routing_identity") == "unresolved"
        ),
        "presentation_result_metadata_matches_probe": device_metadata_matches,
    }

    device_checks = (
        "device_report_schema_valid",
        "device_inventory_hash_matches",
        "device_readiness_hash_matches",
        "device_request_luid_matches",
        "device_candidate_identity_matches",
        "device_probe_selection_matches_candidate",
        "device_runner_verification_passed",
        "device_result_reports_success",
        "device_result_keeps_qemu_selection_unapplied",
    )
    presentation_checks = (
        "presentation_report_schema_valid",
        "presentation_inventory_hash_matches",
        "presentation_readiness_hash_matches",
        "presentation_request_luid_matches",
        "presentation_candidate_identity_matches",
        "presentation_probe_result_matches_candidate",
        "presentation_runner_verification_passed",
        "presentation_result_reports_success",
        "presentation_result_keeps_qemu_selection_unapplied",
        "presentation_result_keeps_human_visibility_unverified",
        "presentation_result_keeps_display_route_unresolved",
        "presentation_result_metadata_matches_probe",
    )
    logical_device_verified = all(checks[name] for name in device_checks)
    api_presentation_verified = all(checks[name] for name in presentation_checks)
    pack_success = all(checks.values())

    report = {
        "schema_version": 1,
        "report_kind": "ff-gpu-vulkan-evidence-pack",
        "generated_at_utc": datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z"),
        "evidence": {
            "inventory": {
                "report_kind": inventory.get("report_kind"),
                "sha256": inventory_hash,
            },
            "readiness": {
                "report_kind": readiness.get("report_kind"),
                "sha256": readiness_hash,
            },
            "device_validation": {
                "report_kind": device.get("report_kind"),
                "sha256": device_hash,
            },
            "presentation_validation": {
                "report_kind": presentation.get("report_kind"),
                "sha256": presentation_hash,
            },
        },
        "candidate": {
            "adapter_luid": expected_luid,
            "description": readiness_candidate.get("description"),
            "vulkan_name": readiness_candidate.get("vulkan_name"),
            "vendor_id": f"0x{expected_ids[0]:04X}" if expected_ids else None,
            "device_id": f"0x{expected_ids[1]:04X}" if expected_ids else None,
        },
        "verification": checks,
        "result": {
            "success": pack_success,
            "status": (
                "standalone_vulkan_device_and_presentation_evidence_consistent"
                if pack_success else "evidence_pack_incomplete_or_inconsistent"
            ),
            "standalone_vulkan_logical_device_creation_verified": logical_device_verified,
            "standalone_win32_surface_swapchain_submit_present_verified": api_presentation_verified,
            "graphics_queue_family": present_graphics_queue if queue_values_valid else None,
            "present_queue_family": present_queue if queue_values_valid else None,
            "queue_families_distinct": (
                present_graphics_queue != present_queue if queue_values_valid else None
            ),
            "clear_method": presentation_probe.get("clear_method"),
            "runtime_adapter_selection_applied": False,
            "qemu_render_adapter_luid": None,
            "qemu_presentation_adapter_luid": None,
            "visual_output_human_verified": False,
            "display_routing_identity": "unresolved",
            "capture_relationship": (
                "separate_probe_reports_linked_by_inventory_readiness_hashes_and_adapter_identity"
            ),
            "same_process_or_session_verified": False,
        },
        "limitations": [
            "The device-creation and Win32 presentation reports are separate probe captures; this pack does not establish that they ran in the same process, session or workload.",
            "A successful vkQueuePresentKHR operation does not establish that a human saw the frame on the intended physical display.",
            "The reports do not identify the laptop panel or external monitor's physical presentation adapter, MUX route or cross-adapter copy path.",
            "Neither probe is connected to the inherited QEMU OpenGL/WGL renderer; QEMU runtime adapter selection remains unapplied.",
            "This aggregate does not prove Android guest boot, guest graphics ABI compatibility or Free Fire MAX compatibility.",
        ],
    }

    _write_report(Path(output_path), report)
    return report, 0 if pack_success else 1


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description="Join inventory, readiness, Vulkan device and Win32 presentation evidence."
    )
    parser.add_argument("--inventory", required=True, help="Exact host inventory JSON used for readiness")
    parser.add_argument("--readiness", required=True, help="Selection-readiness report for that inventory")
    parser.add_argument("--device-validation", required=True, help="run_selected_probe.py output JSON")
    parser.add_argument("--presentation-validation", required=True, help="run_present_probe.py output JSON")
    parser.add_argument("--output", required=True, help="Output aggregate evidence-pack JSON")
    args = parser.parse_args(argv)

    try:
        _, exit_code = assemble_evidence_pack(
            args.inventory,
            args.readiness,
            args.device_validation,
            args.presentation_validation,
            args.output,
        )
    except ProbeRunnerError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    print(f"FF-GPU Vulkan evidence-pack verification exit code: {exit_code}")
    print("QEMU runtime adapter selection applied: false")
    print("Human-visible output verified: false")
    print("Physical display routing identity: unresolved")
    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())

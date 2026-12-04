#!/usr/bin/env python3
"""Combine DXGI, Vulkan and WGL probe reports without inferring renderer routing."""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
import re
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


class HostReportError(ValueError):
    """Raised when a probe report is incomplete or internally inconsistent."""


_MATCHER_PATH = (
    Path(__file__).resolve().parents[1]
    / "match-adapters"
    / "match_adapters.py"
)


def _load_matcher():
    spec = importlib.util.spec_from_file_location(
        "ff_gpu_match_adapters", _MATCHER_PATH
    )
    if spec is None or spec.loader is None:
        raise HostReportError(f"cannot load adapter matcher: {_MATCHER_PATH}")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


_MATCHER = _load_matcher()


def _read_json(path: str | Path, label: str) -> tuple[dict[str, Any], Path]:
    source = Path(path)
    try:
        with source.open("r", encoding="utf-8-sig") as handle:
            value = json.load(handle)
    except OSError as exc:
        raise HostReportError(f"cannot read {label} report {source}: {exc}") from exc
    except json.JSONDecodeError as exc:
        raise HostReportError(
            f"{label} report {source}:{exc.lineno}:{exc.colno}: {exc.msg}"
        ) from exc

    if not isinstance(value, dict):
        raise HostReportError(f"{label} report must be a JSON object")
    if value.get("schema_version") != 1:
        raise HostReportError(f"{label} report must have schema_version=1")
    return value, source


def _sha256(path: Path) -> str:
    digest = hashlib.sha256()
    try:
        with path.open("rb") as handle:
            for block in iter(lambda: handle.read(1024 * 1024), b""):
                digest.update(block)
    except OSError as exc:
        raise HostReportError(f"cannot hash input {path}: {exc}") from exc
    return digest.hexdigest()


_CAPTURE_SESSION_ID_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$")
_CAPTURE_TIMESTAMP_RE = re.compile(r"^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z$")


def _read_capture_metadata(report: dict[str, Any], label: str) -> dict[str, Any] | None:
    """Read optional probe capture metadata without inferring provenance for legacy reports."""
    if "capture_metadata" not in report:
        return None
    metadata = report.get("capture_metadata")
    if not isinstance(metadata, dict):
        raise HostReportError(f"{label}.capture_metadata must be an object")
    captured_at = metadata.get("captured_at_utc")
    if not isinstance(captured_at, str) or _CAPTURE_TIMESTAMP_RE.fullmatch(captured_at) is None:
        raise HostReportError(
            f"{label}.capture_metadata.captured_at_utc must be UTC ISO-8601 with millisecond precision"
        )
    try:
        captured_at_value = datetime.strptime(
            captured_at, "%Y-%m-%dT%H:%M:%S.%fZ"
        ).replace(tzinfo=timezone.utc)
    except ValueError as exc:
        raise HostReportError(
            f"{label}.capture_metadata.captured_at_utc is not a valid calendar timestamp"
        ) from exc

    session_id = metadata.get("capture_session_id")
    if session_id is not None and (
        not isinstance(session_id, str)
        or _CAPTURE_SESSION_ID_RE.fullmatch(session_id) is None
    ):
        raise HostReportError(
            f"{label}.capture_metadata.capture_session_id must be null or a valid 1-64 character session ID"
        )
    return {
        "captured_at_utc": captured_at,
        "capture_session_id": session_id,
        "_captured_at_value": captured_at_value,
    }


def _build_probe_capture_consistency(
    reports: dict[str, dict[str, Any]],
    *,
    emulator_log_included: bool,
) -> dict[str, Any]:
    metadata_by_input: dict[str, dict[str, Any] | None] = {
        name: _read_capture_metadata(report, name)
        for name, report in reports.items()
    }
    if emulator_log_included:
        metadata_by_input.setdefault("emulator_log", None)
    present = {
        name: value for name, value in metadata_by_input.items()
        if value is not None
    }
    if not present:
        status = "legacy_capture_metadata_missing"
    elif len(present) != len(metadata_by_input):
        status = "capture_metadata_incomplete"
    else:
        session_ids = [value["capture_session_id"] for value in present.values()]
        if all(value is None for value in session_ids):
            status = "capture_session_id_not_provided"
        elif any(value is None for value in session_ids):
            status = "capture_session_id_incomplete"
        elif len(set(session_ids)) > 1:
            status = "mixed_capture_sessions"
        else:
            status = "consistent_capture_session"

    capture_times = [value["_captured_at_value"] for value in present.values()]
    complete_times = len(capture_times) == len(metadata_by_input)
    if complete_times and capture_times:
        earliest = min(capture_times)
        latest = max(capture_times)
        span_ms = int((latest - earliest).total_seconds() * 1000)
        earliest_text = earliest.isoformat(timespec="milliseconds").replace("+00:00", "Z")
        latest_text = latest.isoformat(timespec="milliseconds").replace("+00:00", "Z")
    else:
        span_ms = None
        earliest_text = None
        latest_text = None

    normalized_inputs = {
        name: (
            {
                "captured_at_utc": value["captured_at_utc"],
                "capture_session_id": value["capture_session_id"],
            }
            if value is not None else None
        )
        for name, value in metadata_by_input.items()
    }
    return {
        "status": status,
        "capture_session_id": (
            next(iter(present.values()))["capture_session_id"]
            if status == "consistent_capture_session" and present else None
        ),
        "inputs": normalized_inputs,
        "capture_time_span_ms": span_ms,
        "earliest_capture_at_utc": earliest_text,
        "latest_capture_at_utc": latest_text,
        "capture_times_complete": complete_times,
        "emulator_log_included_in_session_check": emulator_log_included,
        "emulator_log_provenance": (
            (
                "QEMU startup capture timestamp and optional session ID are parsed "
                "and included in the shared capture-consistency check"
                if metadata_by_input.get("emulator_log") is not None else
                "raw bytes are SHA-256 hashed; no recognized QEMU capture metadata was "
                "present, so emulator_log is represented as a missing input in the "
                "capture-consistency check"
            )
            if emulator_log_included else "not supplied"
        ),
        "meaning": (
            "Session IDs are operator-supplied labels; matching IDs and capture timestamps "
            "improve collection provenance but do not prove hardware identity or a GPU render route."
        ),
    }


def _require_bool(record: dict[str, Any], key: str, label: str) -> bool:
    value = record.get(key)
    if not isinstance(value, bool):
        raise HostReportError(f"{label}.{key} must be a boolean")
    return value


def _validate_dxgi(report: dict[str, Any]) -> list[dict[str, Any]]:
    adapters = report.get("adapters")
    if not isinstance(adapters, list):
        raise HostReportError("DXGI report must contain an adapters array")
    for index, adapter in enumerate(adapters):
        if not isinstance(adapter, dict):
            raise HostReportError(f"DXGI adapters[{index}] must be an object")
        output_count = adapter.get("attached_output_count")
        if isinstance(output_count, bool) or not isinstance(output_count, int) or output_count < 0:
            raise HostReportError(
                f"DXGI adapters[{index}].attached_output_count must be a non-negative integer"
            )
    return adapters


def _validate_vulkan(report: dict[str, Any]) -> tuple[bool, list[dict[str, Any]]]:
    available = report.get("vulkan_available")
    if not isinstance(available, bool):
        raise HostReportError("Vulkan report must contain boolean vulkan_available")

    devices = report.get("devices", [])
    if available and not isinstance(devices, list):
        raise HostReportError("available Vulkan report must contain a devices array")
    if not available:
        if devices not in (None, []):
            raise HostReportError(
                "unavailable Vulkan report must not claim enumerated devices"
            )
        devices = []
    for index, device in enumerate(devices):
        if not isinstance(device, dict):
            raise HostReportError(f"Vulkan devices[{index}] must be an object")
    return available, devices


def _validate_wgl(report: dict[str, Any]) -> dict[str, Any]:
    context_available = _require_bool(report, "context_available", "WGL")
    extension_available = _require_bool(
        report, "wgl_extension_string_available", "WGL"
    )

    capabilities = report.get("capabilities")
    if not isinstance(capabilities, dict):
        raise HostReportError("WGL report must contain a capabilities object")

    affinity_keys = (
        "wgl_nv_gpu_affinity_advertised",
        "wgl_amd_gpu_association_advertised",
    )
    for key in affinity_keys:
        value = capabilities.get(key)
        if extension_available:
            if not isinstance(value, bool):
                raise HostReportError(
                    f"WGL capabilities.{key} must be boolean when the extension string is available"
                )
        elif value is not None:
            raise HostReportError(
                f"WGL capabilities.{key} must be null when the extension string is unavailable"
            )

    if extension_available and not context_available:
        raise HostReportError(
            "WGL cannot report an extension string when context_available is false"
        )

    selection = report.get("adapter_selection")
    if not isinstance(selection, dict):
        raise HostReportError("WGL report must contain adapter_selection")
    if selection.get("applied") is not False:
        raise HostReportError("WGL capability inventory must not claim adapter selection")
    if selection.get("render_adapter_luid") is not None:
        raise HostReportError("WGL capability inventory must not claim a render-adapter LUID")

    return capabilities


def _validate_display_topology(report: dict[str, Any]) -> list[dict[str, Any]]:
    if report.get("capture_source") != "QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)":
        raise HostReportError("display topology capture_source must be QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)")
    if report.get("report_kind") != "ff-gpu-display-topology":
        raise HostReportError("display topology report_kind must be ff-gpu-display-topology")
    paths = report.get("paths")
    if not isinstance(paths, list):
        raise HostReportError("display topology report must contain a paths array")
    count = report.get("active_path_count")
    if isinstance(count, bool) or not isinstance(count, int) or count < 0 or count != len(paths):
        raise HostReportError("display topology active_path_count must match the paths array")
    for index, path in enumerate(paths):
        if not isinstance(path, dict):
            raise HostReportError(f"display topology paths[{index}] must be an object")
        if path.get("active") is not True:
            raise HostReportError(f"display topology paths[{index}] must be an active path")
        flags = path.get("path_flags")
        if isinstance(flags, bool) or not isinstance(flags, int) or flags < 0 or (flags & 0x1) == 0:
            raise HostReportError(f"display topology paths[{index}].path_flags must include DISPLAYCONFIG_PATH_ACTIVE")
        source = path.get("source")
        target = path.get("target")
        if not isinstance(source, dict) or not isinstance(target, dict):
            raise HostReportError(f"display topology paths[{index}] must contain source and target objects")
        for label, record, luid_field, id_field in (
            ("source", source, "adapter_luid", "source_id"),
            ("target", target, "adapter_luid", "target_id"),
        ):
            if _MATCHER.normalize_luid(record.get(luid_field)) is None:
                raise HostReportError(
                    f"display topology paths[{index}].{label}.{luid_field} must be a valid Windows LUID"
                )
            identifier = record.get(id_field)
            if isinstance(identifier, bool) or not isinstance(identifier, int) or identifier < 0:
                raise HostReportError(
                    f"display topology paths[{index}].{label}.{id_field} must be a non-negative integer"
                )
        available = target.get("target_available")
        if not isinstance(available, bool):
            raise HostReportError(
                f"display topology paths[{index}].target.target_available must be boolean"
            )
        technology = target.get("output_technology")
        if isinstance(technology, bool) or not isinstance(technology, int):
            raise HostReportError(
                f"display topology paths[{index}].target.output_technology must be an integer"
            )
    window_context = report.get("window_context")
    if window_context is not None:
        if not isinstance(window_context, dict):
            raise HostReportError("display topology window_context must be an object")
        if window_context.get("selection_method") not in (
            "explicit_hwnd", "pid_largest_visible_top_level_window"
        ):
            raise HostReportError("display topology window_context selection_method is invalid")
        process_id = window_context.get("process_id")
        if isinstance(process_id, bool) or not isinstance(process_id, int) or process_id <= 0:
            raise HostReportError("display topology window_context process_id must be a positive integer")
        hwnd = window_context.get("hwnd")
        if not isinstance(hwnd, str) or not hwnd.lower().startswith("0x"):
            raise HostReportError("display topology window_context hwnd must be a hexadecimal string")
        try:
            if int(hwnd[2:], 16) <= 0:
                raise ValueError("zero HWND")
        except ValueError as exc:
            raise HostReportError("display topology window_context hwnd must be a non-zero hexadecimal handle") from exc
        monitor = window_context.get("monitor")
        if not isinstance(monitor, dict):
            raise HostReportError("display topology window_context must contain a monitor object")
        monitor_name = monitor.get("gdi_device_name")
        if not isinstance(monitor_name, str) or not monitor_name:
            raise HostReportError("display topology window_context monitor GDI name must be non-empty")
        visible = window_context.get("window_visible")
        primary = monitor.get("is_primary")
        if not isinstance(visible, bool) or not isinstance(primary, bool):
            raise HostReportError("display topology window visibility and primary-monitor flags must be boolean")
        if window_context.get("monitor_selection_policy") != "MonitorFromWindow_largest_intersection_or_nearest":
            raise HostReportError("display topology window monitor-selection policy is unsupported")
        indices = window_context.get("matched_active_path_indices")
        count = window_context.get("matched_active_path_count")
        if not isinstance(indices, list):
            raise HostReportError("display topology window_context matched path indices must be an array")
        if isinstance(count, bool) or not isinstance(count, int) or count < 0 or count != len(indices):
            raise HostReportError("display topology window_context matched path count must match its index array")
        if any(
            isinstance(path_index, bool) or not isinstance(path_index, int)
            or not 0 <= path_index < len(paths)
            for path_index in indices
        ):
            raise HostReportError("display topology window_context contains an out-of-range path index")
        if len(set(indices)) != len(indices):
            raise HostReportError("display topology window_context path indices must be unique")
        for path_index in indices:
            source_name = paths[path_index]["source"].get("gdi_device_name")
            if not isinstance(source_name, str) or source_name.casefold() != monitor_name.casefold():
                raise HostReportError("display topology window_context path index does not belong to the selected monitor")
        expected_status = (
            "matched_active_display_path" if indices
            else "no_active_path_matches_window_monitor"
        )
        if window_context.get("path_match_status") != expected_status:
            raise HostReportError("display topology window_context path-match status is inconsistent")
        if window_context.get("window_render_adapter_luid") is not None:
            raise HostReportError("window-to-monitor mapping must not claim a window render-adapter LUID")
        if window_context.get("qemu_render_adapter_identity") != "unresolved":
            raise HostReportError("window-to-monitor mapping must leave QEMU render identity unresolved")
    return paths


def _correlate_display_adapter_luid(
    luid_value: Any, dxgi_by_luid: dict[str, list[dict[str, Any]]]
) -> dict[str, Any]:
    luid = _MATCHER.normalize_luid(luid_value)
    if luid is None:
        return {"status": "invalid_luid", "adapter_luid": None, "dxgi_adapter": None}
    matches = dxgi_by_luid.get(luid, [])
    if not matches:
        return {"status": "no_exact_dxgi_luid_match", "adapter_luid": luid, "dxgi_adapter": None}
    if len(matches) != 1:
        return {"status": "ambiguous_dxgi_luid", "adapter_luid": luid, "dxgi_adapter": None}
    adapter = matches[0]
    return {
        "status": "matched_exact_luid",
        "adapter_luid": luid,
        "dxgi_adapter": {
            "description": adapter.get("description"),
            "vendor_id": adapter.get("vendor_id"),
            "device_id": adapter.get("device_id"),
        },
    }


_GL_IDENTITY_SUCCESS_RE = re.compile(
    r'^\[FF-GPU\] host GL context identity: vendor="[^"]*" renderer="[^"]*" '
    r'version="[^"]*" GLSL="[^"]*"$'
)
_GL_IDENTITY_UNAVAILABLE_LINE = (
    "[FF-GPU] host GL context identity unavailable; current context/driver query failed"
)
_HDC_LOG_MARKER = "[FF-GPU] main WGL context HDC adapter association"
_HDC_SUCCESS_RE = re.compile(
    r"^\[FF-GPU\] main WGL context HDC adapter association: "
    r'luid=(0x[0-9a-fA-F]{8}):(0x[0-9a-fA-F]{8}) '
    r'vidpn_source_id=([0-9]+) open_status=(0x[0-9a-fA-F]{8}) '
    r'close_status=(0x[0-9a-fA-F]{8}); render_adapter_luid=unresolved$'
)
_HDC_OPEN_FAILURE_RE = re.compile(
    r"^\[FF-GPU\] main WGL context HDC adapter association unavailable: "
    r'D3DKMTOpenAdapterFromHdc status=(0x[0-9a-fA-F]{8}); '
    r'render_adapter_luid=unresolved$'
)
_HDC_API_UNAVAILABLE_RE = re.compile(
    r"^\[FF-GPU\] main WGL context HDC adapter association unavailable: "
    r'(.+); render_adapter_luid=unresolved$'
)

_EMULATOR_CAPTURE_METADATA_MARKER = "[FF-GPU] emulator capture metadata"
_EMULATOR_CAPTURE_METADATA_RE = re.compile(
    re.escape(_EMULATOR_CAPTURE_METADATA_MARKER)
    + r": captured_at_utc=(?P<captured_at_utc>\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z) "
    + r"capture_session_id=(?P<capture_session_id>\S+)$"
)


def parse_emulator_context_log(log_text: str) -> dict[str, Any]:
    """Parse runtime provenance and the main WGL identity/HDC association."""
    if not isinstance(log_text, str):
        raise HostReportError("emulator log content must be text")

    capture_lines = [
        line.strip() for line in log_text.splitlines()
        if _EMULATOR_CAPTURE_METADATA_MARKER in line
    ]
    if len(capture_lines) > 1:
        raise HostReportError("emulator log must contain at most one capture metadata record")
    capture_metadata = None
    if capture_lines:
        capture_match = _EMULATOR_CAPTURE_METADATA_RE.fullmatch(capture_lines[0])
        if capture_match is None:
            raise HostReportError("emulator log contains an unrecognized capture metadata record")
        captured_at = capture_match.group("captured_at_utc")
        raw_session_id = capture_match.group("capture_session_id")
        session_id = None if raw_session_id == "-" else raw_session_id
        validated_metadata = _read_capture_metadata(
            {"capture_metadata": {
                "captured_at_utc": captured_at,
                "capture_session_id": session_id,
            }},
            "emulator_log",
        )
        capture_metadata = {
            "captured_at_utc": validated_metadata["captured_at_utc"],
            "capture_session_id": validated_metadata["capture_session_id"],
        }

    identity_lines = [
        line.strip() for line in log_text.splitlines()
        if "[FF-GPU] host GL context identity" in line
    ]
    if len(identity_lines) != 1:
        raise HostReportError("emulator log must contain exactly one main GL context identity result")
    identity_line = identity_lines[0]
    identity_available = _GL_IDENTITY_SUCCESS_RE.fullmatch(identity_line) is not None
    if identity_available:
        identity_query = {"available": True, "unavailable_reason": None}
    elif identity_line == _GL_IDENTITY_UNAVAILABLE_LINE:
        identity_query = {
            "available": False,
            "unavailable_reason": "current_context_or_driver_query_failed",
        }
    else:
        raise HostReportError("emulator log contains an unrecognized main GL context identity result")
    hdc_lines = [
        line.strip() for line in log_text.splitlines()
        if _HDC_LOG_MARKER in line
    ]
    if not identity_available:
        if hdc_lines:
            raise HostReportError("emulator log must not contain an HDC association when the main GL identity query failed")
        mapping = {
            "attempted": False, "api_available": None, "mapping_succeeded": False,
            "adapter_luid": None, "vidpn_source_id": None, "open_status": None,
            "close_status": None, "unavailable_reason": "main_gl_identity_query_failed",
        }
    else:
        if len(hdc_lines) != 1:
            raise HostReportError("successful main GL identity query must be followed by exactly one HDC adapter association record")
        line = hdc_lines[0]
        success = _HDC_SUCCESS_RE.fullmatch(line)
        if success is not None:
            high, low, source_id, open_status, close_status = success.groups()
            luid = _MATCHER.normalize_luid(f"{high}:{low}")
            if luid is None:
                raise HostReportError("emulator log contains an invalid HDC-associated adapter LUID")
            mapping = {
                "attempted": True, "api_available": True, "mapping_succeeded": True,
                "adapter_luid": luid, "vidpn_source_id": int(source_id, 10),
                "open_status": int(open_status, 16), "close_status": int(close_status, 16),
                "unavailable_reason": None,
            }
        else:
            open_failure = _HDC_OPEN_FAILURE_RE.fullmatch(line)
            unavailable = _HDC_API_UNAVAILABLE_RE.fullmatch(line)
            if open_failure is not None:
                mapping = {
                    "attempted": True, "api_available": True, "mapping_succeeded": False,
                    "adapter_luid": None, "vidpn_source_id": None,
                    "open_status": int(open_failure.group(1), 16), "close_status": None,
                    "unavailable_reason": "D3DKMTOpenAdapterFromHdc_failed",
                }
            elif unavailable is not None:
                mapping = {
                    "attempted": True, "api_available": False, "mapping_succeeded": False,
                    "adapter_luid": None, "vidpn_source_id": None,
                    "open_status": None, "close_status": None,
                    "unavailable_reason": unavailable.group(1),
                }
            else:
                raise HostReportError("emulator log contains an unrecognized HDC adapter association record")
    result = {
        "schema_version": 1,
        "report_kind": "ff-gpu-emulator-context-identity",
        "context_scope": "main_compositor_wgl_context_current_hdc",
        "main_gl_identity_query": identity_query,
        "adapter_mapping": mapping,
        "render_adapter_luid": None,
        "render_adapter_identity": "unresolved",
    }
    if capture_metadata is not None:
        result["capture_metadata"] = capture_metadata
    return result


def _validate_emulator_context(report: dict[str, Any]) -> dict[str, Any]:
    if "capture_metadata" in report:
        _read_capture_metadata(report, "emulator_context")
    if report.get("report_kind") != "ff-gpu-emulator-context-identity":
        raise HostReportError("emulator context report_kind is invalid")
    if report.get("context_scope") != "main_compositor_wgl_context_current_hdc":
        raise HostReportError("emulator context scope is invalid")
    identity_query = report.get("main_gl_identity_query")
    if not isinstance(identity_query, dict):
        raise HostReportError("emulator context must contain main_gl_identity_query")
    identity_available = _require_bool(identity_query, "available", "emulator_context.main_gl_identity_query")
    identity_reason = identity_query.get("unavailable_reason")
    mapping = report.get("adapter_mapping")
    if not isinstance(mapping, dict):
        raise HostReportError("emulator context must contain adapter_mapping")
    attempted = _require_bool(mapping, "attempted", "emulator_context.adapter_mapping")
    api_available = mapping.get("api_available")
    succeeded = _require_bool(mapping, "mapping_succeeded", "emulator_context.adapter_mapping")
    luid = mapping.get("adapter_luid")
    source_id = mapping.get("vidpn_source_id")
    open_status = mapping.get("open_status")
    close_status = mapping.get("close_status")
    if not identity_available:
        if identity_reason != "current_context_or_driver_query_failed":
            raise HostReportError("failed main GL identity query must preserve its recognized failure reason")
        if attempted:
            raise HostReportError("HDC mapping must not be attempted when the main GL identity query failed")
        if api_available is not None or succeeded or any(value is not None for value in (luid, source_id, open_status, close_status)):
            raise HostReportError("unattempted HDC mapping must not claim API, adapter or status data")
        if mapping.get("unavailable_reason") != "main_gl_identity_query_failed":
            raise HostReportError("unattempted HDC mapping must identify the main GL identity query failure")
    else:
        if identity_reason is not None:
            raise HostReportError("available main GL identity query must not carry an unavailable reason")
        if not attempted:
            raise HostReportError("available main GL identity query must proceed to the HDC mapping diagnostic")
        if not isinstance(api_available, bool):
            raise HostReportError("attempted HDC mapping must report boolean api_available")
        if succeeded:
            if not api_available or _MATCHER.normalize_luid(luid) is None:
                raise HostReportError("successful HDC mapping requires an available API and valid adapter LUID")
            for field, value in (("vidpn_source_id", source_id), ("open_status", open_status), ("close_status", close_status)):
                if isinstance(value, bool) or not isinstance(value, int) or not 0 <= value <= 0xFFFFFFFF:
                    raise HostReportError(f"successful HDC mapping {field} must be uint32")
            if open_status != 0:
                raise HostReportError("successful HDC mapping must have zero open_status")
            if mapping.get("unavailable_reason") is not None:
                raise HostReportError("successful HDC mapping must not carry an unavailable reason")
        else:
            if luid is not None or source_id is not None:
                raise HostReportError("unsuccessful HDC mapping must not claim an adapter LUID or VidPn source ID")
            if not api_available and (open_status is not None or close_status is not None):
                raise HostReportError("unavailable D3DKMT API must not claim open/close status")
            if open_status is not None and (
                isinstance(open_status, bool) or not isinstance(open_status, int)
                or not 0 < open_status <= 0xFFFFFFFF
            ):
                raise HostReportError("failed HDC mapping open_status must be a non-zero uint32")
            if not isinstance(mapping.get("unavailable_reason"), str) or not mapping["unavailable_reason"]:
                raise HostReportError("failed HDC mapping must preserve its unavailable reason")
    if report.get("render_adapter_luid") is not None:
        raise HostReportError("emulator HDC context record must not claim a render-adapter LUID")
    if report.get("render_adapter_identity") != "unresolved":
        raise HostReportError("emulator HDC context record must leave render-adapter identity unresolved")
    return mapping


def _correlate_emulator_context(
    report: dict[str, Any],
    dxgi_by_luid: dict[str, list[dict[str, Any]]],
    display_paths: list[dict[str, Any]] | None,
    window_context: dict[str, Any] | None,
) -> dict[str, Any]:
    mapping = report["adapter_mapping"]
    result = dict(mapping)
    result["dxgi_adapter_correlation"] = None
    result["display_source_correlation"] = {
        "status": (
            "context_identity_unavailable" if not mapping["attempted"]
            else ("mapping_unavailable" if not mapping["mapping_succeeded"]
                  else "display_topology_not_supplied")
        ),
        "matched_active_path_indices": [],
        "matched_active_paths": [],
    }

    if mapping["mapping_succeeded"]:
        luid = _MATCHER.normalize_luid(mapping["adapter_luid"])
        result["adapter_luid"] = luid
        result["dxgi_adapter_correlation"] = _correlate_display_adapter_luid(
            luid, dxgi_by_luid
        )
        if display_paths is not None:
            source_id = mapping["vidpn_source_id"]
            matches = [
                (index, path)
                for index, path in enumerate(display_paths)
                if _MATCHER.normalize_luid(path["source"].get("adapter_luid")) == luid
                and path["source"].get("source_id") == source_id
            ]
            result["display_source_correlation"] = {
                "status": "matched_exact_adapter_luid_and_source_id"
                if matches else "no_matching_active_display_source",
                "matched_active_path_indices": [index for index, _ in matches],
                "matched_active_paths": [path for _, path in matches],
                "matching_policy": "exact normalized source adapter LUID and exact VidPn source ID",
            }

    hdc_path_indices = result["display_source_correlation"]["matched_active_path_indices"]
    window_path_indices = (
        list(window_context["matched_active_path_indices"])
        if window_context is not None else []
    )
    shared_path_indices = sorted(set(hdc_path_indices).intersection(window_path_indices))
    if not mapping["attempted"]:
        window_status = "context_identity_unavailable"
    elif not mapping["mapping_succeeded"]:
        window_status = "hdc_mapping_unavailable"
    elif window_context is None:
        window_status = "window_context_not_supplied"
    elif not window_path_indices:
        window_status = "window_monitor_active_path_unavailable"
    elif not hdc_path_indices:
        window_status = "hdc_active_source_path_unavailable"
    elif shared_path_indices:
        window_status = "matched_same_active_path"
    else:
        window_status = "hdc_source_path_not_on_window_monitor"

    window_monitor_correlation = {
        "status": window_status,
        "hdc_active_path_indices": hdc_path_indices,
        "window_monitor_active_path_indices": window_path_indices,
        "shared_active_path_indices": shared_path_indices,
        "matching_policy": (
            "intersection of active QueryDisplayConfig path indices from the same topology report"
        ),
    }

    return {
        "context_scope": report["context_scope"],
        "main_gl_identity_query": report["main_gl_identity_query"],
        "adapter_mapping": result,
        "window_monitor_correlation": window_monitor_correlation,
        "render_adapter_luid": None,
        "render_adapter_identity": "unresolved",
        "meaning": (
            "Main WGL GL identity-query status and, only when that query succeeds, D3DKMT mapping "
            "of the current HDC to its associated adapter/output. Its optional window-monitor "
            "cross-check compares active display-path records from the same QueryDisplayConfig "
            "capture. Neither mapping proves the OpenGL render adapter or selects a GPU."
        ),
    }


def build_host_report(
    dxgi: dict[str, Any],
    vulkan: dict[str, Any],
    wgl: dict[str, Any],
    *,
    input_hashes: dict[str, str] | None = None,
    generated_at_utc: str | None = None,
    display_topology: dict[str, Any] | None = None,
    emulator_context: dict[str, Any] | None = None,
) -> dict[str, Any]:
    """Build a provenance-aware aggregate while preserving unknown adapter routing."""
    if not isinstance(dxgi, dict) or dxgi.get("schema_version") != 1:
        raise HostReportError("DXGI report must have schema_version=1")
    if not isinstance(vulkan, dict) or vulkan.get("schema_version") != 1:
        raise HostReportError("Vulkan report must have schema_version=1")
    if not isinstance(wgl, dict) or wgl.get("schema_version") != 1:
        raise HostReportError("WGL report must have schema_version=1")

    dxgi_adapters = _validate_dxgi(dxgi)
    vulkan_available, vulkan_devices = _validate_vulkan(vulkan)
    wgl_capabilities = _validate_wgl(wgl)
    display_paths = None
    if display_topology is not None:
        if not isinstance(display_topology, dict) or display_topology.get("schema_version") != 1:
            raise HostReportError("display topology report must have schema_version=1")
        display_paths = _validate_display_topology(display_topology)

    emulator_context_mapping = None
    if emulator_context is not None:
        if not isinstance(emulator_context, dict) or emulator_context.get("schema_version") != 1:
            raise HostReportError("emulator context report must have schema_version=1")
        emulator_context_mapping = _validate_emulator_context(emulator_context)

    probe_reports = {"dxgi": dxgi, "vulkan": vulkan, "wgl": wgl}
    if display_topology is not None:
        probe_reports["display_topology"] = display_topology
    emulator_log_included = (
        emulator_context is not None
        or bool(input_hashes and "emulator_log" in input_hashes)
    )
    if emulator_log_included:
        probe_reports["emulator_log"] = emulator_context or {}
    probe_capture_consistency = _build_probe_capture_consistency(
        probe_reports,
        emulator_log_included=emulator_log_included,
    )

    try:
        correlations = _MATCHER.match_reports(
            {"schema_version": 1, "adapters": dxgi_adapters},
            {"schema_version": 1, "devices": vulkan_devices},
        )
    except _MATCHER.ReportError as exc:
        raise HostReportError(f"DXGI/Vulkan correlation failed: {exc}") from exc

    output_inventory = []
    for adapter in dxgi_adapters:
        output_inventory.append({
            "adapter_luid": adapter.get("adapter_luid"),
            "description": adapter.get("description"),
            "vendor_id": adapter.get("vendor_id"),
            "device_id": adapter.get("device_id"),
            "attached_output_count": adapter["attached_output_count"],
        })

    dxgi_by_luid: dict[str, list[dict[str, Any]]] = {}
    for adapter in dxgi_adapters:
        normalized = _MATCHER.normalize_luid(adapter.get("adapter_luid"))
        if normalized is not None:
            dxgi_by_luid.setdefault(normalized, []).append(adapter)

    windows_display_topology = None
    display_source_match_count = None
    display_target_match_count = None
    if display_paths is not None:
        correlated_paths = []
        display_source_match_count = 0
        display_target_match_count = 0
        for path in display_paths:
            source_match = _correlate_display_adapter_luid(
                path["source"].get("adapter_luid"), dxgi_by_luid
            )
            target_match = _correlate_display_adapter_luid(
                path["target"].get("adapter_luid"), dxgi_by_luid
            )
            if source_match["status"] == "matched_exact_luid":
                display_source_match_count += 1
            if target_match["status"] == "matched_exact_luid":
                display_target_match_count += 1
            correlated_paths.append({
                **path,
                "source_adapter_dxgi_correlation": source_match,
                "target_adapter_dxgi_correlation": target_match,
            })
        raw_window_context = display_topology.get("window_context")
        correlated_window_context = None
        if raw_window_context is not None:
            matched_paths = [
                correlated_paths[index]
                for index in raw_window_context["matched_active_path_indices"]
            ]
            source_luids = sorted({
                path["source"]["adapter_luid"] for path in matched_paths
            })
            target_luids = sorted({
                path["target"]["adapter_luid"] for path in matched_paths
            })
            correlated_window_context = {
                **raw_window_context,
                "matched_active_paths": matched_paths,
                "window_monitor_source_adapter_luids": source_luids,
                "window_monitor_target_adapter_luids": target_luids,
                "window_render_adapter_identity": "unresolved",
                "qemu_render_adapter_luid": None,
            }
        windows_display_topology = {
            "capture_source": display_topology.get("capture_source"),
            "active_path_count": len(display_paths),
            "paths": correlated_paths,
            "window_context": correlated_window_context,
            "qemu_window_path_identified": False,
            "meaning": (
                "Windows active desktop source-to-target topology. Optional window_context maps the "
                "monitor selected for a specific HWND to its source path; it is not the HWND's render "
                "adapter or a direct per-window GPU presentation trace."
            ),
        }

    correlated_emulator_context = None
    if emulator_context is not None:
        correlated_emulator_context = _correlate_emulator_context(
            emulator_context,
            dxgi_by_luid,
            display_paths,
            display_topology.get("window_context") if display_topology is not None else None,
        )

    context_available = bool(wgl["context_available"])
    extension_available = bool(wgl["wgl_extension_string_available"])
    summary = correlations["summary"]

    warnings = [
        "DXGI/Vulkan LUID matches correlate API inventory records only; they do not prove which GPU the emulator's WGL renderer uses.",
        "GL_VENDOR and GL_RENDERER strings are not Windows adapter LUIDs and are not matched to DXGI records by name.",
        "DXGI attached_output_count is an output inventory signal; it does not identify which adapter presents the emulator window or establish physical display wiring.",
        "No emulator render-adapter selection or presentation-adapter selection is asserted by this report.",
    ]
    if probe_capture_consistency["status"] == "mixed_capture_sessions":
        warnings.append(
            "Probe reports carry different capture_session_id values; cross-report correlations may describe different Windows display/adapter states."
        )
    elif probe_capture_consistency["status"] == "capture_session_id_incomplete":
        warnings.append(
            "At least one probe report is missing capture_session_id; a shared capture session could not be established."
        )
    elif probe_capture_consistency["status"] == "capture_session_id_not_provided":
        warnings.append(
            "Probe reports have timestamps but no capture_session_id; same-session provenance is not asserted."
        )
    elif probe_capture_consistency["status"] == "capture_metadata_incomplete":
        warnings.append(
            "One or more probe reports lack capture metadata; same-session and full capture-time consistency could not be verified."
        )
    elif probe_capture_consistency["status"] == "legacy_capture_metadata_missing":
        warnings.append(
            "Probe reports use the legacy schema without capture metadata; same-session provenance is unknown."
        )
    if correlated_emulator_context is not None:
        mapping = correlated_emulator_context["adapter_mapping"]
        if not mapping["attempted"]:
            warnings.append(
                "The QEMU main WGL GL identity query failed; the HDC/D3DKMT association was not attempted and no adapter or display source was inferred."
            )
        elif not mapping["mapping_succeeded"]:
            warnings.append(
                "The QEMU main WGL context HDC adapter association was attempted but unavailable; no adapter or display source was inferred."
            )
        else:
            warnings.append(
                "The QEMU main WGL context HDC mapping identifies the adapter/source associated with its native DC, not the physical GPU executing GL work; render-adapter identity remains unresolved."
            )
            if mapping["dxgi_adapter_correlation"]["status"] != "matched_exact_luid":
                warnings.append(
                    "The HDC-associated adapter LUID did not uniquely match DXGI inventory by exact LUID."
                )
            if mapping["close_status"] != 0:
                warnings.append(
                    "D3DKMTCloseAdapter reported a non-zero status after the HDC association was captured; inspect handle cleanup."
                )
            source_status = mapping["display_source_correlation"]["status"]
            if source_status == "no_matching_active_display_source":
                warnings.append(
                    "The HDC-associated adapter LUID and VidPn source ID did not match an active QueryDisplayConfig source path."
                )
            elif source_status == "display_topology_not_supplied":
                warnings.append(
                    "No display-topology report was supplied, so the HDC-associated VidPn source could not be joined to an active monitor path."
                )
    else:
        warnings.append(
            "The QEMU main WGL HDC adapter association log was not supplied; emulator HDC-to-DXGI/display correlation is unavailable."
        )
    if display_paths is not None:
        warnings.append(
            "QueryDisplayConfig active paths identify Windows desktop source-to-target topology; they do not identify a window's rendering adapter or prove a hardware MUX route."
        )
        if display_topology.get("window_context") is not None:
            warnings.append(
                "The selected HWND is mapped to the monitor with the largest window intersection (nearest fallback); its display source path is not evidence of the GPU that rendered the HWND."
            )
        if any(
            path["source_adapter_dxgi_correlation"]["status"] != "matched_exact_luid"
            or path["target_adapter_dxgi_correlation"]["status"] != "matched_exact_luid"
            for path in windows_display_topology["paths"]
        ):
            warnings.append(
                "One or more active display-path source/target LUIDs did not uniquely match a DXGI adapter; identity was left unresolved."
            )
    else:
        warnings.append("Windows active display topology was not captured; per-monitor source-adapter mapping is unavailable.")
    if not vulkan_available:
        warnings.append("Vulkan instance/device inventory was unavailable; no Vulkan device matches were attempted.")
    if not context_available:
        warnings.append("A default WGL context could not be created; GL identity and WGL capability data are unavailable.")
    elif not extension_available:
        warnings.append("The default WGL context did not expose an ARB/EXT extension string; vendor affinity capability is unknown.")

    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-host-graphics-inventory",
        "generated_at_utc": generated_at_utc or (
            datetime.now(timezone.utc).isoformat(timespec="seconds").replace("+00:00", "Z")
        ),
        "input_reports": input_hashes or {},
        "probe_capture_consistency": probe_capture_consistency,
        "summary": {
            "dxgi_adapter_count": len(dxgi_adapters),
            "vulkan_available": vulkan_available,
            "vulkan_device_count": len(vulkan_devices),
            "exact_luid_match_count": summary["matched_count"],
            "unmatched_dxgi_count": summary["unmatched_dxgi_count"],
            "unmatched_vulkan_count": summary["unmatched_vulkan_count"],
            "ambiguous_luid_count": summary["ambiguous_luid_count"],
            "identity_conflict_count": summary["identity_conflict_count"],
            "wgl_context_available": context_available,
            "wgl_extension_string_available": extension_available,
            "windows_display_topology_available": display_paths is not None,
            "probe_capture_session_status": probe_capture_consistency["status"],
            "probe_capture_time_span_ms": probe_capture_consistency["capture_time_span_ms"],
            "active_display_path_count": len(display_paths) if display_paths is not None else None,
            "display_path_source_adapter_dxgi_match_count": display_source_match_count,
            "display_path_target_adapter_dxgi_match_count": display_target_match_count,
            "window_context_available": (
                display_topology is not None and display_topology.get("window_context") is not None
            ),
            "window_monitor_matched_path_count": (
                display_topology["window_context"]["matched_active_path_count"]
                if display_topology is not None and display_topology.get("window_context") is not None
                else None
            ),
            "window_render_adapter_identity": "unresolved",
            "emulator_context_main_gl_identity_query_available": (
                emulator_context["main_gl_identity_query"]["available"]
                if emulator_context is not None else None
            ),
            "emulator_context_hdc_mapping_attempted": (
                emulator_context_mapping["attempted"]
                if emulator_context_mapping is not None else None
            ),
            "emulator_context_hdc_mapping_succeeded": (
                emulator_context_mapping["mapping_succeeded"]
                if emulator_context_mapping is not None else None
            ),
            "emulator_context_hdc_window_monitor_correlation_status": (
                correlated_emulator_context["window_monitor_correlation"]["status"]
                if correlated_emulator_context is not None else None
            ),
            "emulator_context_hdc_window_monitor_shared_path_count": (
                len(correlated_emulator_context["window_monitor_correlation"]["shared_active_path_indices"])
                if correlated_emulator_context is not None
                and correlated_emulator_context["window_monitor_correlation"]["status"] in (
                    "matched_same_active_path",
                    "hdc_source_path_not_on_window_monitor",
                    "hdc_active_source_path_unavailable",
                ) else None
            ),
            "emulator_context_hdc_dxgi_match_status": (
                correlated_emulator_context["adapter_mapping"]["dxgi_adapter_correlation"]["status"]
                if correlated_emulator_context is not None
                and correlated_emulator_context["adapter_mapping"]["dxgi_adapter_correlation"] is not None
                else None
            ),
            "emulator_context_hdc_active_source_path_count": (
                len(correlated_emulator_context["adapter_mapping"]["display_source_correlation"]["matched_active_path_indices"])
                if correlated_emulator_context is not None
                and correlated_emulator_context["adapter_mapping"]["display_source_correlation"]["status"]
                    == "matched_exact_adapter_luid_and_source_id"
                else (0 if correlated_emulator_context is not None
                      and correlated_emulator_context["adapter_mapping"]["display_source_correlation"]["status"]
                          == "no_matching_active_display_source" else None)
            ),
            "render_adapter_identity": "unresolved",
            "presentation_window_adapter_identity": "unresolved",
            "adapter_selection_applied": False,
        },
        "dxgi_adapters": dxgi_adapters,
        "vulkan_devices": vulkan_devices,
        "dxgi_output_inventory": {
            "meaning": "DXGI adapter records and their attached desktop-output counts; not the emulator window's actual presentation route.",
            "adapters": output_inventory,
            "presentation_window_adapter_luid": None,
        },
        "dxgi_vulkan_correlation": correlations,
        "windows_display_topology": windows_display_topology,
        "emulator_context": correlated_emulator_context,
        "default_wgl_context": {
            "context_available": context_available,
            "context_error": wgl.get("context_error"),
            "extension_source": wgl.get("extension_source"),
            "extension_string_available": extension_available,
            "wgl_extension_count": wgl.get("wgl_extension_count"),
            "gl_vendor": wgl.get("gl_vendor", ""),
            "gl_renderer": wgl.get("gl_renderer", ""),
            "gl_version": wgl.get("gl_version", ""),
            "capabilities": wgl_capabilities,
            "render_adapter_luid": None,
            "identity_binding": "not_correlated_to_dxgi_luid",
        },
        "vulkan_probe_selection": vulkan.get("selection"),
        "adapter_routing": {
            "emulator_render_adapter_luid": None,
            "emulator_presentation_adapter_luid": None,
            "render_adapter_status": "unresolved",
            "presentation_adapter_status": "unresolved",
            "selection_applied": False,
        },
        "warnings": warnings,
    }


def assemble_from_files(
    dxgi_path: str | Path,
    vulkan_path: str | Path,
    wgl_path: str | Path,
    display_topology_path: str | Path | None = None,
    emulator_log_path: str | Path | None = None,
) -> dict[str, Any]:
    dxgi, dxgi_file = _read_json(dxgi_path, "DXGI")
    vulkan, vulkan_file = _read_json(vulkan_path, "Vulkan")
    wgl, wgl_file = _read_json(wgl_path, "WGL")
    hashes = {
        "dxgi": {"file": dxgi_file.name, "sha256": _sha256(dxgi_file)},
        "vulkan": {"file": vulkan_file.name, "sha256": _sha256(vulkan_file)},
        "wgl": {"file": wgl_file.name, "sha256": _sha256(wgl_file)},
    }
    display_topology = None
    if display_topology_path is not None:
        display_topology, display_file = _read_json(display_topology_path, "display topology")
        hashes["display_topology"] = {
            "file": display_file.name,
            "sha256": _sha256(display_file),
        }
    emulator_context = None
    if emulator_log_path is not None:
        emulator_log = Path(emulator_log_path)
        try:
            log_bytes = emulator_log.read_bytes()
        except OSError as exc:
            raise HostReportError(f"cannot read emulator log {emulator_log}: {exc}") from exc
        emulator_context = parse_emulator_context_log(
            log_bytes.decode("utf-8-sig", errors="replace")
        )
        hashes["emulator_log"] = {
            "file": emulator_log.name,
            "sha256": hashlib.sha256(log_bytes).hexdigest(),
        }
    return build_host_report(
        dxgi, vulkan, wgl, input_hashes=hashes,
        display_topology=display_topology,
        emulator_context=emulator_context,
    )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Assemble DXGI, Vulkan, WGL, display topology and optional QEMU context evidence."
    )
    parser.add_argument("--dxgi", required=True, help="DXGI adapter-probe JSON")
    parser.add_argument("--vulkan", required=True, help="Vulkan device-probe JSON")
    parser.add_argument("--wgl", required=True, help="WGL capability-probe JSON")
    parser.add_argument("--display-topology", help="Optional QueryDisplayConfig active-path JSON")
    parser.add_argument("--emulator-log", help="Optional QEMU log containing one main WGL HDC adapter association record")
    parser.add_argument("--output", required=True, help="Output aggregate JSON path")
    args = parser.parse_args(argv)

    try:
        report = assemble_from_files(
            args.dxgi, args.vulkan, args.wgl, args.display_topology,
            args.emulator_log,
        )
        output = Path(args.output)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(
            json.dumps(report, indent=2, sort_keys=True) + "\n",
            encoding="utf-8",
        )
    except (HostReportError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    print(
        "Host GPU inventory assembled: "
        f"{report['summary']['dxgi_adapter_count']} DXGI adapter(s), "
        f"{report['summary']['vulkan_device_count']} Vulkan device(s), "
        f"{report['summary']['exact_luid_match_count']} exact LUID match(es), "
        f"{report['summary']['active_display_path_count'] if report['summary']['active_display_path_count'] is not None else 'no'} active display path(s)."
    )
    hdc_summary = report["emulator_context"]
    if hdc_summary is None:
        print("QEMU main WGL HDC adapter association: not captured")
    else:
        mapping = hdc_summary["adapter_mapping"]
        source_match = mapping["display_source_correlation"]
        if not mapping["attempted"]:
            print("QEMU main WGL HDC adapter association: not attempted (main GL identity query unavailable)")
            print("HDC association is not proof of the GL render adapter; emulator render and presentation identities remain unresolved.")
            return 0
        source_count = (
            len(source_match["matched_active_path_indices"])
            if source_match["status"] in (
                "matched_exact_adapter_luid_and_source_id",
                "no_matching_active_display_source",
            )
            else "not checked"
        )
        print(
            "QEMU main WGL HDC adapter association: "
            + ("captured" if mapping["mapping_succeeded"] else "unavailable")
            + f"; DXGI={mapping['dxgi_adapter_correlation']['status'] if mapping['dxgi_adapter_correlation'] else 'not attempted'}"
            + f"; active source paths={source_count}"
        )
    print("HDC association is not proof of the GL render adapter; emulator render and presentation identities remain unresolved.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

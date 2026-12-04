#!/usr/bin/env python3
"""Combine DXGI, Vulkan and WGL probe reports without inferring renderer routing."""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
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


def build_host_report(
    dxgi: dict[str, Any],
    vulkan: dict[str, Any],
    wgl: dict[str, Any],
    *,
    input_hashes: dict[str, str] | None = None,
    generated_at_utc: str | None = None,
    display_topology: dict[str, Any] | None = None,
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

    windows_display_topology = None
    display_source_match_count = None
    display_target_match_count = None
    if display_paths is not None:
        dxgi_by_luid: dict[str, list[dict[str, Any]]] = {}
        for adapter in dxgi_adapters:
            normalized = _MATCHER.normalize_luid(adapter.get("adapter_luid"))
            if normalized is not None:
                dxgi_by_luid.setdefault(normalized, []).append(adapter)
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

    context_available = bool(wgl["context_available"])
    extension_available = bool(wgl["wgl_extension_string_available"])
    summary = correlations["summary"]

    warnings = [
        "DXGI/Vulkan LUID matches correlate API inventory records only; they do not prove which GPU the emulator's WGL renderer uses.",
        "GL_VENDOR and GL_RENDERER strings are not Windows adapter LUIDs and are not matched to DXGI records by name.",
        "DXGI attached_output_count is an output inventory signal; it does not identify which adapter presents the emulator window or establish physical display wiring.",
        "No emulator render-adapter selection or presentation-adapter selection is asserted by this report.",
    ]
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
    return build_host_report(
        dxgi, vulkan, wgl, input_hashes=hashes,
        display_topology=display_topology,
    )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Assemble DXGI, Vulkan and WGL probes into one host inventory report."
    )
    parser.add_argument("--dxgi", required=True, help="DXGI adapter-probe JSON")
    parser.add_argument("--vulkan", required=True, help="Vulkan device-probe JSON")
    parser.add_argument("--wgl", required=True, help="WGL capability-probe JSON")
    parser.add_argument("--display-topology", help="Optional QueryDisplayConfig active-path JSON")
    parser.add_argument("--output", required=True, help="Output aggregate JSON path")
    args = parser.parse_args(argv)

    try:
        report = assemble_from_files(
            args.dxgi, args.vulkan, args.wgl, args.display_topology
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
    print("The Windows desktop display source mapping is not a QEMU HWND render/present identity.")
    print("Emulator render and presentation adapter identities remain unresolved.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

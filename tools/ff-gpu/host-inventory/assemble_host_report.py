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


def build_host_report(
    dxgi: dict[str, Any],
    vulkan: dict[str, Any],
    wgl: dict[str, Any],
    *,
    input_hashes: dict[str, str] | None = None,
    generated_at_utc: str | None = None,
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

    context_available = bool(wgl["context_available"])
    extension_available = bool(wgl["wgl_extension_string_available"])
    summary = correlations["summary"]

    warnings = [
        "DXGI/Vulkan LUID matches correlate API inventory records only; they do not prove which GPU the emulator's WGL renderer uses.",
        "GL_VENDOR and GL_RENDERER strings are not Windows adapter LUIDs and are not matched to DXGI records by name.",
        "DXGI attached_output_count is an output inventory signal; it does not identify which adapter presents the emulator window or establish physical display wiring.",
        "No emulator render-adapter selection or presentation-adapter selection is asserted by this report.",
    ]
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
) -> dict[str, Any]:
    dxgi, dxgi_file = _read_json(dxgi_path, "DXGI")
    vulkan, vulkan_file = _read_json(vulkan_path, "Vulkan")
    wgl, wgl_file = _read_json(wgl_path, "WGL")
    hashes = {
        "dxgi": {"file": dxgi_file.name, "sha256": _sha256(dxgi_file)},
        "vulkan": {"file": vulkan_file.name, "sha256": _sha256(vulkan_file)},
        "wgl": {"file": wgl_file.name, "sha256": _sha256(wgl_file)},
    }
    return build_host_report(dxgi, vulkan, wgl, input_hashes=hashes)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Assemble DXGI, Vulkan and WGL probes into one host inventory report."
    )
    parser.add_argument("--dxgi", required=True, help="DXGI adapter-probe JSON")
    parser.add_argument("--vulkan", required=True, help="Vulkan device-probe JSON")
    parser.add_argument("--wgl", required=True, help="WGL capability-probe JSON")
    parser.add_argument("--output", required=True, help="Output aggregate JSON path")
    args = parser.parse_args(argv)

    try:
        report = assemble_from_files(args.dxgi, args.vulkan, args.wgl)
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
        f"{report['summary']['exact_luid_match_count']} exact LUID match(es)."
    )
    print("Renderer and presentation adapter identities remain unresolved.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

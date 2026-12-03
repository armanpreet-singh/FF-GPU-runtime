#!/usr/bin/env python3
"""Correlate DXGI adapters with Vulkan physical devices using Windows LUIDs."""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path
from typing import Any


class ReportError(ValueError):
    """Raised when an input inventory report is malformed."""


_LUID_RE = re.compile(
    r"^(?:0x)?([0-9a-f]{1,8}):(?:0x)?([0-9a-f]{1,8})$",
    re.IGNORECASE,
)


def normalize_luid(value: Any) -> str | None:
    """Normalize a DXGI/Vulkan LUID formatted as HIGH:LOW into two uint32s."""
    if not isinstance(value, str):
        return None
    match = _LUID_RE.fullmatch(value.strip())
    if match is None:
        return None
    high, low = (int(part, 16) for part in match.groups())
    return f"0x{high:08X}:0x{low:08X}"


def _numeric_id(value: Any, field: str, source: str) -> int:
    if isinstance(value, bool):
        raise ReportError(f"{source}.{field} must be an integer or hexadecimal string")
    if isinstance(value, int):
        if 0 <= value <= 0xFFFFFFFF:
            return value
        raise ReportError(f"{source}.{field} is outside the uint32 range")
    if isinstance(value, str):
        text = value.strip()
        try:
            parsed = int(text, 0)
        except ValueError as exc:
            raise ReportError(
                f"{source}.{field} must be decimal or 0x-prefixed hexadecimal"
            ) from exc
        if 0 <= parsed <= 0xFFFFFFFF:
            return parsed
    raise ReportError(f"{source}.{field} must be a uint32 value")


def _load_report(path: str | Path, collection_key: str) -> tuple[dict, list[dict]]:
    report_path = Path(path)
    try:
        with report_path.open("r", encoding="utf-8-sig") as handle:
            report = json.load(handle)
    except OSError as exc:
        raise ReportError(f"cannot read {report_path}: {exc}") from exc
    except json.JSONDecodeError as exc:
        raise ReportError(
            f"{report_path}:{exc.lineno}:{exc.colno}: invalid JSON: {exc.msg}"
        ) from exc

    if not isinstance(report, dict):
        raise ReportError(f"{report_path} must contain a JSON object")
    if report.get("schema_version") != 1:
        raise ReportError(f"{report_path} must have schema_version=1")

    entries = report.get(collection_key)
    if not isinstance(entries, list):
        raise ReportError(
            f"{report_path} must contain a '{collection_key}' array"
        )
    for index, entry in enumerate(entries):
        if not isinstance(entry, dict):
            raise ReportError(
                f"{report_path}.{collection_key}[{index}] must be an object"
            )
    return report, entries


def _identity(record: dict, source: str) -> tuple[int, int]:
    return (
        _numeric_id(record.get("vendor_id"), "vendor_id", source),
        _numeric_id(record.get("device_id"), "device_id", source),
    )


def _record_label(record: dict, source: str) -> str:
    name = record.get("description") if source == "dxgi" else record.get("name")
    if not isinstance(name, str) or not name:
        name = f"{source} record"
    index = record.get("index", "?")
    return f"[{index}] {name}"


def match_reports(dxgi_report: dict, vulkan_report: dict) -> dict:
    """Return exact-LUID matches plus explicit unmatched/conflict diagnostics."""
    if not isinstance(dxgi_report, dict) or dxgi_report.get("schema_version") != 1:
        raise ReportError("DXGI report must be an object with schema_version=1")
    if not isinstance(vulkan_report, dict) or vulkan_report.get("schema_version") != 1:
        raise ReportError("Vulkan report must be an object with schema_version=1")

    dxgi_records = dxgi_report.get("adapters")
    vk_records = vulkan_report.get("devices")
    if not isinstance(dxgi_records, list):
        raise ReportError("DXGI report must contain an adapters array")
    if not isinstance(vk_records, list):
        raise ReportError("Vulkan report must contain a devices array")
    if any(not isinstance(item, dict) for item in dxgi_records):
        raise ReportError("each DXGI adapter entry must be an object")
    if any(not isinstance(item, dict) for item in vk_records):
        raise ReportError("each Vulkan device entry must be an object")

    dxgi_by_luid: dict[str, list[dict]] = defaultdict(list)
    vk_by_luid: dict[str, list[dict]] = defaultdict(list)
    invalid_vk: list[tuple[dict, str]] = []

    for record in dxgi_records:
        luid = normalize_luid(record.get("adapter_luid"))
        if luid is None:
            raise ReportError(
                f"DXGI {_record_label(record, 'dxgi')} has an invalid adapter_luid"
            )
        _identity(record, "dxgi")
        dxgi_by_luid[luid].append(record)

    for record in vk_records:
        valid_flag = record.get("device_luid_valid")
        if not isinstance(valid_flag, bool):
            raise ReportError(
                f"Vulkan {_record_label(record, 'vulkan')} must have a boolean "
                "device_luid_valid field"
            )
        _identity(record, "vulkan")
        if not valid_flag:
            invalid_vk.append((record, "vulkan_luid_unavailable"))
            continue
        luid = normalize_luid(record.get("device_luid"))
        if luid is None:
            invalid_vk.append((record, "vulkan_luid_invalid"))
            continue
        vk_by_luid[luid].append(record)

    matches: list[dict] = []
    ambiguous: list[dict] = []
    identity_conflicts: list[dict] = []
    unmatched_dxgi: list[dict] = []
    unmatched_vulkan: list[dict] = []

    all_luids = sorted(set(dxgi_by_luid) | set(vk_by_luid))
    for luid in all_luids:
        dxgi_items = dxgi_by_luid.get(luid, [])
        vk_items = vk_by_luid.get(luid, [])

        if len(dxgi_items) > 1 or len(vk_items) > 1:
            ambiguous.append({
                "luid": luid,
                "reason": "luid_not_unique",
                "dxgi_records": dxgi_items,
                "vulkan_records": vk_items,
            })
            continue

        if not dxgi_items:
            for item in vk_items:
                unmatched_vulkan.append({
                    "reason": "no_dxgi_adapter_with_same_luid",
                    "vulkan": item,
                })
            continue

        if not vk_items:
            for item in dxgi_items:
                unmatched_dxgi.append({
                    "reason": "no_vulkan_device_with_same_luid",
                    "dxgi": item,
                })
            continue

        dxgi_item = dxgi_items[0]
        vk_item = vk_items[0]
        dxgi_identity = _identity(dxgi_item, "dxgi")
        vk_identity = _identity(vk_item, "vulkan")
        if dxgi_identity != vk_identity:
            identity_conflicts.append({
                "luid": luid,
                "reason": "vendor_or_device_id_mismatch",
                "dxgi": dxgi_item,
                "vulkan": vk_item,
                "dxgi_vendor_id": f"0x{dxgi_identity[0]:04X}",
                "vulkan_vendor_id": f"0x{vk_identity[0]:04X}",
                "dxgi_device_id": f"0x{dxgi_identity[1]:04X}",
                "vulkan_device_id": f"0x{vk_identity[1]:04X}",
            })
            continue

        matches.append({
            "luid": luid,
            "match_method": "exact_adapter_luid",
            "identity_check": "vendor_and_device_ids_agree",
            "dxgi": dxgi_item,
            "vulkan": vk_item,
        })

    for item, reason in invalid_vk:
        unmatched_vulkan.append({"reason": reason, "vulkan": item})

    matches.sort(key=lambda item: item["luid"])
    ambiguous.sort(key=lambda item: item["luid"])
    identity_conflicts.sort(key=lambda item: item["luid"])

    summary = {
        "dxgi_adapter_count": len(dxgi_records),
        "vulkan_device_count": len(vk_records),
        "matched_count": len(matches),
        "unmatched_dxgi_count": len(unmatched_dxgi),
        "unmatched_vulkan_count": len(unmatched_vulkan),
        "ambiguous_luid_count": len(ambiguous),
        "identity_conflict_count": len(identity_conflicts),
    }

    return {
        "schema_version": 1,
        "matching_policy": (
            "Exact normalized adapter LUID; vendor_id and device_id must also agree. "
            "No name/index fallback is performed."
        ),
        "summary": summary,
        "matches": matches,
        "unmatched_dxgi": unmatched_dxgi,
        "unmatched_vulkan": unmatched_vulkan,
        "ambiguous": ambiguous,
        "identity_conflicts": identity_conflicts,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Match DXGI adapters to Vulkan devices using valid device LUIDs."
    )
    parser.add_argument("--dxgi", required=True, help="DXGI adapter-probe JSON file")
    parser.add_argument("--vulkan", required=True, help="Vulkan probe JSON file")
    parser.add_argument("--output", help="Write the match report to this JSON file")
    parser.add_argument(
        "--strict",
        action="store_true",
        help="Return exit code 1 unless every record has a unique identity match",
    )
    args = parser.parse_args(argv)

    try:
        _, dxgi_records = _load_report(args.dxgi, "adapters")
        _, vk_records = _load_report(args.vulkan, "devices")
        result = match_reports(
            {"schema_version": 1, "adapters": dxgi_records},
            {"schema_version": 1, "devices": vk_records},
        )
    except ReportError as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    rendered = json.dumps(result, indent=2, sort_keys=True)
    if args.output:
        try:
            Path(args.output).write_text(rendered + "\n", encoding="utf-8")
        except OSError as exc:
            print(f"error: cannot write {args.output}: {exc}", file=sys.stderr)
            return 2
    print(rendered)

    summary = result["summary"]
    has_issues = any(
        summary[key] != 0
        for key in (
            "unmatched_dxgi_count",
            "unmatched_vulkan_count",
            "ambiguous_luid_count",
            "identity_conflict_count",
        )
    )
    if args.strict and has_issues:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

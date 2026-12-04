#!/usr/bin/env python3
"""Verify the byte integrity and internal provenance of an FF-GPU host capture."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Mapping


_REQUIRED_PROBES = {"dxgi", "vulkan", "wgl"}
_ALLOWED_PROBES = _REQUIRED_PROBES | {"display_topology"}
_SHA256_RE = re.compile(r"^[0-9a-f]{64}$")
_TIMESTAMP_RE = re.compile(r"^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z$")
_SESSION_ID_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$")


class CaptureManifestError(ValueError):
    """Raised when a capture manifest is malformed or unsafe to interpret."""


def _require_object(value: Any, label: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise CaptureManifestError(f"{label} must be a JSON object")
    return value


def _require_string(value: Any, label: str) -> str:
    if not isinstance(value, str) or not value:
        raise CaptureManifestError(f"{label} must be a non-empty string")
    return value


def _require_sha256(value: Any, label: str) -> str:
    if not isinstance(value, str) or _SHA256_RE.fullmatch(value) is None:
        raise CaptureManifestError(f"{label} must be a lowercase SHA-256 digest")
    return value


def _require_timestamp(value: Any, label: str) -> str:
    if not isinstance(value, str) or _TIMESTAMP_RE.fullmatch(value) is None:
        raise CaptureManifestError(
            f"{label} must be a UTC timestamp with millisecond precision"
        )
    try:
        datetime.strptime(value, "%Y-%m-%dT%H:%M:%S.%fZ").replace(
            tzinfo=timezone.utc
        )
    except ValueError as exc:
        raise CaptureManifestError(f"{label} is not a valid calendar timestamp") from exc
    return value


def _require_duration(value: Any, label: str) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise CaptureManifestError(f"{label} must be a non-negative number")
    if not math.isfinite(value) or value < 0:
        raise CaptureManifestError(f"{label} must be a finite non-negative number")
    return float(value)


def _require_basename(value: Any, label: str) -> str:
    name = _require_string(value, label)
    if (
        name in {".", ".."}
        or Path(name).name != name
        or "/" in name
        or "\\" in name
    ):
        raise CaptureManifestError(
            f"{label} must be a filename inside the capture directory, not a path"
        )
    return name


def _sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def _read_json_object(path: Path, label: str) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise CaptureManifestError(f"cannot read {label} as JSON: {exc}") from exc
    return _require_object(value, label)


def _resolve_capture_file(root: Path, filename: str, label: str) -> Path | None:
    candidate = root / filename
    try:
        resolved = candidate.resolve(strict=True)
    except FileNotFoundError:
        return None
    except OSError as exc:
        raise CaptureManifestError(f"cannot resolve {label}: {exc}") from exc
    if resolved.parent != root:
        raise CaptureManifestError(
            f"{label} resolves outside the capture directory"
        )
    if not resolved.is_file():
        return None
    return resolved


def _record_check(
    checks: list[dict[str, Any]],
    issues: list[dict[str, str]],
    *,
    kind: str,
    filename: str,
    expected: str,
    actual: str | None,
) -> bool:
    if actual is None:
        checks.append({
            "kind": kind,
            "file": filename,
            "expected_sha256": expected,
            "actual_sha256": None,
            "status": "missing",
        })
        issues.append({
            "code": "artifact_missing",
            "message": f"{kind} artifact is missing: {filename}",
        })
        return False

    matched = actual == expected
    checks.append({
        "kind": kind,
        "file": filename,
        "expected_sha256": expected,
        "actual_sha256": actual,
        "status": "match" if matched else "mismatch",
    })
    if not matched:
        issues.append({
            "code": "hash_mismatch",
            "message": f"{kind} SHA-256 does not match the manifest: {filename}",
        })
    return matched


def _verify_capture_file(
    root: Path,
    filename: str,
    expected_sha256: str,
    label: str,
    checks: list[dict[str, Any]],
    issues: list[dict[str, str]],
) -> Path | None:
    path = _resolve_capture_file(root, filename, label)
    if path is None:
        _record_check(
            checks, issues, kind=label, filename=filename,
            expected=expected_sha256, actual=None,
        )
        return None
    try:
        actual = _sha256_file(path)
    except OSError as exc:
        issues.append({
            "code": "artifact_unreadable",
            "message": f"cannot hash {label} artifact {filename}: {exc}",
        })
        return None
    _record_check(
        checks, issues, kind=label, filename=filename,
        expected=expected_sha256, actual=actual,
    )
    return path


def _verify_external_file(
    path_value: str | Path,
    expected_filename: str,
    expected_sha256: str,
    label: str,
    checks: list[dict[str, Any]],
    issues: list[dict[str, str]],
) -> None:
    path = Path(path_value)
    if path.name != expected_filename:
        issues.append({
            "code": "external_filename_mismatch",
            "message": (
                f"provided {label} filename {path.name!r} does not match "
                f"manifest filename {expected_filename!r}"
            ),
        })
        checks.append({
            "kind": label,
            "file": expected_filename,
            "provided_file": path.name,
            "expected_sha256": expected_sha256,
            "actual_sha256": None,
            "status": "filename_mismatch",
        })
        return
    if not path.is_file():
        _record_check(
            checks, issues, kind=label, filename=expected_filename,
            expected=expected_sha256, actual=None,
        )
        return
    try:
        actual = _sha256_file(path)
    except OSError as exc:
        issues.append({
            "code": "artifact_unreadable",
            "message": f"cannot hash external {label} {path.name}: {exc}",
        })
        return
    _record_check(
        checks, issues, kind=label, filename=expected_filename,
        expected=expected_sha256, actual=actual,
    )


def verify_capture_manifest(
    manifest_path: str | Path,
    *,
    probe_executables: Mapping[str, str | Path] | None = None,
    emulator_log: str | Path | None = None,
) -> dict[str, Any]:
    """Verify capture-directory files and optional external executable/log copies."""
    manifest_file = Path(manifest_path).resolve(strict=True)
    if not manifest_file.is_file():
        raise CaptureManifestError("manifest path must identify a regular file")
    root = manifest_file.parent.resolve(strict=True)
    manifest = _read_json_object(manifest_file, "capture manifest")

    if isinstance(manifest.get("schema_version"), bool) or manifest.get("schema_version") != 1:
        raise CaptureManifestError("capture manifest schema_version must be 1")
    if manifest.get("report_kind") != "ff-gpu-host-capture-manifest":
        raise CaptureManifestError("file is not an FF-GPU host capture manifest")

    session_id = _require_string(
        manifest.get("capture_session_id"), "capture_session_id"
    )
    if _SESSION_ID_RE.fullmatch(session_id) is None:
        raise CaptureManifestError("capture_session_id has an invalid format")
    _require_timestamp(manifest.get("capture_started_at_utc"), "capture_started_at_utc")
    _require_timestamp(manifest.get("capture_finished_at_utc"), "capture_finished_at_utc")
    _require_duration(manifest.get("capture_duration_ms"), "capture_duration_ms")
    timeout = manifest.get("timeout_seconds_per_probe")
    if isinstance(timeout, bool) or not isinstance(timeout, int) or not 1 <= timeout <= 300:
        raise CaptureManifestError(
            "timeout_seconds_per_probe must be an integer from 1 to 300"
        )
    _require_string(manifest.get("integrity_scope"), "integrity_scope")

    probes = _require_object(manifest.get("probes"), "probes")
    if not _REQUIRED_PROBES.issubset(probes):
        missing = sorted(_REQUIRED_PROBES - set(probes))
        raise CaptureManifestError(
            "manifest is missing required probes: " + ", ".join(missing)
        )
    unknown = sorted(set(probes) - _ALLOWED_PROBES)
    if unknown:
        raise CaptureManifestError(
            "manifest contains unknown probe labels: " + ", ".join(unknown)
        )

    supplied_executables: dict[str, str | Path] = {}
    for supplied_label, executable_path in dict(probe_executables or {}).items():
        normalized_label = supplied_label.replace("-", "_")
        if normalized_label in supplied_executables:
            raise CaptureManifestError(
                f"multiple executable paths supplied for {normalized_label}"
            )
        supplied_executables[normalized_label] = executable_path
    unknown_executables = sorted(set(supplied_executables) - set(probes))
    if unknown_executables:
        raise CaptureManifestError(
            "executable paths supplied for unknown probes: "
            + ", ".join(unknown_executables)
        )
    if emulator_log is not None and "emulator_log" not in manifest:
        raise CaptureManifestError(
            "an emulator log was supplied but the manifest has no emulator_log record"
        )

    checks: list[dict[str, Any]] = []
    issues: list[dict[str, str]] = []
    not_rechecked: list[str] = []

    for label, raw_metadata in probes.items():
        metadata = _require_object(raw_metadata, f"probes.{label}")
        executable_name = _require_basename(
            metadata.get("executable_file"), f"probes.{label}.executable_file"
        )
        executable_hash = _require_sha256(
            metadata.get("executable_sha256"),
            f"probes.{label}.executable_sha256",
        )
        arguments = metadata.get("command_arguments")
        if arguments != ["--json", "--capture-session-id", session_id]:
            raise CaptureManifestError(
                f"probes.{label}.command_arguments do not match the capture contract"
            )
        exit_code = metadata.get("exit_code")
        if isinstance(exit_code, bool) or not isinstance(exit_code, int) or exit_code != 0:
            raise CaptureManifestError(f"probes.{label}.exit_code must be zero")
        _require_timestamp(metadata.get("started_at_utc"), f"probes.{label}.started_at_utc")
        _require_timestamp(metadata.get("finished_at_utc"), f"probes.{label}.finished_at_utc")
        _require_timestamp(metadata.get("captured_at_utc"), f"probes.{label}.captured_at_utc")
        _require_duration(metadata.get("duration_ms"), f"probes.{label}.duration_ms")
        if metadata.get("capture_session_id") != session_id:
            raise CaptureManifestError(
                f"probes.{label}.capture_session_id does not match the manifest"
            )

        report_name = _require_basename(
            metadata.get("report_file"), f"probes.{label}.report_file"
        )
        report_hash = _require_sha256(
            metadata.get("report_sha256"), f"probes.{label}.report_sha256"
        )
        report_path = _verify_capture_file(
            root, report_name, report_hash, f"{label}_report", checks, issues
        )
        if report_path is not None:
            try:
                report = _read_json_object(report_path, f"{label} probe report")
                report_metadata = _require_object(
                    report.get("capture_metadata"),
                    f"{label} report capture_metadata",
                )
                if isinstance(report.get("schema_version"), bool) or report.get("schema_version") != 1:
                    raise CaptureManifestError(
                        f"{label} report schema_version must be 1"
                    )
                if report_metadata.get("capture_session_id") != session_id:
                    issues.append({
                        "code": "probe_session_mismatch",
                        "message": f"{label} report session ID does not match the manifest",
                    })
                if report_metadata.get("captured_at_utc") != metadata["captured_at_utc"]:
                    issues.append({
                        "code": "probe_timestamp_mismatch",
                        "message": f"{label} report timestamp does not match the manifest",
                    })
            except CaptureManifestError as exc:
                issues.append({
                    "code": "probe_report_invalid",
                    "message": str(exc),
                })

        if label in supplied_executables:
            _verify_external_file(
                supplied_executables[label], executable_name, executable_hash,
                f"{label}_executable", checks, issues,
            )
        else:
            not_rechecked.append(f"probe_executable:{label}")

    aggregate = _require_object(manifest.get("aggregate_report"), "aggregate_report")
    aggregate_name = _require_basename(
        aggregate.get("file"), "aggregate_report.file"
    )
    aggregate_hash = _require_sha256(
        aggregate.get("sha256"), "aggregate_report.sha256"
    )
    aggregate_path = _verify_capture_file(
        root, aggregate_name, aggregate_hash, "aggregate_report", checks, issues
    )
    aggregate_input_reports: dict[str, Any] | None = None
    if aggregate_path is not None:
        try:
            aggregate_json = _read_json_object(aggregate_path, "aggregate report")
            aggregate_input_reports = _require_object(
                aggregate_json.get("input_reports"), "aggregate input_reports"
            )
            for label, metadata in probes.items():
                expected_file = metadata["report_file"]
                expected_hash = metadata["report_sha256"]
                input_record = aggregate_input_reports.get(label)
                if not isinstance(input_record, dict):
                    issues.append({
                        "code": "aggregate_input_missing",
                        "message": f"aggregate input_reports is missing {label}",
                    })
                    continue
                if (
                    input_record.get("file") != expected_file
                    or input_record.get("sha256") != expected_hash
                ):
                    issues.append({
                        "code": "aggregate_input_mismatch",
                        "message": (
                            f"aggregate {label} input filename/hash does not match "
                            "the corresponding manifest probe record"
                        ),
                    })
        except CaptureManifestError as exc:
            issues.append({
                "code": "aggregate_invalid",
                "message": str(exc),
            })

    log_record = manifest.get("emulator_log")
    if log_record is not None:
        log_record = _require_object(log_record, "emulator_log")
        log_name = _require_basename(log_record.get("file"), "emulator_log.file")
        log_hash = _require_sha256(log_record.get("sha256"), "emulator_log.sha256")
        if log_record.get("captured_at_utc") is not None:
            _require_timestamp(log_record["captured_at_utc"], "emulator_log.captured_at_utc")
        log_session_id = log_record.get("capture_session_id")
        if log_session_id is not None and (
            not isinstance(log_session_id, str)
            or _SESSION_ID_RE.fullmatch(log_session_id) is None
        ):
            raise CaptureManifestError(
                "emulator_log.capture_session_id has an invalid format"
            )
        if aggregate_input_reports is not None:
            aggregate_log = aggregate_input_reports.get("emulator_log")
            if (
                not isinstance(aggregate_log, dict)
                or aggregate_log.get("file") != log_name
                or aggregate_log.get("sha256") != log_hash
            ):
                issues.append({
                    "code": "aggregate_emulator_log_mismatch",
                    "message": "aggregate emulator_log filename/hash does not match the manifest",
                })
        if emulator_log is not None:
            _verify_external_file(
                emulator_log, log_name, log_hash, "emulator_log", checks, issues
            )
        else:
            not_rechecked.append("emulator_log")
    elif (
        aggregate_input_reports is not None
        and "emulator_log" in aggregate_input_reports
    ):
        issues.append({
            "code": "aggregate_emulator_log_unexpected",
            "message": "aggregate contains an emulator_log input absent from the manifest",
        })

    status = "failed" if issues else "verified"
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-host-capture-verification",
        "status": status,
        "capture_session_id": session_id,
        "manifest_file": manifest_file.name,
        "checks": checks,
        "external_artifacts_not_rechecked": not_rechecked,
        "issues": issues,
        "interpretation": (
            "Verified checks establish that the checked bytes match the manifest "
            "and that stored probe/aggregate provenance agrees. They do not "
            "authenticate publishers, prove executable safety, identify the GPU "
            "executing OpenGL work or establish physical display behavior. "
            "The manifest is not self-hashed."
        ),
    }


def _parse_executable_mapping(value: str) -> tuple[str, str]:
    if "=" not in value:
        raise argparse.ArgumentTypeError("expected LABEL=PATH for --probe-executable")
    label, path = value.split("=", 1)
    if label not in _ALLOWED_PROBES or not path:
        raise argparse.ArgumentTypeError(
            "probe label must be dxgi, vulkan, wgl or display_topology and PATH must be non-empty"
        )
    return label, path


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Verify the hashes and internal provenance of an FF-GPU host capture."
    )
    parser.add_argument("manifest", help="Path to capture-manifest.json")
    parser.add_argument(
        "--probe-executable",
        action="append",
        default=[],
        type=_parse_executable_mapping,
        metavar="LABEL=PATH",
        help="Optional current probe executable to re-hash; may be repeated",
    )
    parser.add_argument(
        "--emulator-log",
        help="Optional original QEMU log to re-hash when it was part of the capture",
    )
    args = parser.parse_args(argv)

    executable_paths: dict[str, str] = {}
    for label, path in args.probe_executable:
        if label in executable_paths:
            parser.error(f"--probe-executable supplied more than once for {label}")
        executable_paths[label] = path

    try:
        result = verify_capture_manifest(
            args.manifest,
            probe_executables=executable_paths,
            emulator_log=args.emulator_log,
        )
    except (CaptureManifestError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    print(json.dumps(result, indent=2, sort_keys=True))
    return 0 if result["status"] == "verified" else 1


if __name__ == "__main__":
    raise SystemExit(main())

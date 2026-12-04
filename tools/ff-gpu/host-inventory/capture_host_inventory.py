#!/usr/bin/env python3
"""Run FF-GPU host probes with one capture-session ID and assemble the results."""

from __future__ import annotations

import argparse
import hashlib
import json
import platform
import re
import subprocess
import sys
import time
import uuid
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Callable

from assemble_host_report import HostReportError, assemble_from_files


_CAPTURE_SESSION_ID_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$")
_CAPTURE_TIMESTAMP_RE = re.compile(
    r"^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z$"
)


class HostCaptureError(RuntimeError):
    """Raised when a probe cannot produce a valid report for this capture."""


def new_capture_session_id() -> str:
    """Return a fresh operator-visible session label."""
    return f"ffgpu-{uuid.uuid4().hex}"


def validate_capture_session_id(value: str) -> str:
    """Validate the shared token accepted by the native probes and QEMU."""
    if not isinstance(value, str) or _CAPTURE_SESSION_ID_RE.fullmatch(value) is None:
        raise HostCaptureError(
            "capture session ID must be 1-64 ASCII letters, digits, periods, "
            "underscores or hyphens and begin with a letter or digit"
        )
    return value


def _utc_timestamp() -> str:
    return datetime.now(timezone.utc).isoformat(timespec="milliseconds").replace("+00:00", "Z")


def _sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    try:
        with path.open("rb") as handle:
            for block in iter(lambda: handle.read(1024 * 1024), b""):
                digest.update(block)
    except OSError as exc:
        raise HostCaptureError(f"cannot hash capture artifact {path}: {exc}") from exc
    return digest.hexdigest()


def _write_json_atomic(path: Path, value: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    try:
        temporary.write_text(
            json.dumps(value, indent=2, sort_keys=True) + "\n",
            encoding="utf-8",
            newline="\n",
        )
        temporary.replace(path)
    finally:
        if temporary.exists():
            temporary.unlink()


def _validate_probe_report(
    label: str,
    payload: Any,
    expected_session_id: str,
) -> dict[str, Any]:
    if not isinstance(payload, dict):
        raise HostCaptureError(f"{label} probe JSON must be an object")
    if payload.get("schema_version") != 1:
        raise HostCaptureError(f"{label} probe must report schema_version=1")

    metadata = payload.get("capture_metadata")
    if not isinstance(metadata, dict):
        raise HostCaptureError(f"{label} probe did not emit capture_metadata")
    captured_at = metadata.get("captured_at_utc")
    if not isinstance(captured_at, str) or _CAPTURE_TIMESTAMP_RE.fullmatch(captured_at) is None:
        raise HostCaptureError(
            f"{label} probe emitted an invalid UTC capture timestamp"
        )
    try:
        datetime.strptime(
            captured_at, "%Y-%m-%dT%H:%M:%S.%fZ"
        ).replace(tzinfo=timezone.utc)
    except ValueError as exc:
        raise HostCaptureError(
            f"{label} probe emitted an invalid calendar capture timestamp"
        ) from exc

    actual_session_id = metadata.get("capture_session_id")
    if actual_session_id != expected_session_id:
        raise HostCaptureError(
            f"{label} probe capture session mismatch: expected "
            f"{expected_session_id!r}, received {actual_session_id!r}"
        )
    return payload


def _run_probe(
    label: str,
    executable: Path,
    session_id: str,
    timeout_seconds: int,
    run_process: Callable[..., subprocess.CompletedProcess] | None,
) -> tuple[dict[str, Any], dict[str, Any]]:
    if not executable.is_file():
        raise HostCaptureError(f"{label} probe executable does not exist: {executable}")

    command = [
        str(executable),
        "--json",
        "--capture-session-id",
        session_id,
    ]
    executable_sha256 = _sha256_file(executable)
    started_at_utc = _utc_timestamp()
    started_counter = time.perf_counter()
    invoke = subprocess.run if run_process is None else run_process
    try:
        completed = invoke(
            command,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout_seconds,
            check=False,
        )
    except subprocess.TimeoutExpired as exc:
        raise HostCaptureError(
            f"{label} probe exceeded the {timeout_seconds}-second timeout"
        ) from exc
    except OSError as exc:
        raise HostCaptureError(f"could not start {label} probe: {exc}") from exc

    if completed.returncode != 0:
        diagnostic = (completed.stderr or "").strip()
        if len(diagnostic) > 1600:
            diagnostic = diagnostic[-1600:]
        suffix = f"; stderr: {diagnostic}" if diagnostic else ""
        raise HostCaptureError(
            f"{label} probe exited with code {completed.returncode}{suffix}"
        )

    try:
        payload = json.loads((completed.stdout or "").lstrip("\ufeff"))
    except json.JSONDecodeError as exc:
        diagnostic = (completed.stderr or "").strip()
        if len(diagnostic) > 1000:
            diagnostic = diagnostic[-1000:]
        suffix = f"; stderr: {diagnostic}" if diagnostic else ""
        raise HostCaptureError(
            f"{label} probe did not emit valid JSON: {exc.msg}{suffix}"
        ) from exc

    report = _validate_probe_report(label, payload, session_id)
    finished_at_utc = _utc_timestamp()
    duration_ms = round((time.perf_counter() - started_counter) * 1000, 3)
    execution = {
        "executable_file": executable.name,
        "executable_sha256": executable_sha256,
        "command_arguments": command[1:],
        "exit_code": completed.returncode,
        "started_at_utc": started_at_utc,
        "finished_at_utc": finished_at_utc,
        "duration_ms": duration_ms,
    }
    return report, execution


def capture_host_inventory(
    *,
    dxgi_probe: str | Path,
    vulkan_probe: str | Path,
    wgl_probe: str | Path,
    output_directory: str | Path,
    display_topology_probe: str | Path | None = None,
    emulator_log: str | Path | None = None,
    capture_session_id: str | None = None,
    timeout_seconds: int = 30,
    run_process: Callable[..., subprocess.CompletedProcess] | None = None,
) -> dict[str, Any]:
    """Capture each available probe with one ID, then assemble a provenance report."""
    if isinstance(timeout_seconds, bool) or not isinstance(timeout_seconds, int):
        raise HostCaptureError("probe timeout must be an integer")
    if not 1 <= timeout_seconds <= 300:
        raise HostCaptureError("probe timeout must be between 1 and 300 seconds")

    session_id = validate_capture_session_id(
        capture_session_id if capture_session_id is not None
        else new_capture_session_id()
    )
    probes: list[tuple[str, Path, str]] = [
        ("dxgi", Path(dxgi_probe), "dxgi-report.json"),
        ("vulkan", Path(vulkan_probe), "vulkan-report.json"),
        ("wgl", Path(wgl_probe), "wgl-report.json"),
    ]
    if display_topology_probe is not None:
        probes.append((
            "display_topology",
            Path(display_topology_probe),
            "display-topology-report.json",
        ))

    # Check every executable before starting the first probe. This avoids
    # leaving a partial capture merely because a later tool path was mistyped.
    for label, executable, _ in probes:
        if not executable.is_file():
            raise HostCaptureError(
                f"{label} probe executable does not exist: {executable}"
            )

    if emulator_log is not None and not Path(emulator_log).is_file():
        raise HostCaptureError(f"QEMU emulator log does not exist: {emulator_log}")

    session_directory = Path(output_directory) / session_id
    try:
        # A session directory is immutable once created: refusing reuse prevents
        # a failed retry from leaving an older aggregate beside fresh probe files.
        session_directory.mkdir(parents=True, exist_ok=False)
    except FileExistsError as exc:
        raise HostCaptureError(
            f"capture directory already exists: {session_directory}; "
            "choose a new session ID or remove the prior partial capture"
        ) from exc
    capture_started_at_utc = _utc_timestamp()
    capture_started_counter = time.perf_counter()
    report_paths: dict[str, Path] = {}
    probe_execution: dict[str, dict[str, Any]] = {}
    for label, executable, filename in probes:
        report, execution = _run_probe(
            label, executable, session_id, timeout_seconds, run_process
        )
        path = session_directory / filename
        _write_json_atomic(path, report)
        execution["report_file"] = path.name
        execution["report_sha256"] = _sha256_file(path)
        execution["captured_at_utc"] = report["capture_metadata"]["captured_at_utc"]
        execution["capture_session_id"] = report["capture_metadata"]["capture_session_id"]
        probe_execution[label] = execution
        report_paths[label] = path

    aggregate_path = session_directory / "ff-gpu-host-inventory.json"
    report = assemble_from_files(
        report_paths["dxgi"],
        report_paths["vulkan"],
        report_paths["wgl"],
        report_paths.get("display_topology"),
        emulator_log,
    )
    _write_json_atomic(aggregate_path, report)
    aggregate_sha256 = _sha256_file(aggregate_path)
    capture_finished_at_utc = _utc_timestamp()
    capture_duration_ms = round(
        (time.perf_counter() - capture_started_counter) * 1000, 3
    )

    manifest: dict[str, Any] = {
        "schema_version": 1,
        "report_kind": "ff-gpu-host-capture-manifest",
        "capture_session_id": session_id,
        "capture_started_at_utc": capture_started_at_utc,
        "capture_finished_at_utc": capture_finished_at_utc,
        "capture_duration_ms": capture_duration_ms,
        "timeout_seconds_per_probe": timeout_seconds,
        "python_version": sys.version.split()[0],
        "platform_system": platform.system(),
        "probes": probe_execution,
        "aggregate_report": {
            "file": aggregate_path.name,
            "sha256": aggregate_sha256,
        },
        "integrity_scope": (
            "SHA-256 values fingerprint the executable and report bytes captured "
            "by this run; they do not attest publisher identity, binary safety or "
            "physical GPU behavior."
        ),
    }
    input_reports = report.get("input_reports", {})
    if emulator_log is not None and isinstance(input_reports, dict):
        log_metadata = input_reports.get("emulator_log")
        runtime_capture = report.get("probe_capture_consistency", {}).get(
            "inputs", {}
        ).get("emulator_log")
        if isinstance(log_metadata, dict):
            manifest["emulator_log"] = {
                "file": log_metadata.get("file"),
                "sha256": log_metadata.get("sha256"),
                "captured_at_utc": (
                    runtime_capture.get("captured_at_utc")
                    if isinstance(runtime_capture, dict) else None
                ),
                "capture_session_id": (
                    runtime_capture.get("capture_session_id")
                    if isinstance(runtime_capture, dict) else None
                ),
            }

    manifest_path = session_directory / "capture-manifest.json"
    _write_json_atomic(manifest_path, manifest)

    return {
        "capture_session_id": session_id,
        "capture_directory": session_directory,
        "report_path": aggregate_path,
        "manifest_path": manifest_path,
        "probe_report_paths": report_paths,
        "manifest": manifest,
        "report": report,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Run DXGI, Vulkan, WGL and optional display-topology probes with "
            "one capture-session ID, then assemble the host inventory."
        )
    )
    parser.add_argument("--dxgi-probe", required=True, help="Path to the DXGI probe executable")
    parser.add_argument("--vulkan-probe", required=True, help="Path to the Vulkan probe executable")
    parser.add_argument("--wgl-probe", required=True, help="Path to the WGL capability probe executable")
    parser.add_argument(
        "--display-topology-probe",
        help="Optional path to the Windows display-topology probe executable",
    )
    parser.add_argument("--emulator-log", help="Optional QEMU stdout/stderr log")
    parser.add_argument(
        "--capture-session-id",
        help="Optional caller-supplied ID; otherwise a fresh ID is generated",
    )
    parser.add_argument(
        "--output-directory",
        default="ff-gpu-captures",
        help="Parent directory for per-session reports (default: ff-gpu-captures)",
    )
    parser.add_argument(
        "--timeout-seconds",
        type=int,
        default=30,
        help="Per-probe timeout from 1 to 300 seconds (default: 30)",
    )
    args = parser.parse_args(argv)

    try:
        result = capture_host_inventory(
            dxgi_probe=args.dxgi_probe,
            vulkan_probe=args.vulkan_probe,
            wgl_probe=args.wgl_probe,
            display_topology_probe=args.display_topology_probe,
            emulator_log=args.emulator_log,
            capture_session_id=args.capture_session_id,
            output_directory=args.output_directory,
            timeout_seconds=args.timeout_seconds,
        )
    except (HostCaptureError, HostReportError, OSError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    consistency = result["report"]["probe_capture_consistency"]
    print(f"Capture session ID: {result['capture_session_id']}")
    print(f"Probe capture consistency: {consistency['status']}")
    print(f"Capture time span (ms): {consistency['capture_time_span_ms']}")
    print(f"Host inventory report: {result['report_path']}")
    print(f"Capture manifest: {result['manifest_path']}")
    print(
        "Render-adapter identity remains unresolved; this capture tool does not "
        "select or infer the GPU executing OpenGL work."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

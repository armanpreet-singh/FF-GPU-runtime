import hashlib
import json
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parents[1]
TEST_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
sys.path.insert(0, str(TEST_DIR))

from capture_host_inventory import capture_host_inventory
from test_assemble_host_report import (
    capture_metadata_fixture,
    display_topology_report,
    dxgi_adapter,
    emulator_context_log,
    vulkan_device,
    wgl_report,
)
from verify_capture_manifest import CaptureManifestError, verify_capture_manifest


SESSION_ID = "ffgpu-verify-test-01"
CAPTURED_AT = "2026-12-04T10:00:00.000Z"


class FakeProbeRunner:
    def __init__(self, reports):
        self.reports = reports

    def __call__(self, command, **kwargs):
        from subprocess import CompletedProcess

        label = Path(command[0]).stem.removesuffix("-probe")
        return CompletedProcess(command, 0, json.dumps(self.reports[label]), "")


def _reports():
    metadata = capture_metadata_fixture(
        session_id=SESSION_ID,
        captured_at_utc=CAPTURED_AT,
    )
    return {
        "dxgi": {
            "schema_version": 1,
            "adapters": [dxgi_adapter()],
            "capture_metadata": metadata,
        },
        "vulkan": {
            "schema_version": 1,
            "vulkan_available": True,
            "devices": [vulkan_device()],
            "selection": None,
            "capture_metadata": metadata,
        },
        "wgl": {
            **wgl_report(),
            "capture_metadata": metadata,
        },
        "display-topology": {
            **display_topology_report(),
            "capture_metadata": metadata,
        },
    }


def make_capture(root: Path, *, include_log: bool = True):
    probes = {}
    for label in ("dxgi", "vulkan", "wgl", "display-topology"):
        executable = root / f"{label}-probe.exe"
        executable.write_bytes(f"binary:{label}".encode("ascii"))
        probes[label] = executable

    log = None
    if include_log:
        log = root / "qemu-runtime.log"
        log.write_text(
            emulator_context_log(
                session_id=SESSION_ID,
                captured_at_utc="2026-12-04T10:00:01.000Z",
            ),
            encoding="utf-8",
        )

    result = capture_host_inventory(
        dxgi_probe=probes["dxgi"],
        vulkan_probe=probes["vulkan"],
        wgl_probe=probes["wgl"],
        display_topology_probe=probes["display-topology"],
        emulator_log=log,
        output_directory=root / "captures",
        capture_session_id=SESSION_ID,
        run_process=FakeProbeRunner(_reports()),
    )
    return result, probes, log


class VerifyCaptureManifestTests(unittest.TestCase):
    def test_verifies_capture_and_rechecks_external_executables_and_log(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, probes, log = make_capture(Path(temporary))
            verification = verify_capture_manifest(
                result["manifest_path"], probe_executables=probes, emulator_log=log
            )
            self.assertEqual(verification["status"], "verified")
            self.assertEqual(verification["capture_session_id"], SESSION_ID)
            self.assertEqual(verification["external_artifacts_not_rechecked"], [])
            self.assertEqual(len(verification["checks"]), 10)
            self.assertTrue(all(item["status"] == "match" for item in verification["checks"]))
            self.assertEqual(verification["issues"], [])

    def test_missing_external_paths_are_reported_as_not_rechecked(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            verification = verify_capture_manifest(result["manifest_path"])
            self.assertEqual(verification["status"], "verified")
            self.assertEqual(
                set(verification["external_artifacts_not_rechecked"]),
                {
                    "probe_executable:dxgi",
                    "probe_executable:vulkan",
                    "probe_executable:wgl",
                    "probe_executable:display_topology",
                    "emulator_log",
                },
            )

    def test_tampered_probe_report_fails_hash_verification(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            report = result["capture_directory"] / "dxgi-report.json"
            report.write_text(report.read_text(encoding="utf-8") + " ", encoding="utf-8")
            verification = verify_capture_manifest(result["manifest_path"])
            check = next(item for item in verification["checks"] if item["kind"] == "dxgi_report")
            self.assertEqual(verification["status"], "failed")
            self.assertEqual(check["status"], "mismatch")

    def test_tampered_aggregate_fails_hash_verification(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            aggregate = result["report_path"]
            aggregate.write_text(aggregate.read_text(encoding="utf-8") + " ", encoding="utf-8")
            verification = verify_capture_manifest(result["manifest_path"])
            check = next(item for item in verification["checks"] if item["kind"] == "aggregate_report")
            self.assertEqual(verification["status"], "failed")
            self.assertEqual(check["status"], "mismatch")

    def test_aggregate_input_hashes_are_cross_checked_independently(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            aggregate_path = result["report_path"]
            aggregate = json.loads(aggregate_path.read_text(encoding="utf-8"))
            aggregate["input_reports"]["dxgi"]["sha256"] = "0" * 64
            aggregate_path.write_text(json.dumps(aggregate, indent=2, sort_keys=True) + "\n", encoding="utf-8")

            manifest_path = result["manifest_path"]
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            manifest["aggregate_report"]["sha256"] = hashlib.sha256(aggregate_path.read_bytes()).hexdigest()
            manifest_path.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")

            verification = verify_capture_manifest(manifest_path)
            self.assertEqual(verification["status"], "failed")
            self.assertTrue(any(issue["code"] == "aggregate_input_mismatch" for issue in verification["issues"]))

    def test_report_metadata_is_checked_even_when_hashes_match(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            report_path = result["capture_directory"] / "vulkan-report.json"
            report = json.loads(report_path.read_text(encoding="utf-8"))
            report["capture_metadata"]["capture_session_id"] = "different-session"
            report_path.write_text(json.dumps(report, indent=2, sort_keys=True) + "\n", encoding="utf-8")

            manifest_path = result["manifest_path"]
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            actual_hash = hashlib.sha256(report_path.read_bytes()).hexdigest()
            manifest["probes"]["vulkan"]["report_sha256"] = actual_hash

            aggregate = json.loads(result["report_path"].read_text(encoding="utf-8"))
            aggregate["input_reports"]["vulkan"]["sha256"] = actual_hash
            result["report_path"].write_text(json.dumps(aggregate, indent=2, sort_keys=True) + "\n", encoding="utf-8")
            manifest["aggregate_report"]["sha256"] = hashlib.sha256(result["report_path"].read_bytes()).hexdigest()
            manifest_path.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")

            verification = verify_capture_manifest(manifest_path)
            self.assertEqual(verification["status"], "failed")
            self.assertTrue(any(issue["code"] == "probe_session_mismatch" for issue in verification["issues"]))

    def test_path_traversal_in_manifest_is_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            manifest_path = result["manifest_path"]
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            manifest["probes"]["dxgi"]["report_file"] = "../outside.json"
            manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaisesRegex(CaptureManifestError, "not a path"):
                verify_capture_manifest(manifest_path)

    def test_probe_executable_hash_mismatch_fails(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            result, probes, _ = make_capture(root)
            altered = root / probes["dxgi"].name
            altered.write_bytes(b"replacement executable")
            verification = verify_capture_manifest(
                result["manifest_path"], probe_executables={"dxgi": altered}
            )
            self.assertEqual(verification["status"], "failed")
            self.assertTrue(any(issue["code"] == "hash_mismatch" for issue in verification["issues"]))

    def test_qemu_log_hash_mismatch_fails(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            result, _, log = make_capture(root)
            altered = root / log.name
            altered.write_text("changed QEMU log", encoding="utf-8")
            verification = verify_capture_manifest(
                result["manifest_path"], emulator_log=altered
            )
            self.assertEqual(verification["status"], "failed")
            self.assertTrue(any(issue["code"] == "hash_mismatch" for issue in verification["issues"]))

    def test_external_filename_mismatch_fails(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            result, probes, _ = make_capture(root)
            wrong_name = root / "renamed-probe.exe"
            shutil.copyfile(probes["dxgi"], wrong_name)
            verification = verify_capture_manifest(
                result["manifest_path"], probe_executables={"dxgi": wrong_name}
            )
            self.assertEqual(verification["status"], "failed")
            self.assertTrue(any(issue["code"] == "external_filename_mismatch" for issue in verification["issues"]))

    def test_missing_capture_file_fails(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            (result["capture_directory"] / "wgl-report.json").unlink()
            verification = verify_capture_manifest(result["manifest_path"])
            self.assertEqual(verification["status"], "failed")
            self.assertTrue(any(issue["code"] == "artifact_missing" for issue in verification["issues"]))

    def test_manifest_contract_errors_are_rejected(self):
        with tempfile.TemporaryDirectory() as temporary:
            result, _, _ = make_capture(Path(temporary))
            manifest_path = result["manifest_path"]
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            manifest["timeout_seconds_per_probe"] = True
            manifest_path.write_text(json.dumps(manifest), encoding="utf-8")
            with self.assertRaisesRegex(CaptureManifestError, "timeout_seconds_per_probe"):
                verify_capture_manifest(manifest_path)


if __name__ == "__main__":
    unittest.main()

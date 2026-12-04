import hashlib
import hashlib
import json
import platform
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parents[1]
TEST_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
sys.path.insert(0, str(TEST_DIR))

from capture_host_inventory import (
    HostCaptureError,
    capture_host_inventory,
    new_capture_session_id,
    validate_capture_session_id,
)
from test_assemble_host_report import (
    capture_metadata_fixture,
    display_topology_report,
    dxgi_adapter,
    emulator_context_log,
    vulkan_device,
    wgl_report,
)


SESSION_ID = "ffgpu-capture-test-01"
CAPTURED_AT = "2026-12-04T10:00:00.000Z"


def _reports(session_id=SESSION_ID):
    metadata = capture_metadata_fixture(
        session_id=session_id,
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


class FakeProbeRunner:
    def __init__(self, reports, *, return_code=0, stderr=""):
        self.reports = reports
        self.return_code = return_code
        self.stderr = stderr
        self.commands = []

    def __call__(self, command, **kwargs):
        self.commands.append((command, kwargs))
        name = Path(command[0]).stem.removesuffix("-probe")
        payload = self.reports.get(name)
        stdout = json.dumps(payload) if payload is not None else ""
        return subprocess.CompletedProcess(
            command, self.return_code, stdout, self.stderr
        )


class CaptureHostInventoryTests(unittest.TestCase):
    def _probe_paths(self, root, *, include_display=True):
        labels = ["dxgi", "vulkan", "wgl"]
        if include_display:
            labels.append("display-topology")
        paths = {}
        for label in labels:
            executable = root / f"{label}-probe.exe"
            executable.write_bytes(b"test placeholder")
            paths[label] = executable
        return paths

    def _capture(self, root, runner, *, include_display=True, **overrides):
        paths = self._probe_paths(root, include_display=include_display)
        arguments = {
            "dxgi_probe": paths["dxgi"],
            "vulkan_probe": paths["vulkan"],
            "wgl_probe": paths["wgl"],
            "output_directory": root / "captures",
            "capture_session_id": SESSION_ID,
            "run_process": runner,
        }
        if include_display:
            arguments["display_topology_probe"] = paths["display-topology"]
        arguments.update(overrides)
        return capture_host_inventory(**arguments)

    def test_captures_all_probes_with_one_id_and_assembles_report(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            runner = FakeProbeRunner(_reports())
            result = self._capture(root, runner)

            self.assertEqual(result["capture_session_id"], SESSION_ID)
            self.assertEqual(len(runner.commands), 4)
            for command, options in runner.commands:
                self.assertEqual(
                    command[1:],
                    ["--json", "--capture-session-id", SESSION_ID],
                )
                self.assertTrue(options["capture_output"])
                self.assertEqual(options["timeout"], 30)

            report = result["report"]
            self.assertEqual(
                report["probe_capture_consistency"]["status"],
                "consistent_capture_session",
            )
            self.assertEqual(
                report["probe_capture_consistency"]["capture_session_id"],
                SESSION_ID,
            )
            self.assertEqual(
                set(report["probe_capture_consistency"]["inputs"]),
                {"dxgi", "vulkan", "wgl", "display_topology"},
            )
            self.assertTrue(result["report_path"].is_file())
            self.assertEqual(
                json.loads(result["report_path"].read_text(encoding="utf-8")),
                report,
            )
            for path in result["probe_report_paths"].values():
                self.assertTrue(path.is_file())

            manifest_path = result["manifest_path"]
            self.assertEqual(manifest_path.name, "capture-manifest.json")
            self.assertTrue(manifest_path.is_file())
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            self.assertEqual(manifest["report_kind"], "ff-gpu-host-capture-manifest")
            self.assertEqual(manifest["schema_version"], 1)
            self.assertEqual(manifest["capture_session_id"], SESSION_ID)
            self.assertEqual(manifest["timeout_seconds_per_probe"], 30)
            self.assertEqual(manifest["platform_system"], platform.system())
            self.assertGreaterEqual(manifest["capture_duration_ms"], 0)
            self.assertEqual(
                manifest["aggregate_report"]["sha256"],
                hashlib.sha256(result["report_path"].read_bytes()).hexdigest(),
            )
            self.assertEqual(
                set(manifest["probes"]),
                {"dxgi", "vulkan", "wgl", "display_topology"},
            )
            for label, metadata in manifest["probes"].items():
                self.assertEqual(
                    metadata["executable_sha256"],
                    hashlib.sha256((root / f"{label.replace('_', '-')}-probe.exe").read_bytes()).hexdigest(),
                )
                self.assertEqual(
                    metadata["report_sha256"],
                    hashlib.sha256((result["capture_directory"] / metadata["report_file"]).read_bytes()).hexdigest(),
                )
                self.assertEqual(metadata["capture_session_id"], SESSION_ID)
                self.assertGreaterEqual(metadata["duration_ms"], 0)
                self.assertEqual(metadata["exit_code"], 0)
                self.assertNotIn(str(root), json.dumps(metadata))
            for key in ("capture_started_at_utc", "capture_finished_at_utc"):
                self.assertRegex(manifest[key], r"^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z$")

    def test_display_topology_probe_is_optional(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            reports = _reports()
            reports.pop("display-topology")
            runner = FakeProbeRunner(reports)
            result = self._capture(
                root, runner, include_display=False
            )

            self.assertEqual(len(runner.commands), 3)
            self.assertEqual(
                set(result["report"]["probe_capture_consistency"]["inputs"]),
                {"dxgi", "vulkan", "wgl"},
            )
            self.assertIsNone(
                result["report"]["summary"]["active_display_path_count"]
            )
            self.assertEqual(
                result["report"]["probe_capture_consistency"]["status"],
                "consistent_capture_session",
            )
            self.assertEqual(set(result["manifest"]["probes"]), {"dxgi", "vulkan", "wgl"})

    def test_emulator_log_is_joined_to_the_same_capture_session(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            runner = FakeProbeRunner(_reports())
            log = root / "qemu-runtime.log"
            log.write_text(
                emulator_context_log(
                    session_id=SESSION_ID,
                    captured_at_utc="2026-12-04T10:00:01.000Z",
                ),
                encoding="utf-8",
            )
            result = self._capture(root, runner, emulator_log=log)
            consistency = result["report"]["probe_capture_consistency"]

            self.assertEqual(consistency["status"], "consistent_capture_session")
            self.assertTrue(consistency["emulator_log_included_in_session_check"])
            self.assertEqual(
                consistency["inputs"]["emulator_log"]["capture_session_id"],
                SESSION_ID,
            )
            self.assertEqual(consistency["capture_time_span_ms"], 1000)
            manifest = result["manifest"]
            self.assertEqual(manifest["emulator_log"]["file"], "qemu-runtime.log")
            self.assertEqual(
                manifest["emulator_log"]["sha256"],
                hashlib.sha256(log.read_bytes()).hexdigest(),
            )
            self.assertEqual(
                manifest["emulator_log"]["capture_session_id"],
                SESSION_ID,
            )
            self.assertEqual(
                manifest["emulator_log"]["captured_at_utc"],
                "2026-12-04T10:00:01.000Z",
            )

    def test_qemu_session_mismatch_is_preserved_in_aggregate(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            runner = FakeProbeRunner(_reports())
            log = root / "qemu-runtime.log"
            log.write_text(
                emulator_context_log(
                    session_id="different-qemu-session",
                    captured_at_utc="2026-12-04T10:00:01.000Z",
                ),
                encoding="utf-8",
            )
            result = self._capture(root, runner, emulator_log=log)
            consistency = result["report"]["probe_capture_consistency"]

            self.assertEqual(consistency["status"], "mixed_capture_sessions")
            self.assertIsNone(consistency["capture_session_id"])
            self.assertEqual(
                consistency["inputs"]["emulator_log"]["capture_session_id"],
                "different-qemu-session",
            )

    def test_probe_session_mismatch_fails_before_aggregate_is_written(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            reports = _reports(session_id="unexpected-session")
            runner = FakeProbeRunner(reports)

            with self.assertRaisesRegex(HostCaptureError, "session mismatch"):
                self._capture(root, runner)

            self.assertEqual(len(runner.commands), 1)
            session_directories = list((root / "captures").glob("*"))
            self.assertEqual(len(session_directories), 1)
            self.assertFalse(
                (session_directories[0] / "ff-gpu-host-inventory.json").exists()
            )

    def test_nonzero_probe_exit_is_reported_and_stops_capture(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            runner = FakeProbeRunner(
                _reports(), return_code=5, stderr="probe failed"
            )

            with self.assertRaisesRegex(HostCaptureError, "exited with code 5"):
                self._capture(root, runner)

            self.assertEqual(len(runner.commands), 1)

    def test_probe_timeout_is_reported(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            paths = self._probe_paths(root)
            command_calls = []

            def timeout_runner(command, **kwargs):
                command_calls.append(command)
                raise subprocess.TimeoutExpired(command, kwargs["timeout"])

            with self.assertRaisesRegex(HostCaptureError, "exceeded the 30-second timeout"):
                capture_host_inventory(
                    dxgi_probe=paths["dxgi"],
                    vulkan_probe=paths["vulkan"],
                    wgl_probe=paths["wgl"],
                    display_topology_probe=paths["display-topology"],
                    output_directory=root / "captures",
                    capture_session_id=SESSION_ID,
                    run_process=timeout_runner,
                )

            self.assertEqual(len(command_calls), 1)

    def test_invalid_session_id_is_rejected_before_probe_execution(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            paths = self._probe_paths(root)
            runner = FakeProbeRunner(_reports())

            with self.assertRaisesRegex(HostCaptureError, "capture session ID"):
                capture_host_inventory(
                    dxgi_probe=paths["dxgi"],
                    vulkan_probe=paths["vulkan"],
                    wgl_probe=paths["wgl"],
                    output_directory=root / "captures",
                    capture_session_id="../not-a-session",
                    run_process=runner,
                )

            self.assertEqual(runner.commands, [])

    def test_all_executable_paths_are_checked_before_first_probe(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            paths = self._probe_paths(root, include_display=False)
            runner = FakeProbeRunner(_reports())
            with self.assertRaisesRegex(HostCaptureError, "display_topology probe executable"):
                capture_host_inventory(
                    dxgi_probe=paths["dxgi"],
                    vulkan_probe=paths["vulkan"],
                    wgl_probe=paths["wgl"],
                    display_topology_probe=root / "missing-display-probe.exe",
                    output_directory=root / "captures",
                    capture_session_id=SESSION_ID,
                    run_process=runner,
                )
            self.assertEqual(runner.commands, [])

    def test_existing_session_directory_is_not_overwritten(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            runner = FakeProbeRunner(_reports())
            session_directory = root / "captures" / SESSION_ID
            session_directory.mkdir(parents=True)
            old_report = session_directory / "ff-gpu-host-inventory.json"
            old_report.write_text("preserve old capture", encoding="utf-8")

            with self.assertRaisesRegex(HostCaptureError, "capture directory already exists"):
                self._capture(root, runner)

            self.assertEqual(runner.commands, [])
            self.assertEqual(
                old_report.read_text(encoding="utf-8"),
                "preserve old capture",
            )

    def test_missing_emulator_log_is_rejected_before_running_probes(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            runner = FakeProbeRunner(_reports())
            with self.assertRaisesRegex(HostCaptureError, "QEMU emulator log does not exist"):
                self._capture(root, runner, emulator_log=root / "missing-qemu.log")
            self.assertEqual(runner.commands, [])

    def test_generated_session_id_is_valid_and_unique_format(self):
        session_id = new_capture_session_id()
        another_session_id = new_capture_session_id()
        self.assertTrue(session_id.startswith("ffgpu-"))
        self.assertNotEqual(session_id, another_session_id)
        self.assertEqual(validate_capture_session_id(session_id), session_id)
        self.assertEqual(validate_capture_session_id(another_session_id), another_session_id)


if __name__ == "__main__":
    unittest.main()

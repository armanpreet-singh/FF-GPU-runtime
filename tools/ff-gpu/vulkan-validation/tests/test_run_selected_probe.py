import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

SCRIPT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_DIR))

from run_selected_probe import ProbeRunnerError, run_selected_probe

LUID = "0x00000001:0x00000002"


def inventory():
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-host-graphics-inventory",
        "dxgi_vulkan_correlation": {
            "matches": [{
                "luid": LUID,
                "match_method": "exact_adapter_luid",
                "identity_check": "vendor_and_device_ids_agree",
                "dxgi": {"adapter_luid": LUID, "vendor_id": "0x10DE", "device_id": "0x2684"},
                "vulkan": {"device_luid_valid": True, "device_luid": LUID,
                           "vendor_id": "0x10DE", "device_id": "0x2684",
                           "has_graphics_queue": True},
            }],
            "ambiguous": [],
            "identity_conflicts": [],
        },
        "default_wgl_context": {
            "extension_string_available": False,
            "capabilities": {
                "wgl_nv_gpu_affinity_advertised": None,
                "wgl_amd_gpu_association_advertised": None,
            },
        },
    }


def readiness(inv):
    import hashlib
    raw = json.dumps(inv, sort_keys=True).encode("utf-8")
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-selection-readiness",
        "inventory_sha256": hashlib.sha256(raw).hexdigest(),
        "request": {"backend": "vulkan", "preferred_render_adapter_luid": LUID},
        "decision": {
            "status": "candidate_ready_for_standalone_vulkan_probe",
            "candidate_for_standalone_vulkan_probe": True,
            "candidate": {
                "adapter_luid": LUID, "vendor_id": "0x10DE", "device_id": "0x2684",
                "description": "NVIDIA test GPU", "vulkan_name": "Mock Vulkan GPU",
            },
            "runtime_adapter_selection_applied": False,
            "render_adapter_luid": None,
            "presentation_adapter_luid": None,
        },
    }


def successful_probe_json(luid=LUID, vendor="0x10DE", device="0x2684", graphics=True):
    return json.dumps({
        "schema_version": 1,
        "vulkan_available": True,
        "devices": [{
            "index": 0, "name": "Mock Vulkan GPU",
            "vendor_id": vendor, "device_id": device,
            "device_luid_valid": True, "device_luid": luid,
            "has_graphics_queue": graphics,
            "graphics_queue_family_index": 2,
        }],
        "selection": {
            "success": True, "requested_luid": LUID, "device_index": 0,
            "device_name": "Mock Vulkan GPU", "graphics_queue_family_index": 2,
            "logical_device_created": True, "vk_result": 0, "error": "",
        },
    })


class ProbeRunnerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.inventory_path = self.root / "inventory.json"
        self.readiness_path = self.root / "readiness.json"
        self.probe_path = self.root / "probe.exe"
        self.output_path = self.root / "out" / "result.json"
        self.inv = inventory()
        self.inventory_path.write_text(json.dumps(self.inv, sort_keys=True), encoding="utf-8")
        self.readiness_path.write_text(json.dumps(readiness(self.inv)), encoding="utf-8")
        self.probe_path.write_bytes(b"mock executable placeholder")

    def tearDown(self):
        self.temp.cleanup()

    def run_mock(self, stdout=None, returncode=0, side_effect=None):
        completed = subprocess.CompletedProcess(
            args=[], returncode=returncode,
            stdout=successful_probe_json() if stdout is None else stdout,
            stderr="mock stderr",
        )
        with mock.patch("run_selected_probe.subprocess.run",
                        side_effect=side_effect or [completed]) as runner:
            report, code = run_selected_probe(
                self.inventory_path, self.readiness_path, self.probe_path, self.output_path
            )
        return report, code, runner

    def test_success_verifies_exact_device_and_does_not_claim_qemu_selection(self):
        report, code, runner = self.run_mock()
        self.assertEqual(code, 0)
        self.assertTrue(report["result"]["logical_device_and_graphics_queue_creation_verified"])
        self.assertFalse(report["result"]["runtime_adapter_selection_applied"])
        self.assertIsNone(report["result"]["render_adapter_luid"])
        self.assertIsNone(report["result"]["presentation_adapter_luid"])
        self.assertEqual(runner.call_args.args[0],
                         [str(self.probe_path.resolve()), "--json", "--select-luid", LUID])
        self.assertFalse(runner.call_args.kwargs.get("shell", False))
        self.assertTrue(self.output_path.is_file())

    def test_rejects_mismatched_inventory_hash_before_executing_probe(self):
        changed = readiness(self.inv)
        changed["inventory_sha256"] = "0" * 64
        self.readiness_path.write_text(json.dumps(changed), encoding="utf-8")
        with mock.patch("run_selected_probe.subprocess.run") as runner:
            with self.assertRaises(ProbeRunnerError):
                run_selected_probe(self.inventory_path, self.readiness_path,
                                   self.probe_path, self.output_path)
        runner.assert_not_called()

    def test_rejects_non_ready_status_before_executing_probe(self):
        changed = readiness(self.inv)
        changed["decision"]["status"] = "explicit_preference_required"
        self.readiness_path.write_text(json.dumps(changed), encoding="utf-8")
        with mock.patch("run_selected_probe.subprocess.run") as runner:
            with self.assertRaises(ProbeRunnerError):
                run_selected_probe(self.inventory_path, self.readiness_path,
                                   self.probe_path, self.output_path)
        runner.assert_not_called()

    def test_rejects_non_vulkan_readiness(self):
        changed = readiness(self.inv)
        changed["request"]["backend"] = "wgl"
        self.readiness_path.write_text(json.dumps(changed), encoding="utf-8")
        with self.assertRaises(ProbeRunnerError):
            run_selected_probe(self.inventory_path, self.readiness_path,
                               self.probe_path, self.output_path)

    def test_rejects_readiness_that_claims_runtime_selection(self):
        changed = readiness(self.inv)
        changed["decision"]["runtime_adapter_selection_applied"] = True
        self.readiness_path.write_text(json.dumps(changed), encoding="utf-8")
        with self.assertRaises(ProbeRunnerError):
            run_selected_probe(self.inventory_path, self.readiness_path,
                               self.probe_path, self.output_path)

    def test_failed_vk_create_device_returns_failure_report(self):
        payload = json.loads(successful_probe_json())
        payload["selection"]["success"] = False
        payload["selection"]["logical_device_created"] = False
        payload["selection"]["vk_result"] = -3
        payload["selection"]["error"] = "VK_ERROR_INITIALIZATION_FAILED"
        report, code, _ = self.run_mock(json.dumps(payload), returncode=1)
        self.assertEqual(code, 1)
        self.assertFalse(report["result"]["success"])
        self.assertFalse(report["verification"]["process_exit_code_zero"])
        self.assertTrue(self.output_path.is_file())

    def test_rejects_probe_that_selected_another_luid(self):
        payload = successful_probe_json(luid="0x00000001:0x00000003")
        report, code, _ = self.run_mock(payload)
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["selected_device_luid_matches"])

    def test_rejects_vendor_device_id_conflict(self):
        payload = successful_probe_json(vendor="0x8086", device="0x1234")
        report, code, _ = self.run_mock(payload)
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["vendor_device_ids_match_inventory"])

    def test_requires_graphics_queue(self):
        payload = successful_probe_json(graphics=False)
        report, code, _ = self.run_mock(payload)
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["graphics_queue_present"])

    def test_rejects_probe_exit_failure_even_when_json_claims_success(self):
        report, code, _ = self.run_mock(returncode=2)
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["process_exit_code_zero"])

    def test_invalid_json_is_reported_as_probe_failure(self):
        report, code, _ = self.run_mock("not-json")
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["json_valid"])

    def test_timeout_writes_failure_report(self):
        expired = subprocess.TimeoutExpired(cmd="probe", timeout=3,
                                            output=b'{"schema_version":1}', stderr=b"timeout")
        with mock.patch("run_selected_probe.subprocess.run", side_effect=expired):
            report, code = run_selected_probe(
                self.inventory_path, self.readiness_path, self.probe_path,
                self.output_path, timeout_seconds=3,
            )
        self.assertEqual(code, 1)
        self.assertTrue(report["probe_process"]["timed_out"])
        self.assertTrue(self.output_path.is_file())

    def test_rejects_missing_probe_path(self):
        with self.assertRaises(ProbeRunnerError):
            run_selected_probe(self.inventory_path, self.readiness_path,
                               self.root / "missing.exe", self.output_path)

    def test_timeout_bounds_are_enforced(self):
        with self.assertRaises(ProbeRunnerError):
            run_selected_probe(self.inventory_path, self.readiness_path,
                               self.probe_path, self.output_path, timeout_seconds=0)


if __name__ == "__main__":
    unittest.main()

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

SCRIPT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_DIR))

from run_present_probe import ProbeRunnerError, run_present_probe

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


def present_json(
    *, luid=LUID, vendor="0x10DE", device="0x2684",
    surface=True, swapchain=True, submitted=True, presented=True,
    graphics_queue=1, present_queue=2, image_count=3,
    width=800, height=600, clear="transfer_clear", vk_result=0,
):
    return json.dumps({
        "schema_version": 1, "success": True, "requested_luid": luid,
        "device_name": "Mock Vulkan GPU", "vendor": "NVIDIA",
        "vendor_id": vendor, "device_id": device,
        "graphics_queue_family": graphics_queue, "present_queue_family": present_queue,
        "surface_created": surface, "swapchain_created": swapchain,
        "frame_submitted": submitted, "frame_presented": presented,
        "swapchain_image_count": image_count,
        "extent": {"width": width, "height": height},
        "clear_method": clear, "vk_result": vk_result, "error": "",
    })


class PresentRunnerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.inventory_path = self.root / "inventory.json"
        self.readiness_path = self.root / "readiness.json"
        self.probe_path = self.root / "present-probe.exe"
        self.output_path = self.root / "out" / "present-validation.json"
        self.inv = inventory()
        self.inventory_path.write_text(json.dumps(self.inv, sort_keys=True), encoding="utf-8")
        self.readiness_path.write_text(json.dumps(readiness(self.inv)), encoding="utf-8")
        self.probe_path.write_bytes(b"mock presentation executable")

    def tearDown(self):
        self.temp.cleanup()

    def run_mock(self, stdout=None, returncode=0, side_effect=None):
        completed = subprocess.CompletedProcess(
            args=[], returncode=returncode,
            stdout=present_json() if stdout is None else stdout,
            stderr="mock present stderr",
        )
        with mock.patch("run_present_probe.subprocess.run",
                        side_effect=side_effect or [completed]) as runner:
            report, code = run_present_probe(
                self.inventory_path, self.readiness_path, self.probe_path, self.output_path
            )
        return report, code, runner

    def test_success_verifies_surface_swapchain_submit_present_and_identity(self):
        report, code, runner = self.run_mock()
        self.assertEqual(code, 0)
        self.assertTrue(report["result"]["luid_bound_surface_swapchain_submit_present_verified"])
        self.assertFalse(report["result"]["runtime_adapter_selection_applied"])
        self.assertFalse(report["result"]["visual_output_human_verified"])
        self.assertEqual(report["result"]["display_routing_identity"], "unresolved")
        self.assertEqual(runner.call_args.args[0],
                         [str(self.probe_path.resolve()), "--json", "--luid", LUID])
        self.assertFalse(runner.call_args.kwargs.get("shell", False))
        self.assertTrue(self.output_path.is_file())

    def test_color_attachment_fallback_is_accepted(self):
        report, code, _ = self.run_mock(present_json(clear="color_attachment_render_pass"))
        self.assertEqual(code, 0)
        self.assertEqual(report["result"]["clear_method"], "color_attachment_render_pass")

    def test_rejects_mismatched_inventory_hash_before_executing_probe(self):
        changed = readiness(self.inv)
        changed["inventory_sha256"] = "0" * 64
        self.readiness_path.write_text(json.dumps(changed), encoding="utf-8")
        with mock.patch("run_present_probe.subprocess.run") as runner:
            with self.assertRaises(ProbeRunnerError):
                run_present_probe(self.inventory_path, self.readiness_path,
                                  self.probe_path, self.output_path)
        runner.assert_not_called()

    def test_rejects_non_ready_status_before_executing_probe(self):
        changed = readiness(self.inv)
        changed["decision"]["status"] = "explicit_preference_required"
        self.readiness_path.write_text(json.dumps(changed), encoding="utf-8")
        with mock.patch("run_present_probe.subprocess.run") as runner:
            with self.assertRaises(ProbeRunnerError):
                run_present_probe(self.inventory_path, self.readiness_path,
                                  self.probe_path, self.output_path)
        runner.assert_not_called()

    def test_rejects_wgl_readiness(self):
        changed = readiness(self.inv)
        changed["request"]["backend"] = "wgl"
        self.readiness_path.write_text(json.dumps(changed), encoding="utf-8")
        with self.assertRaises(ProbeRunnerError):
            run_present_probe(self.inventory_path, self.readiness_path,
                              self.probe_path, self.output_path)

    def test_rejects_wrong_luid_in_probe_result(self):
        report, code, _ = self.run_mock(present_json(luid="0x00000001:0x00000003"))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["requested_luid_matches"])

    def test_rejects_vendor_device_id_mismatch(self):
        report, code, _ = self.run_mock(present_json(vendor="0x8086", device="0x1234"))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["vendor_device_ids_match_inventory"])

    def test_nonzero_exit_fails_even_when_payload_says_success(self):
        report, code, _ = self.run_mock(returncode=1)
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["process_exit_code_zero"])

    def test_surface_creation_is_required(self):
        report, code, _ = self.run_mock(present_json(surface=False))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["surface_created"])

    def test_swapchain_creation_is_required(self):
        report, code, _ = self.run_mock(present_json(swapchain=False))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["swapchain_created"])

    def test_submit_and_present_are_both_required(self):
        for field, verification in (("submitted", "frame_submitted"),
                                     ("presented", "frame_presented")):
            with self.subTest(field=field):
                report, code, _ = self.run_mock(present_json(**{field: False}))
                self.assertEqual(code, 1)
                self.assertFalse(report["verification"][verification])

    def test_both_queue_families_must_be_reported(self):
        report, code, _ = self.run_mock(present_json(present_queue=None))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["present_queue_family_valid"])

    def test_swapchain_images_and_extent_must_be_positive(self):
        report, code, _ = self.run_mock(present_json(image_count=0, width=0))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["swapchain_images_available"])
        self.assertFalse(report["verification"]["positive_extent"])

    def test_clear_method_must_be_known(self):
        report, code, _ = self.run_mock(present_json(clear="unknown_clear"))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["clear_method_supported"])

    def test_vk_result_must_be_success(self):
        report, code, _ = self.run_mock(present_json(vk_result=1))
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["vk_result_success"])

    def test_invalid_json_is_failure(self):
        report, code, _ = self.run_mock("not-json")
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["json_valid"])

    def test_timeout_writes_failure_report(self):
        expired = subprocess.TimeoutExpired(cmd="probe", timeout=2,
                                            output=b"partial", stderr=b"timeout")
        with mock.patch("run_present_probe.subprocess.run", side_effect=expired):
            report, code = run_present_probe(
                self.inventory_path, self.readiness_path, self.probe_path,
                self.output_path, timeout_seconds=2,
            )
        self.assertEqual(code, 1)
        self.assertTrue(report["probe_process"]["timed_out"])
        self.assertTrue(self.output_path.is_file())

    def test_timeout_bounds_are_enforced(self):
        with self.assertRaises(ProbeRunnerError):
            run_present_probe(
                self.inventory_path, self.readiness_path, self.probe_path,
                self.output_path, timeout_seconds=0,
            )


if __name__ == "__main__":
    unittest.main()

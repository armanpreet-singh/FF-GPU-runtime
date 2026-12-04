import json
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_DIR))

from assemble_evidence_pack import ProbeRunnerError, assemble_evidence_pack


LUID = "0x00000001:0x00000002"

DEVICE_CHECKS = (
    "process_exit_code_zero", "json_valid", "vulkan_available", "selection_present",
    "requested_luid_matches", "logical_device_created", "selected_device_record_found",
    "selected_device_luid_matches", "vendor_device_ids_match_inventory", "graphics_queue_present",
)
PRESENTATION_CHECKS = (
    "process_exit_code_zero", "json_valid", "probe_success", "requested_luid_matches",
    "vendor_device_ids_match_inventory", "surface_created", "swapchain_created",
    "frame_submitted", "frame_presented", "graphics_queue_family_valid",
    "present_queue_family_valid", "swapchain_images_available", "positive_extent",
    "clear_method_supported", "vk_result_success",
)


def inventory():
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-host-graphics-inventory",
        "dxgi_vulkan_correlation": {"matches": []},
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
                "adapter_luid": LUID,
                "description": "Test adapter",
                "vulkan_name": "Mock Vulkan GPU",
                "vendor_id": "0x10DE",
                "device_id": "0x2684",
            },
            "runtime_adapter_selection_applied": False,
            "render_adapter_luid": None,
            "presentation_adapter_luid": None,
        },
    }


def device_report(inv_hash, readiness_hash):
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-vulkan-device-creation-validation",
        "inventory_sha256": inv_hash,
        "readiness_sha256": readiness_hash,
        "request": {"backend": "vulkan", "preferred_render_adapter_luid": LUID},
        "candidate": {
            "adapter_luid": LUID,
            "description": "Test adapter",
            "vendor_id": "0x10DE",
            "device_id": "0x2684",
        },
        "probe_selection": {
            "success": True,
            "requested_luid": LUID,
            "logical_device_created": True,
            "graphics_queue_family_index": 1,
            "vk_result": 0,
        },
        "verification": {key: True for key in DEVICE_CHECKS},
        "result": {
            "success": True,
            "logical_device_and_graphics_queue_creation_verified": True,
            "runtime_adapter_selection_applied": False,
            "render_adapter_luid": None,
            "presentation_adapter_luid": None,
        },
    }


def presentation_report(inv_hash, readiness_hash, *, graphics_queue=1, present_queue=2,
                        clear_method="transfer_clear"):
    probe = {
        "success": True,
        "requested_luid": LUID,
        "vendor_id": "0x10DE",
        "device_id": "0x2684",
        "surface_created": True,
        "swapchain_created": True,
        "frame_submitted": True,
        "frame_presented": True,
        "graphics_queue_family": graphics_queue,
        "present_queue_family": present_queue,
        "swapchain_image_count": 3,
        "extent": {"width": 1280, "height": 720},
        "clear_method": clear_method,
        "vk_result": 0,
    }
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-vulkan-presentation-validation",
        "inventory_sha256": inv_hash,
        "readiness_sha256": readiness_hash,
        "request": {"backend": "vulkan_win32_present", "preferred_render_adapter_luid": LUID},
        "candidate": {
            "adapter_luid": LUID,
            "description": "Test adapter",
            "vendor_id": "0x10DE",
            "device_id": "0x2684",
        },
        "probe_result": probe,
        "verification": {key: True for key in PRESENTATION_CHECKS},
        "result": {
            "success": True,
            "luid_bound_surface_swapchain_submit_present_verified": True,
            "graphics_queue_family": graphics_queue,
            "present_queue_family": present_queue,
            "clear_method": clear_method,
            "extent": probe["extent"],
            "runtime_adapter_selection_applied": False,
            "qemu_render_adapter_luid": None,
            "qemu_presentation_adapter_luid": None,
            "visual_output_human_verified": False,
            "display_routing_identity": "unresolved",
        },
    }


class EvidencePackTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.inventory_path = self.root / "inventory.json"
        self.readiness_path = self.root / "readiness.json"
        self.device_path = self.root / "device.json"
        self.presentation_path = self.root / "presentation.json"
        self.output_path = self.root / "out" / "evidence-pack.json"

        inv = inventory()
        self.write_json(self.inventory_path, inv)
        inv_hash = self.sha256(self.inventory_path)
        ready = readiness(inv)
        self.write_json(self.readiness_path, ready)
        ready_hash = self.sha256(self.readiness_path)
        self.write_json(self.device_path, device_report(inv_hash, ready_hash))
        self.write_json(self.presentation_path, presentation_report(inv_hash, ready_hash))

    def tearDown(self):
        self.temp.cleanup()

    @staticmethod
    def sha256(path):
        import hashlib
        return hashlib.sha256(path.read_bytes()).hexdigest()

    @staticmethod
    def write_json(path, value):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(value, sort_keys=True), encoding="utf-8")

    @staticmethod
    def read_json(path):
        return json.loads(path.read_text(encoding="utf-8"))

    def run_pack(self):
        return assemble_evidence_pack(
            self.inventory_path, self.readiness_path, self.device_path,
            self.presentation_path, self.output_path,
        )

    def test_consistent_evidence_pack_succeeds_without_claiming_runtime_or_visual_proof(self):
        report, code = self.run_pack()
        self.assertEqual(code, 0)
        self.assertTrue(report["result"]["success"])
        self.assertTrue(report["result"]["standalone_vulkan_logical_device_creation_verified"])
        self.assertTrue(report["result"]["standalone_win32_surface_swapchain_submit_present_verified"])
        self.assertFalse(report["result"]["runtime_adapter_selection_applied"])
        self.assertIsNone(report["result"]["qemu_render_adapter_luid"])
        self.assertIsNone(report["result"]["qemu_presentation_adapter_luid"])
        self.assertFalse(report["result"]["visual_output_human_verified"])
        self.assertEqual(report["result"]["display_routing_identity"], "unresolved")
        self.assertFalse(report["result"]["same_process_or_session_verified"])
        self.assertTrue(self.output_path.is_file())

    def test_records_distinct_graphics_and_present_queue_families(self):
        inv_hash = self.sha256(self.inventory_path)
        ready_hash = self.sha256(self.readiness_path)
        self.write_json(self.presentation_path, presentation_report(
            inv_hash, ready_hash, graphics_queue=3, present_queue=5,
            clear_method="color_attachment_render_pass",
        ))
        report, code = self.run_pack()
        self.assertEqual(code, 0)
        self.assertEqual(report["result"]["graphics_queue_family"], 3)
        self.assertEqual(report["result"]["present_queue_family"], 5)
        self.assertTrue(report["result"]["queue_families_distinct"])
        self.assertEqual(report["result"]["clear_method"], "color_attachment_render_pass")

    def test_rejects_stale_readiness_inventory_hash(self):
        changed = self.read_json(self.readiness_path)
        changed["inventory_sha256"] = "0" * 64
        self.write_json(self.readiness_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["readiness_inventory_hash_matches"])

    def test_rejects_device_inventory_hash_mismatch(self):
        changed = self.read_json(self.device_path)
        changed["inventory_sha256"] = "0" * 64
        self.write_json(self.device_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["device_inventory_hash_matches"])

    def test_rejects_presentation_readiness_hash_mismatch(self):
        changed = self.read_json(self.presentation_path)
        changed["readiness_sha256"] = "0" * 64
        self.write_json(self.presentation_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["presentation_readiness_hash_matches"])

    def test_rejects_different_candidate_luids(self):
        changed = self.read_json(self.presentation_path)
        changed["candidate"]["adapter_luid"] = "0x00000001:0x00000003"
        self.write_json(self.presentation_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["presentation_candidate_identity_matches"])

    def test_rejects_candidate_pci_identity_mismatch(self):
        changed = self.read_json(self.device_path)
        changed["candidate"]["vendor_id"] = "0x8086"
        self.write_json(self.device_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["device_candidate_identity_matches"])

    def test_rejects_device_probe_payload_for_another_luid(self):
        changed = self.read_json(self.device_path)
        changed["probe_selection"]["requested_luid"] = "0x00000001:0x00000003"
        self.write_json(self.device_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["device_probe_selection_matches_candidate"])

    def test_rejects_presentation_probe_payload_pci_mismatch(self):
        changed = self.read_json(self.presentation_path)
        changed["probe_result"]["device_id"] = "0x1234"
        self.write_json(self.presentation_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["presentation_probe_result_matches_candidate"])

    def test_rejects_failed_device_runner_check_even_if_summary_says_success(self):
        changed = self.read_json(self.device_path)
        changed["verification"]["graphics_queue_present"] = False
        self.write_json(self.device_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["device_runner_verification_passed"])

    def test_rejects_failed_presentation_runner_check(self):
        changed = self.read_json(self.presentation_path)
        changed["verification"]["frame_presented"] = False
        self.write_json(self.presentation_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["presentation_runner_verification_passed"])

    def test_rejects_runtime_selection_claim_in_device_report(self):
        changed = self.read_json(self.device_path)
        changed["result"]["runtime_adapter_selection_applied"] = True
        self.write_json(self.device_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["device_result_keeps_qemu_selection_unapplied"])

    def test_rejects_human_visibility_claim_in_presentation_report(self):
        changed = self.read_json(self.presentation_path)
        changed["result"]["visual_output_human_verified"] = True
        self.write_json(self.presentation_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["presentation_result_keeps_human_visibility_unverified"])

    def test_rejects_resolved_display_route_claim(self):
        changed = self.read_json(self.presentation_path)
        changed["result"]["display_routing_identity"] = "resolved"
        self.write_json(self.presentation_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["presentation_result_keeps_display_route_unresolved"])

    def test_rejects_probe_and_summary_queue_metadata_disagreement(self):
        changed = self.read_json(self.presentation_path)
        changed["result"]["present_queue_family"] = 7
        self.write_json(self.presentation_path, changed)
        report, code = self.run_pack()
        self.assertEqual(code, 1)
        self.assertFalse(report["verification"]["presentation_result_metadata_matches_probe"])

    def test_rejects_invalid_json_input_before_creating_pack(self):
        self.device_path.write_text("{not-json", encoding="utf-8")
        with self.assertRaises(ProbeRunnerError):
            self.run_pack()
        self.assertFalse(self.output_path.exists())


if __name__ == "__main__":
    unittest.main()

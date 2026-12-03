import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_DIR))

from evaluate_selection import PolicyError, evaluate


LUID = "0x00000001:0x00000002"


def match_entry(*, vendor="0x10DE", device="0x2684", graphics=True, luid=LUID):
    return {
        "luid": luid,
        "match_method": "exact_adapter_luid",
        "identity_check": "vendor_and_device_ids_agree",
        "dxgi": {"adapter_luid": luid, "description": "GPU",
                 "vendor_id": vendor, "device_id": device},
        "vulkan": {"device_luid_valid": True, "device_luid": luid,
                   "name": "Vulkan GPU", "vendor_id": vendor,
                   "device_id": device, "has_graphics_queue": graphics},
    }


def inventory(*, matches=None, ambiguous=None, conflicts=None,
              ext_available=True, nv=True, amd=False):
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-host-graphics-inventory",
        "dxgi_vulkan_correlation": {
            "matches": [match_entry()] if matches is None else matches,
            "ambiguous": [] if ambiguous is None else ambiguous,
            "identity_conflicts": [] if conflicts is None else conflicts,
        },
        "default_wgl_context": {
            "extension_string_available": ext_available,
            "capabilities": {
                "wgl_nv_gpu_affinity_advertised": nv if ext_available else None,
                "wgl_amd_gpu_association_advertised": amd if ext_available else None,
            },
        },
    }


class VulkanPolicyTests(unittest.TestCase):
    def test_explicit_exact_luid_is_candidate_not_runtime_selection(self):
        decision = evaluate(inventory(), "vulkan", LUID)["decision"]
        self.assertEqual(decision["status"], "candidate_ready_for_standalone_vulkan_probe")
        self.assertTrue(decision["candidate_for_standalone_vulkan_probe"])
        self.assertFalse(decision["runtime_adapter_selection_applied"])
        self.assertIsNone(decision["render_adapter_luid"])
        self.assertIsNone(decision["presentation_adapter_luid"])

    def test_no_preference_never_selects_first_candidate(self):
        data = inventory(matches=[match_entry(), match_entry(
            vendor="0x8086", device="0x1234", luid="0x00000001:0x00000003")])
        report = evaluate(data, "vulkan")
        self.assertEqual(report["decision"]["status"], "explicit_preference_required")
        self.assertIsNone(report["decision"]["candidate"])
        self.assertEqual(len(report["available_exact_luid_candidates"]), 2)

    def test_unmatched_preference_is_rejected(self):
        decision = evaluate(inventory(), "vulkan", "0x00000001:0x00000099")["decision"]
        self.assertEqual(decision["status"], "preferred_adapter_not_found")

    def test_ambiguous_luid_is_rejected(self):
        data = inventory(ambiguous=[{"luid": LUID, "reason": "duplicate"}])
        self.assertEqual(evaluate(data, "vulkan", LUID)["decision"]["status"], "ambiguous_adapter_identity")

    def test_identity_conflict_is_rejected(self):
        data = inventory(conflicts=[{"luid": LUID, "reason": "id mismatch"}])
        self.assertEqual(evaluate(data, "vulkan", LUID)["decision"]["status"], "adapter_identity_conflict")

    def test_graphics_queue_is_required(self):
        data = inventory(matches=[match_entry(graphics=False)])
        self.assertEqual(evaluate(data, "vulkan", LUID)["decision"]["status"], "selected_adapter_has_no_graphics_queue")

    def test_intel_candidate_is_not_discarded_or_ranked(self):
        data = inventory(matches=[match_entry(vendor="0x8086", device="0x1234")])
        decision = evaluate(data, "vulkan", LUID)["decision"]
        self.assertTrue(decision["candidate_for_standalone_vulkan_probe"])
        self.assertEqual(decision["candidate"]["vendor_id"], "0x8086")

    def test_invalid_luid_is_rejected(self):
        with self.assertRaises(PolicyError):
            evaluate(inventory(), "vulkan", "RTX4050")

    def test_vendor_and_device_ids_are_rechecked(self):
        bad = match_entry()
        bad["vulkan"]["device_id"] = "0x9999"
        with self.assertRaises(PolicyError):
            evaluate(inventory(matches=[bad]), "vulkan", LUID)


class WglPolicyTests(unittest.TestCase):
    def test_nvidia_extension_is_not_selection(self):
        decision = evaluate(inventory(nv=True), "wgl", LUID)["decision"]
        self.assertEqual(decision["status"], "wgl_runtime_selection_not_implemented")
        self.assertTrue(decision["wgl_affinity_capability"]["advertised"])
        self.assertFalse(decision["runtime_adapter_selection_applied"])

    def test_amd_extension_is_reported_for_amd_candidate(self):
        data = inventory(matches=[match_entry(vendor="0x1002", device="0x73BF")],
                         nv=False, amd=True)
        decision = evaluate(data, "wgl", LUID)["decision"]
        self.assertEqual(decision["wgl_affinity_capability"]["vendor_extension"],
                         "wgl_amd_gpu_association_advertised")
        self.assertTrue(decision["wgl_affinity_capability"]["advertised"])

    def test_missing_extension_string_remains_unknown(self):
        data = inventory(ext_available=False)
        capability = evaluate(data, "wgl", LUID)["decision"]["wgl_affinity_capability"]
        self.assertIsNone(capability["advertised"])

    def test_intel_wgl_does_not_infer_vendor_affinity(self):
        data = inventory(matches=[match_entry(vendor="0x8086", device="0x1234")])
        capability = evaluate(data, "wgl", LUID)["decision"]["wgl_affinity_capability"]
        self.assertIsNone(capability["advertised"])


class ContractAndCliTests(unittest.TestCase):
    def test_wrong_inventory_contract_is_rejected(self):
        data = inventory()
        data["report_kind"] = "other"
        with self.assertRaises(PolicyError):
            evaluate(data, "vulkan")

    def test_duplicate_matches_are_ambiguous(self):
        data = inventory(matches=[match_entry(), match_entry()])
        self.assertEqual(evaluate(data, "vulkan", LUID)["decision"]["status"],
                         "ambiguous_adapter_identity")

    def test_cli_emits_inventory_hash(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "inventory.json"
            output = Path(folder) / "readiness.json"
            source.write_text(json.dumps(inventory()), encoding="utf-8")
            result = subprocess.run([
                sys.executable, str(SCRIPT_DIR / "evaluate_selection.py"),
                "--inventory", str(source), "--backend", "vulkan",
                "--prefer-render-luid", LUID, "--output", str(output),
            ], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            report = json.loads(output.read_text(encoding="utf-8"))
            self.assertEqual(len(report["inventory_sha256"]), 64)
            self.assertEqual(report["decision"]["status"],
                             "candidate_ready_for_standalone_vulkan_probe")


if __name__ == "__main__":
    unittest.main()

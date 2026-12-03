import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_DIR))

from match_adapters import ReportError, match_reports, normalize_luid


def dxgi(index=0, luid="0x00000001:0x00000002",
         vendor_id="0x10DE", device_id="0x2684"):
    return {
        "index": index,
        "description": "Example adapter",
        "vendor_id": vendor_id,
        "device_id": device_id,
        "adapter_luid": luid,
    }


def vulkan(index=0, luid="0x00000001:0x00000002",
           valid=True, vendor_id="0x10DE", device_id="0x2684"):
    return {
        "index": index,
        "name": "Example Vulkan device",
        "vendor_id": vendor_id,
        "device_id": device_id,
        "device_luid_valid": valid,
        "device_luid": luid,
    }


class NormalizeLuidTests(unittest.TestCase):
    def test_normalizes_case_and_zero_padding(self):
        self.assertEqual(
            normalize_luid("0x1:0X2"),
            "0x00000001:0x00000002",
        )

    def test_rejects_invalid_luid(self):
        self.assertIsNone(normalize_luid("not-a-luid"))
        self.assertIsNone(normalize_luid("0x100000000:0x2"))
        self.assertIsNone(normalize_luid(None))


class MatchReportsTests(unittest.TestCase):
    def test_exact_luid_and_ids_match(self):
        report = match_reports(
            {"schema_version": 1, "adapters": [dxgi()]},
            {"schema_version": 1, "devices": [vulkan()]},
        )
        self.assertEqual(report["summary"]["matched_count"], 1)
        self.assertEqual(report["matches"][0]["match_method"], "exact_adapter_luid")
        self.assertEqual(report["summary"]["identity_conflict_count"], 0)

    def test_missing_vulkan_luid_is_not_guessed(self):
        report = match_reports(
            {"schema_version": 1, "adapters": [dxgi()]},
            {"schema_version": 1, "devices": [vulkan(luid="", valid=False)]},
        )
        self.assertEqual(report["summary"]["matched_count"], 0)
        self.assertEqual(report["unmatched_vulkan"][0]["reason"],
                         "vulkan_luid_unavailable")
        self.assertEqual(report["summary"]["unmatched_dxgi_count"], 1)

    def test_duplicate_luid_is_ambiguous(self):
        report = match_reports(
            {"schema_version": 1, "adapters": [dxgi(0), dxgi(1)]},
            {"schema_version": 1, "devices": [vulkan()]},
        )
        self.assertEqual(report["summary"]["ambiguous_luid_count"], 1)
        self.assertEqual(report["summary"]["matched_count"], 0)

    def test_vendor_or_device_mismatch_is_conflict(self):
        report = match_reports(
            {"schema_version": 1, "adapters": [dxgi()]},
            {"schema_version": 1, "devices": [vulkan(device_id="0x1234")]},
        )
        self.assertEqual(report["summary"]["identity_conflict_count"], 1)
        self.assertEqual(report["summary"]["matched_count"], 0)

    def test_invalid_schema_is_rejected(self):
        with self.assertRaises(ReportError):
            match_reports(
                {"schema_version": 2, "adapters": []},
                {"schema_version": 1, "devices": []},
            )

    def test_unmatched_vulkan_device_is_reported(self):
        report = match_reports(
            {"schema_version": 1, "adapters": []},
            {"schema_version": 1, "devices": [vulkan()]},
        )
        self.assertEqual(report["summary"]["unmatched_vulkan_count"], 1)
        self.assertEqual(report["unmatched_vulkan"][0]["reason"],
                         "no_dxgi_adapter_with_same_luid")

    def test_cli_strict_exit_code(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            temp = Path(temp_dir)
            dxgi_file = temp / "dxgi.json"
            vk_file = temp / "vulkan.json"
            dxgi_file.write_text(json.dumps({
                "schema_version": 1, "adapters": [dxgi()]
            }), encoding="utf-8")
            vk_file.write_text(json.dumps({
                "schema_version": 1, "devices": []
            }), encoding="utf-8")

            process = subprocess.run(
                [
                    sys.executable, str(SCRIPT_DIR / "match_adapters.py"),
                    "--dxgi", str(dxgi_file),
                    "--vulkan", str(vk_file),
                    "--strict",
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(process.returncode, 1, process.stderr)
            parsed = json.loads(process.stdout)
            self.assertEqual(parsed["summary"]["unmatched_dxgi_count"], 1)


if __name__ == "__main__":
    unittest.main()

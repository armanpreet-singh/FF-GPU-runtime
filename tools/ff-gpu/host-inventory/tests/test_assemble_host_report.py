import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_DIR))

from assemble_host_report import HostReportError, build_host_report


def dxgi_adapter(
    index=0,
    luid="0x00000001:0x00000002",
    vendor_id="0x10DE",
    device_id="0x2684",
    outputs=1,
):
    return {
        "index": index,
        "description": "Example display adapter",
        "vendor": "NVIDIA",
        "vendor_id": vendor_id,
        "device_id": device_id,
        "adapter_luid": luid,
        "attached_output_count": outputs,
        "adapter_kind": "hardware (integrated/discrete not inferred)",
    }


def vulkan_device(
    index=0,
    luid="0x00000001:0x00000002",
    valid=True,
    vendor_id="0x10DE",
    device_id="0x2684",
):
    return {
        "index": index,
        "name": "Example Vulkan device",
        "vendor": "NVIDIA",
        "vendor_id": vendor_id,
        "device_id": device_id,
        "device_type": "discrete",
        "device_luid_valid": valid,
        "device_luid": luid if valid else "",
        "has_graphics_queue": True,
        "graphics_queue_family_index": 0,
    }


def display_topology_report(
    *,
    source_luid="0x00000001:0x00000002",
    target_luid="0x00000001:0x00000002",
    active=True,
    path_flags=1,
):
    return {
        "schema_version": 1,
        "report_kind": "ff-gpu-display-topology",
        "capture_source": "QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS)",
        "active_path_count": 1,
        "paths": [{
            "path_index": 0,
            "active": active,
            "path_flags": path_flags,
            "source": {
                "adapter_luid": source_luid,
                "source_id": 0,
                "gdi_device_name": r"\\\\.\\DISPLAY1",
                "adapter_device_path": r"\\\\?\\display#adapter",
                "name_query_error": 0,
                "adapter_name_query_error": 0,
            },
            "target": {
                "adapter_luid": target_luid,
                "target_id": 1,
                "monitor_friendly_name": "Example Monitor",
                "monitor_device_path": r"\\\\?\\display#monitor",
                "adapter_device_path": r"\\\\?\\display#adapter",
                "output_technology": 5,
                "output_technology_name": "HDMI",
                "rotation": 1,
                "scaling": 1,
                "refresh_rate_hz": 60.0,
                "target_available": True,
                "status_flags": 1,
                "name_query_error": 0,
                "adapter_name_query_error": 0,
            },
        }],
        "interpretation": "Active Windows desktop paths only.",
    }


def wgl_report(
    *,
    context=True,
    extension_available=False,
    nv=None,
    amd=None,
):
    return {
        "schema_version": 1,
        "probe": "WGL capability inventory",
        "context_available": context,
        "context_error": None if context else "test context unavailable",
        "extension_source": "wglGetExtensionsStringARB" if extension_available else "",
        "wgl_extension_string_available": extension_available,
        "wgl_extension_count": 2 if extension_available else 0,
        "gl_vendor": "Example GL vendor" if context else "",
        "gl_renderer": "Example GL renderer" if context else "",
        "gl_version": "4.6" if context else "",
        "capabilities": {
            "wgl_nv_gpu_affinity_advertised": nv,
            "wgl_amd_gpu_association_advertised": amd,
        },
        "adapter_selection": {
            "applied": False,
            "render_adapter_luid": None,
        },
    }


class BuildHostReportTests(unittest.TestCase):
    def setUp(self):
        self.dxgi = {"schema_version": 1, "adapters": [dxgi_adapter()]}
        self.vulkan = {
            "schema_version": 1,
            "vulkan_available": True,
            "devices": [vulkan_device()],
            "selection": None,
        }

    def test_exact_identity_correlation_keeps_render_and_present_unknown(self):
        report = build_host_report(
            self.dxgi,
            self.vulkan,
            wgl_report(),
            generated_at_utc="2026-12-03T00:00:00Z",
        )
        self.assertEqual(report["summary"]["exact_luid_match_count"], 1)
        self.assertEqual(
            report["dxgi_vulkan_correlation"]["matches"][0]["match_method"],
            "exact_adapter_luid",
        )
        self.assertEqual(report["summary"]["render_adapter_identity"], "unresolved")
        self.assertEqual(
            report["summary"]["presentation_window_adapter_identity"],
            "unresolved",
        )
        self.assertIsNone(report["default_wgl_context"]["render_adapter_luid"])
        self.assertIsNone(
            report["dxgi_output_inventory"]["presentation_window_adapter_luid"]
        )
        self.assertEqual(
            report["dxgi_output_inventory"]["adapters"][0]["attached_output_count"],
            1,
        )

    def test_active_display_path_source_and_target_match_dxgi_by_exact_luid(self):
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=display_topology_report(),
        )
        topology = report["windows_display_topology"]
        self.assertEqual(topology["active_path_count"], 1)
        path = topology["paths"][0]
        self.assertEqual(path["source_adapter_dxgi_correlation"]["status"], "matched_exact_luid")
        self.assertEqual(path["target_adapter_dxgi_correlation"]["status"], "matched_exact_luid")
        self.assertEqual(path["target_adapter_dxgi_correlation"]["dxgi_adapter"]["vendor_id"], "0x10DE")
        self.assertEqual(report["summary"]["active_display_path_count"], 1)
        self.assertEqual(report["summary"]["display_path_source_adapter_dxgi_match_count"], 1)
        self.assertEqual(report["summary"]["display_path_target_adapter_dxgi_match_count"], 1)
        self.assertFalse(topology["qemu_window_path_identified"])
        self.assertIsNone(report["adapter_routing"]["emulator_presentation_adapter_luid"])

    def test_unmatched_display_target_luid_stays_unresolved(self):
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=display_topology_report(
                target_luid="0x00000001:0x00000003"
            ),
        )
        path = report["windows_display_topology"]["paths"][0]
        self.assertEqual(path["source_adapter_dxgi_correlation"]["status"], "matched_exact_luid")
        self.assertEqual(path["target_adapter_dxgi_correlation"]["status"], "no_exact_dxgi_luid_match")
        self.assertIn("did not uniquely match a DXGI adapter", " ".join(report["warnings"]))

    def test_duplicate_dxgi_luid_is_reported_as_ambiguous_for_display_path(self):
        duplicate = dxgi_adapter(index=1)
        report = build_host_report(
            {"schema_version": 1, "adapters": [dxgi_adapter(), duplicate]},
            self.vulkan,
            wgl_report(),
            display_topology=display_topology_report(),
        )
        path = report["windows_display_topology"]["paths"][0]
        self.assertEqual(path["source_adapter_dxgi_correlation"]["status"], "ambiguous_dxgi_luid")
        self.assertEqual(path["target_adapter_dxgi_correlation"]["status"], "ambiguous_dxgi_luid")

    def test_display_topology_is_optional_and_not_inferred(self):
        report = build_host_report(self.dxgi, self.vulkan, wgl_report())
        self.assertIsNone(report["windows_display_topology"])
        self.assertIsNone(report["summary"]["active_display_path_count"])
        self.assertIn("display topology was not captured", " ".join(report["warnings"]))

    def test_invalid_display_path_luid_is_rejected(self):
        bad = display_topology_report(source_luid="GPU-NAME")
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, wgl_report(), display_topology=bad)

    def test_inactive_path_is_rejected_from_active_path_capture(self):
        bad = display_topology_report(active=False)
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, wgl_report(), display_topology=bad)

    def test_display_path_count_must_match_path_array(self):
        bad = display_topology_report()
        bad["active_path_count"] = 2
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, wgl_report(), display_topology=bad)

    def test_wgl_affinity_unknown_is_preserved_as_null(self):
        report = build_host_report(self.dxgi, self.vulkan, wgl_report())
        caps = report["default_wgl_context"]["capabilities"]
        self.assertIsNone(caps["wgl_nv_gpu_affinity_advertised"])
        self.assertIsNone(caps["wgl_amd_gpu_association_advertised"])
        self.assertIn(
            "vendor affinity capability is unknown",
            " ".join(report["warnings"]),
        )

    def test_wgl_known_capability_true_and_false_are_preserved(self):
        report = build_host_report(
            self.dxgi,
            self.vulkan,
            wgl_report(extension_available=True, nv=True, amd=False),
        )
        caps = report["default_wgl_context"]["capabilities"]
        self.assertIs(caps["wgl_nv_gpu_affinity_advertised"], True)
        self.assertIs(caps["wgl_amd_gpu_association_advertised"], False)

    def test_vulkan_unavailable_still_reports_dxgi_and_wgl(self):
        report = build_host_report(
            self.dxgi,
            {"schema_version": 1, "vulkan_available": False,
             "error": "Vulkan loader unavailable"},
            wgl_report(),
        )
        self.assertFalse(report["summary"]["vulkan_available"])
        self.assertEqual(report["summary"]["vulkan_device_count"], 0)
        self.assertEqual(report["summary"]["exact_luid_match_count"], 0)
        self.assertEqual(report["summary"]["unmatched_dxgi_count"], 1)
        self.assertIsNone(report["adapter_routing"]["emulator_render_adapter_luid"])

    def test_device_identity_conflict_is_not_hidden(self):
        changed = {"schema_version": 1, "vulkan_available": True,
                   "devices": [vulkan_device(device_id="0x1234")]}
        report = build_host_report(self.dxgi, changed, wgl_report())
        self.assertEqual(report["summary"]["identity_conflict_count"], 1)
        self.assertEqual(report["summary"]["exact_luid_match_count"], 0)

    def test_wgl_false_capability_is_rejected_when_extension_string_unknown(self):
        bad_wgl = wgl_report(nv=False, amd=False)
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, bad_wgl)

    def test_wgl_boolean_capability_is_required_when_extension_string_available(self):
        bad_wgl = wgl_report(extension_available=True, nv=None, amd=True)
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, bad_wgl)

    def test_wgl_cannot_advertise_extensions_without_context(self):
        bad_wgl = wgl_report(context=False, extension_available=True, nv=True, amd=False)
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, bad_wgl)

    def test_wrong_schema_is_rejected(self):
        with self.assertRaises(HostReportError):
            build_host_report(
                {"schema_version": 2, "adapters": []},
                self.vulkan,
                wgl_report(),
            )


class HostReportCliTests(unittest.TestCase):
    def test_cli_assembles_report_and_hashes_inputs(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            inputs = {
                "dxgi": root / "dxgi.json",
                "vulkan": root / "vulkan.json",
                "wgl": root / "wgl.json",
                "display_topology": root / "display-topology.json",
            }
            inputs["dxgi"].write_text(
                json.dumps({"schema_version": 1, "adapters": [dxgi_adapter()]}),
                encoding="utf-8",
            )
            inputs["vulkan"].write_text(
                json.dumps({"schema_version": 1, "vulkan_available": True,
                            "devices": [vulkan_device()], "selection": None}),
                encoding="utf-8",
            )
            inputs["wgl"].write_text(json.dumps(wgl_report()), encoding="utf-8")
            inputs["display_topology"].write_text(
                json.dumps(display_topology_report()), encoding="utf-8"
            )
            output = root / "reports" / "host.json"
            process = subprocess.run(
                [
                    sys.executable, str(SCRIPT_DIR / "assemble_host_report.py"),
                    "--dxgi", str(inputs["dxgi"]),
                    "--vulkan", str(inputs["vulkan"]),
                    "--wgl", str(inputs["wgl"]),
                    "--display-topology", str(inputs["display_topology"]),
                    "--output", str(output),
                ],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(process.returncode, 0, process.stderr)
            report = json.loads(output.read_text(encoding="utf-8"))
            self.assertEqual(report["report_kind"], "ff-gpu-host-graphics-inventory")
            self.assertEqual(
                set(report["input_reports"]),
                {"dxgi", "vulkan", "wgl", "display_topology"},
            )
            self.assertEqual(report["summary"]["active_display_path_count"], 1)
            for source in report["input_reports"].values():
                self.assertEqual(len(source["sha256"]), 64)
            self.assertEqual(report["summary"]["exact_luid_match_count"], 1)


if __name__ == "__main__":
    unittest.main()

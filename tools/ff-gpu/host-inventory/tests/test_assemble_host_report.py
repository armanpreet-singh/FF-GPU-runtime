import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_DIR))

from assemble_host_report import HostReportError, build_host_report, parse_emulator_context_log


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
    window_context=None,
):
    report = {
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
                "gdi_device_name": r"\\.\DISPLAY1",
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
    if window_context is not None:
        report["window_context"] = window_context
    return report


def window_context_fixture(
    *,
    monitor_name=r"\\.\DISPLAY1",
    indices=None,
    status=None,
    render_luid=None,
):
    indices = [0] if indices is None else indices
    return {
        "selection_method": "pid_largest_visible_top_level_window",
        "hwnd": "0x12345",
        "process_id": 4321,
        "window_title": "FF-GPU test window",
        "window_class": "SDL_app",
        "window_visible": True,
        "window_rect": {"left": 10, "top": 20, "right": 810, "bottom": 620},
        "monitor": {
            "gdi_device_name": monitor_name,
            "monitor_rect": {"left": 0, "top": 0, "right": 1920, "bottom": 1080},
            "work_area_rect": {"left": 0, "top": 0, "right": 1920, "bottom": 1040},
            "is_primary": True,
        },
        "monitor_selection_policy": "MonitorFromWindow_largest_intersection_or_nearest",
        "matched_active_path_count": len(indices),
        "matched_active_path_indices": indices,
        "path_match_status": status or (
            "matched_active_display_path" if indices
            else "no_active_path_matches_window_monitor"
        ),
        "window_render_adapter_luid": render_luid,
        "qemu_render_adapter_identity": "unresolved",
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


GL_IDENTITY_UNAVAILABLE_LINE = (
    "[FF-GPU] host GL context identity unavailable; current context/driver query failed"
)
GL_IDENTITY_SUCCESS_LINE = (
    '[FF-GPU] host GL context identity: vendor="Example" renderer="Example GL" version="4.6" GLSL="4.60"'
)


def capture_metadata_fixture(
    session_id="capture-session-a",
    captured_at_utc="2026-12-04T10:00:00.000Z",
):
    return {
        "captured_at_utc": captured_at_utc,
        "capture_session_id": session_id,
    }


def emulator_context_log(
    *,
    luid="0x00000001:0x00000002",
    source_id=0,
    open_status="0x00000000",
    close_status="0x00000000",
    session_id="capture-session-a",
    captured_at_utc="2026-12-04T10:00:03.000Z",
    include_capture_metadata=True,
):
    metadata_line = (
        "[FF-GPU] emulator capture metadata: "
        f"captured_at_utc={captured_at_utc} "
        f"capture_session_id={session_id if session_id is not None else '-'}\n"
        if include_capture_metadata else ""
    )
    return (
        metadata_line
        + GL_IDENTITY_SUCCESS_LINE + "\n"
        "[FF-GPU] main WGL context HDC adapter association: "
        f"luid={luid} vidpn_source_id={source_id} open_status={open_status} "
        f"close_status={close_status}; render_adapter_luid=unresolved\n"
    )


class BuildHostReportTests(unittest.TestCase):
    def setUp(self):
        self.dxgi = {"schema_version": 1, "adapters": [dxgi_adapter()]}
        self.vulkan = {
            "schema_version": 1,
            "vulkan_available": True,
            "devices": [vulkan_device()],
            "selection": None,
        }

    def test_probe_capture_metadata_reports_matching_session_and_time_span(self):
        dxgi = {**self.dxgi, "capture_metadata": capture_metadata_fixture(
            captured_at_utc="2026-12-04T10:00:00.000Z")}
        vulkan = {**self.vulkan, "capture_metadata": capture_metadata_fixture(
            captured_at_utc="2026-12-04T10:00:01.250Z")}
        wgl = {**wgl_report(), "capture_metadata": capture_metadata_fixture(
            captured_at_utc="2026-12-04T10:00:02.500Z")}
        topology = {
            **display_topology_report(),
            "capture_metadata": capture_metadata_fixture(
                captured_at_utc="2026-12-04T10:00:03.000Z"),
        }
        report = build_host_report(dxgi, vulkan, wgl, display_topology=topology)
        consistency = report["probe_capture_consistency"]
        self.assertEqual(consistency["status"], "consistent_capture_session")
        self.assertEqual(consistency["capture_session_id"], "capture-session-a")
        self.assertEqual(consistency["capture_time_span_ms"], 3000)
        self.assertTrue(consistency["capture_times_complete"])
        self.assertEqual(
            report["summary"]["probe_capture_session_status"],
            "consistent_capture_session",
        )

    def test_probe_capture_metadata_rejects_mixed_sessions(self):
        dxgi = {**self.dxgi, "capture_metadata": capture_metadata_fixture()}
        vulkan = {**self.vulkan, "capture_metadata": capture_metadata_fixture("session-b")}
        wgl = {**wgl_report(), "capture_metadata": capture_metadata_fixture()}
        report = build_host_report(dxgi, vulkan, wgl)
        self.assertEqual(
            report["probe_capture_consistency"]["status"],
            "mixed_capture_sessions",
        )
        self.assertIsNone(report["probe_capture_consistency"]["capture_session_id"])
        self.assertIn("different capture_session_id", " ".join(report["warnings"]))

    def test_probe_capture_metadata_distinguishes_missing_ids_and_legacy_reports(self):
        dxgi = {**self.dxgi, "capture_metadata": capture_metadata_fixture(None)}
        vulkan = {**self.vulkan, "capture_metadata": capture_metadata_fixture(None)}
        wgl = {**wgl_report(), "capture_metadata": capture_metadata_fixture(None)}
        report = build_host_report(dxgi, vulkan, wgl)
        self.assertEqual(
            report["probe_capture_consistency"]["status"],
            "capture_session_id_not_provided",
        )
        self.assertEqual(report["probe_capture_consistency"]["capture_time_span_ms"], 0)
        legacy = build_host_report(self.dxgi, self.vulkan, wgl_report())
        self.assertEqual(
            legacy["probe_capture_consistency"]["status"],
            "legacy_capture_metadata_missing",
        )
        self.assertIsNone(legacy["probe_capture_consistency"]["capture_time_span_ms"])

    def test_probe_capture_metadata_marks_partial_reports_and_partial_ids(self):
        captured = capture_metadata_fixture()
        dxgi = {**self.dxgi, "capture_metadata": captured}
        partial = build_host_report(dxgi, self.vulkan, wgl_report())
        self.assertEqual(
            partial["probe_capture_consistency"]["status"],
            "capture_metadata_incomplete",
        )
        self.assertIsNone(partial["probe_capture_consistency"]["capture_time_span_ms"])

        vulkan = {**self.vulkan, "capture_metadata": capture_metadata_fixture()}
        wgl = {**wgl_report(), "capture_metadata": capture_metadata_fixture(None)}
        partial_ids = build_host_report(dxgi, vulkan, wgl)
        self.assertEqual(
            partial_ids["probe_capture_consistency"]["status"],
            "capture_session_id_incomplete",
        )
        self.assertIsNone(partial_ids["probe_capture_consistency"]["capture_session_id"])

    def test_probe_capture_metadata_rejects_invalid_timestamp_and_session_id(self):
        invalid_time = {
            **self.dxgi,
            "capture_metadata": capture_metadata_fixture(
                captured_at_utc="2026-99-99T10:00:00.000Z"
            ),
        }
        with self.assertRaises(HostReportError):
            build_host_report(invalid_time, self.vulkan, wgl_report())
        invalid_id = {
            **self.dxgi,
            "capture_metadata": capture_metadata_fixture("bad/id"),
        }
        with self.assertRaises(HostReportError):
            build_host_report(invalid_id, self.vulkan, wgl_report())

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

    def test_window_context_maps_selected_monitor_to_active_display_path_without_render_claim(self):
        topology = display_topology_report(
            window_context=window_context_fixture()
        )
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(), display_topology=topology
        )
        context = report["windows_display_topology"]["window_context"]
        self.assertEqual(context["window_monitor_source_adapter_luids"], ["0x00000001:0x00000002"])
        self.assertEqual(context["window_monitor_target_adapter_luids"], ["0x00000001:0x00000002"])
        self.assertEqual(len(context["matched_active_paths"]), 1)
        self.assertEqual(
            context["matched_active_paths"][0]["source_adapter_dxgi_correlation"]["status"],
            "matched_exact_luid",
        )
        self.assertEqual(context["window_render_adapter_identity"], "unresolved")
        self.assertIsNone(context["qemu_render_adapter_luid"])
        self.assertEqual(report["summary"]["window_monitor_matched_path_count"], 1)

    def test_window_context_rejects_path_index_out_of_range(self):
        topology = display_topology_report(
            window_context=window_context_fixture(indices=[1])
        )
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, wgl_report(), display_topology=topology)

    def test_window_context_rejects_path_for_another_monitor(self):
        topology = display_topology_report(
            window_context=window_context_fixture(monitor_name=r"\\.\DISPLAY2")
        )
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, wgl_report(), display_topology=topology)

    def test_window_context_rejects_a_claimed_render_adapter(self):
        topology = display_topology_report(
            window_context=window_context_fixture(render_luid="0x00000001:0x00000002")
        )
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, wgl_report(), display_topology=topology)

    def test_window_context_accepts_unmatched_monitor_without_guessing(self):
        topology = display_topology_report(
            window_context=window_context_fixture(
                monitor_name=r"\\.\DISPLAY2", indices=[]
            )
        )
        topology["window_context"]["path_match_status"] = "no_active_path_matches_window_monitor"
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(), display_topology=topology
        )
        context = report["windows_display_topology"]["window_context"]
        self.assertEqual(context["matched_active_paths"], [])
        self.assertEqual(context["window_monitor_source_adapter_luids"], [])
        self.assertEqual(context["window_render_adapter_identity"], "unresolved")

    def test_emulator_capture_metadata_participates_in_session_consistency(self):
        session = "capture-session-a"
        dxgi = {
            **self.dxgi,
            "capture_metadata": capture_metadata_fixture(
                session_id=session,
                captured_at_utc="2026-12-04T10:00:00.000Z",
            ),
        }
        vulkan = {
            **self.vulkan,
            "capture_metadata": capture_metadata_fixture(
                session_id=session,
                captured_at_utc="2026-12-04T10:00:01.000Z",
            ),
        }
        wgl = {
            **wgl_report(),
            "capture_metadata": capture_metadata_fixture(
                session_id=session,
                captured_at_utc="2026-12-04T10:00:02.000Z",
            ),
        }
        topology = {
            **display_topology_report(),
            "capture_metadata": capture_metadata_fixture(
                session_id=session,
                captured_at_utc="2026-12-04T10:00:02.500Z",
            ),
        }
        context = parse_emulator_context_log(emulator_context_log(
            session_id=session,
            captured_at_utc="2026-12-04T10:00:03.000Z",
        ))
        report = build_host_report(
            dxgi, vulkan, wgl,
            input_hashes={"emulator_log": {"file": "qemu.log", "sha256": "a" * 64}},
            display_topology=topology,
            emulator_context=context,
        )
        consistency = report["probe_capture_consistency"]
        self.assertEqual(consistency["status"], "consistent_capture_session")
        self.assertEqual(consistency["capture_session_id"], session)
        self.assertTrue(consistency["emulator_log_included_in_session_check"])
        self.assertEqual(
            consistency["inputs"]["emulator_log"]["captured_at_utc"],
            "2026-12-04T10:00:03.000Z",
        )
        self.assertEqual(consistency["capture_time_span_ms"], 3000)

    def test_emulator_capture_metadata_mixed_session_is_reported(self):
        reports = [
            {**self.dxgi, "capture_metadata": capture_metadata_fixture()},
            {**self.vulkan, "capture_metadata": capture_metadata_fixture()},
            {**wgl_report(), "capture_metadata": capture_metadata_fixture()},
        ]
        context = parse_emulator_context_log(
            emulator_context_log(session_id="different-session")
        )
        report = build_host_report(
            *reports,
            input_hashes={"emulator_log": {"file": "qemu.log", "sha256": "b" * 64}},
            emulator_context=context,
        )
        consistency = report["probe_capture_consistency"]
        self.assertEqual(consistency["status"], "mixed_capture_sessions")
        self.assertIsNone(consistency["capture_session_id"])
        self.assertIn("different capture_session_id", " ".join(report["warnings"]))

    def test_legacy_emulator_log_is_a_missing_capture_metadata_input(self):
        reports = [
            {**self.dxgi, "capture_metadata": capture_metadata_fixture()},
            {**self.vulkan, "capture_metadata": capture_metadata_fixture()},
            {**wgl_report(), "capture_metadata": capture_metadata_fixture()},
        ]
        context = parse_emulator_context_log(
            emulator_context_log(include_capture_metadata=False)
        )
        report = build_host_report(
            *reports,
            input_hashes={"emulator_log": {"file": "qemu.log", "sha256": "c" * 64}},
            emulator_context=context,
        )
        consistency = report["probe_capture_consistency"]
        self.assertEqual(consistency["status"], "capture_metadata_incomplete")
        self.assertTrue(consistency["emulator_log_included_in_session_check"])
        self.assertIsNone(consistency["inputs"]["emulator_log"])
        self.assertIn("missing input", consistency["emulator_log_provenance"])

    def test_emulator_capture_metadata_without_session_id_is_preserved(self):
        context = parse_emulator_context_log(
            emulator_context_log(session_id=None)
        )
        self.assertEqual(
            context["capture_metadata"]["captured_at_utc"],
            "2026-12-04T10:00:03.000Z",
        )
        self.assertIsNone(context["capture_metadata"]["capture_session_id"])

    def test_emulator_capture_metadata_rejects_invalid_and_duplicate_records(self):
        invalid = emulator_context_log(session_id="!")
        with self.assertRaises(HostReportError):
            parse_emulator_context_log(invalid)
        duplicate = emulator_context_log() + emulator_context_log()
        with self.assertRaises(HostReportError):
            parse_emulator_context_log(duplicate)
    def test_emulator_hdc_luid_and_vidpn_source_join_dxgi_and_active_path(self):
        context = parse_emulator_context_log(emulator_context_log())
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=display_topology_report(),
            emulator_context=context,
        )
        associated = report["emulator_context"]["adapter_mapping"]
        self.assertEqual(associated["adapter_luid"], "0x00000001:0x00000002")
        self.assertEqual(associated["dxgi_adapter_correlation"]["status"], "matched_exact_luid")
        self.assertEqual(
            associated["display_source_correlation"]["status"],
            "matched_exact_adapter_luid_and_source_id",
        )
        self.assertEqual(associated["display_source_correlation"]["matched_active_path_indices"], [0])
        self.assertEqual(report["summary"]["emulator_context_hdc_active_source_path_count"], 1)
        self.assertEqual(
            report["emulator_context"]["window_monitor_correlation"]["status"],
            "window_context_not_supplied",
        )
        self.assertIsNone(report["emulator_context"]["render_adapter_luid"])
        self.assertEqual(report["emulator_context"]["render_adapter_identity"], "unresolved")
        self.assertIsNone(report["adapter_routing"]["emulator_render_adapter_luid"])

    def test_emulator_hdc_path_matches_qemu_window_monitor_active_path(self):
        context = parse_emulator_context_log(emulator_context_log())
        topology = display_topology_report(window_context=window_context_fixture())
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=topology, emulator_context=context,
        )
        correlation = report["emulator_context"]["window_monitor_correlation"]
        self.assertEqual(correlation["status"], "matched_same_active_path")
        self.assertEqual(correlation["hdc_active_path_indices"], [0])
        self.assertEqual(correlation["window_monitor_active_path_indices"], [0])
        self.assertEqual(correlation["shared_active_path_indices"], [0])
        self.assertEqual(
            report["summary"]["emulator_context_hdc_window_monitor_correlation_status"],
            "matched_same_active_path",
        )
        self.assertEqual(report["summary"]["emulator_context_hdc_window_monitor_shared_path_count"], 1)
        self.assertEqual(report["summary"]["render_adapter_identity"], "unresolved")

    def test_emulator_hdc_path_not_on_qemu_window_monitor_is_explicit(self):
        topology = display_topology_report()
        first = topology["paths"][0]
        second = {
            **first,
            "path_index": 1,
            "source": {
                **first["source"],
                "source_id": 5,
                "gdi_device_name": r"\\.\DISPLAY2",
            },
            "target": {**first["target"], "target_id": 2},
        }
        topology["paths"].append(second)
        topology["active_path_count"] = 2
        topology["window_context"] = window_context_fixture(
            monitor_name=r"\\.\DISPLAY2", indices=[1],
        )
        context = parse_emulator_context_log(emulator_context_log(source_id=0))
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=topology, emulator_context=context,
        )
        correlation = report["emulator_context"]["window_monitor_correlation"]
        self.assertEqual(correlation["status"], "hdc_source_path_not_on_window_monitor")
        self.assertEqual(correlation["hdc_active_path_indices"], [0])
        self.assertEqual(correlation["window_monitor_active_path_indices"], [1])
        self.assertEqual(correlation["shared_active_path_indices"], [])
        self.assertEqual(report["summary"]["emulator_context_hdc_window_monitor_shared_path_count"], 0)
        self.assertEqual(report["summary"]["render_adapter_identity"], "unresolved")

    def test_emulator_hdc_window_monitor_cross_check_keeps_unavailable_states(self):
        line = (
            "[FF-GPU] main WGL context HDC adapter association unavailable: "
            "D3DKMT entrypoints or current HDC unavailable; render_adapter_luid=unresolved"
        )
        context = parse_emulator_context_log(GL_IDENTITY_SUCCESS_LINE + "\n" + line)
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=display_topology_report(
                window_context=window_context_fixture()
            ),
            emulator_context=context,
        )
        self.assertEqual(
            report["emulator_context"]["window_monitor_correlation"]["status"],
            "hdc_mapping_unavailable",
        )
        self.assertIsNone(report["summary"]["emulator_context_hdc_window_monitor_shared_path_count"])
        self.assertIsNone(report["emulator_context"]["render_adapter_luid"])

    def test_emulator_hdc_requires_exact_vidpn_source_id(self):
        topology = display_topology_report(window_context=window_context_fixture())
        topology["paths"][0]["source"]["source_id"] = 5
        context = parse_emulator_context_log(emulator_context_log(source_id=0))
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=topology, emulator_context=context,
        )
        associated = report["emulator_context"]["adapter_mapping"]
        self.assertEqual(associated["dxgi_adapter_correlation"]["status"], "matched_exact_luid")
        self.assertEqual(
            associated["display_source_correlation"]["status"],
            "no_matching_active_display_source",
        )
        self.assertEqual(report["summary"]["emulator_context_hdc_active_source_path_count"], 0)
        self.assertEqual(
            report["emulator_context"]["window_monitor_correlation"]["status"],
            "hdc_active_source_path_unavailable",
        )
        self.assertEqual(report["summary"]["emulator_context_hdc_window_monitor_shared_path_count"], 0)

    def test_emulator_hdc_dxgi_duplicate_luid_is_ambiguous(self):
        context = parse_emulator_context_log(emulator_context_log())
        report = build_host_report(
            {"schema_version": 1, "adapters": [dxgi_adapter(), dxgi_adapter(index=1)]},
            self.vulkan, wgl_report(),
            display_topology=display_topology_report(), emulator_context=context,
        )
        associated = report["emulator_context"]["adapter_mapping"]
        self.assertEqual(associated["dxgi_adapter_correlation"]["status"], "ambiguous_dxgi_luid")

    def test_emulator_hdc_api_unavailable_is_nonfatal_and_unresolved(self):
        line = (
            "[FF-GPU] main WGL context HDC adapter association unavailable: "
            "D3DKMT entrypoints or current HDC unavailable; render_adapter_luid=unresolved"
        )
        context = parse_emulator_context_log(GL_IDENTITY_SUCCESS_LINE + "\n" + line)
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=display_topology_report(), emulator_context=context,
        )
        associated = report["emulator_context"]["adapter_mapping"]
        self.assertFalse(associated["api_available"])
        self.assertFalse(associated["mapping_succeeded"])
        self.assertEqual(associated["display_source_correlation"]["status"], "mapping_unavailable")
        self.assertIsNone(associated["adapter_luid"])
        self.assertIsNone(report["adapter_routing"]["emulator_render_adapter_luid"])

    def test_emulator_main_gl_identity_failure_preserves_unattempted_hdc_state(self):
        context = parse_emulator_context_log(GL_IDENTITY_UNAVAILABLE_LINE + "\n")
        self.assertFalse(context["main_gl_identity_query"]["available"])
        self.assertFalse(context["adapter_mapping"]["attempted"])
        self.assertIsNone(context["adapter_mapping"]["api_available"])
        report = build_host_report(
            self.dxgi, self.vulkan, wgl_report(),
            display_topology=display_topology_report(), emulator_context=context,
        )
        mapping = report["emulator_context"]["adapter_mapping"]
        self.assertEqual(mapping["display_source_correlation"]["status"], "context_identity_unavailable")
        self.assertFalse(report["summary"]["emulator_context_main_gl_identity_query_available"])
        self.assertFalse(report["summary"]["emulator_context_hdc_mapping_attempted"])
        self.assertFalse(report["summary"]["emulator_context_hdc_mapping_succeeded"])
        self.assertIsNone(report["summary"]["emulator_context_hdc_dxgi_match_status"])
        self.assertIsNone(report["summary"]["emulator_context_hdc_active_source_path_count"])
        self.assertIsNone(report["emulator_context"]["render_adapter_luid"])
        self.assertEqual(report["emulator_context"]["render_adapter_identity"], "unresolved")
        self.assertIn("HDC/D3DKMT association was not attempted", " ".join(report["warnings"]))

    def test_emulator_main_gl_identity_failure_rejects_hdc_record(self):
        contradictory = (
            GL_IDENTITY_UNAVAILABLE_LINE + "\n"
            + emulator_context_log().splitlines()[-1] + "\n"
        )
        with self.assertRaises(HostReportError):
            parse_emulator_context_log(contradictory)

    def test_emulator_hdc_open_failure_does_not_invent_luid(self):
        line = (
            "[FF-GPU] main WGL context HDC adapter association unavailable: "
            "D3DKMTOpenAdapterFromHdc status=0xC0000001; render_adapter_luid=unresolved"
        )
        context = parse_emulator_context_log(GL_IDENTITY_SUCCESS_LINE + "\n" + line)
        report = build_host_report(self.dxgi, self.vulkan, wgl_report(), emulator_context=context)
        mapping = report["emulator_context"]["adapter_mapping"]
        self.assertTrue(mapping["api_available"])
        self.assertFalse(mapping["mapping_succeeded"])
        self.assertEqual(mapping["open_status"], 0xC0000001)
        self.assertIsNone(mapping["adapter_luid"])

    def test_emulator_hdc_close_failure_is_preserved_as_warning(self):
        context = parse_emulator_context_log(
            emulator_context_log(close_status="0xC0000001")
        )
        report = build_host_report(self.dxgi, self.vulkan, wgl_report(), emulator_context=context)
        self.assertEqual(report["emulator_context"]["adapter_mapping"]["close_status"], 0xC0000001)
        self.assertIn("D3DKMTCloseAdapter", " ".join(report["warnings"]))

    def test_emulator_log_requires_exactly_one_recognized_hdc_record(self):
        with self.assertRaises(HostReportError):
            parse_emulator_context_log("QEMU started without context metadata")
        two = emulator_context_log() + emulator_context_log()
        with self.assertRaises(HostReportError):
            parse_emulator_context_log(two)
        with self.assertRaises(HostReportError):
            parse_emulator_context_log(
                GL_IDENTITY_SUCCESS_LINE + "\n"
                "[FF-GPU] main WGL context HDC adapter association: luid=GPU "
                "render_adapter_luid=unresolved"
            )

    def test_emulator_context_rejects_any_claimed_render_luid(self):
        context = parse_emulator_context_log(emulator_context_log())
        context["render_adapter_luid"] = "0x00000001:0x00000002"
        with self.assertRaises(HostReportError):
            build_host_report(self.dxgi, self.vulkan, wgl_report(), emulator_context=context)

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
                "emulator_log": root / "qemu.log",
            }
            inputs["dxgi"].write_text(
                json.dumps({
                    "schema_version": 1,
                    "adapters": [dxgi_adapter()],
                    "capture_metadata": capture_metadata_fixture(
                        captured_at_utc="2026-12-04T10:00:00.000Z"
                    ),
                }),
                encoding="utf-8",
            )
            inputs["vulkan"].write_text(
                json.dumps({
                    "schema_version": 1, "vulkan_available": True,
                    "devices": [vulkan_device()], "selection": None,
                    "capture_metadata": capture_metadata_fixture(
                        captured_at_utc="2026-12-04T10:00:01.000Z"
                    ),
                }),
                encoding="utf-8",
            )
            inputs["wgl"].write_text(json.dumps({
                **wgl_report(),
                "capture_metadata": capture_metadata_fixture(
                    captured_at_utc="2026-12-04T10:00:02.000Z"
                ),
            }), encoding="utf-8")
            inputs["display_topology"].write_text(
                json.dumps({
                    **display_topology_report(),
                    "capture_metadata": capture_metadata_fixture(
                        captured_at_utc="2026-12-04T10:00:02.500Z"
                    ),
                }),
                encoding="utf-8",
            )
            inputs["emulator_log"].write_text(
                emulator_context_log(), encoding="utf-8"
            )
            output = root / "reports" / "host.json"
            process = subprocess.run(
                [
                    sys.executable, str(SCRIPT_DIR / "assemble_host_report.py"),
                    "--dxgi", str(inputs["dxgi"]),
                    "--vulkan", str(inputs["vulkan"]),
                    "--wgl", str(inputs["wgl"]),
                    "--display-topology", str(inputs["display_topology"]),
                    "--emulator-log", str(inputs["emulator_log"]),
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
                {"dxgi", "vulkan", "wgl", "display_topology", "emulator_log"},
            )
            self.assertEqual(report["summary"]["active_display_path_count"], 1)
            for source in report["input_reports"].values():
                self.assertEqual(len(source["sha256"]), 64)
            self.assertEqual(report["summary"]["exact_luid_match_count"], 1)
            self.assertEqual(
                report["summary"]["emulator_context_hdc_active_source_path_count"], 1
            )
            self.assertTrue(report["probe_capture_consistency"]["emulator_log_included_in_session_check"])
            self.assertEqual(
                report["probe_capture_consistency"]["status"],
                "consistent_capture_session",
            )
            self.assertEqual(
                report["probe_capture_consistency"]["capture_time_span_ms"],
                3000,
            )


if __name__ == "__main__":
    unittest.main()

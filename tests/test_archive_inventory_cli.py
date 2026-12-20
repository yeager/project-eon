"""Keep the opt-in archive manifest a verified, read-only preservation tool."""

from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "src" / "main.cpp").read_text(encoding="utf-8")
LAUNCHER = (ROOT / "src" / "launcher.cpp").read_text(encoding="utf-8")


class ArchiveInventoryCliTests(unittest.TestCase):
    def test_inventory_requires_inspection_and_is_documented(self) -> None:
        self.assertIn('argument == "--inventory"', LAUNCHER)
        self.assertIn("--inventory requires --inspect", LAUNCHER)
        self.assertIn("[--inventory]", LAUNCHER)

    def test_inventory_rehashes_before_bounded_leaf_report(self) -> None:
        start = MAIN.index("void report_verified_release_inventory")
        body = MAIN[start:MAIN.index("SDL_FRect aspect_viewport", start)]
        self.assertIn("inventory_verified_release(release)", body)
        self.assertIn("hash-addressed leaf asset", body)
        self.assertIn("read in place only", body)
        self.assertIn("asset.sha256", body)
        self.assertIn("asset.path", body)

    def test_json_inspection_includes_only_hash_bound_function_map_facts(self) -> None:
        self.assertIn('argument == "--inspect-json"', LAUNCHER)
        self.assertIn("--inspect-json reports release-level diagnostics only", LAUNCHER)
        start = MAIN.index("void report_inspection_json")
        body = MAIN[start:MAIN.index("SDL_FRect aspect_viewport", start)]
        self.assertIn(r'\"project-eon.inspect/v1\"', body)
        self.assertIn(r'\"function_map\"', body)
        self.assertIn("document.direct_media_set_sha256", MAIN)
        self.assertIn("verify_release_archive(*direct_source)", MAIN)
        self.assertIn("source changed before inspection", MAIN)
        self.assertIn(r'\"source_span_sha256\"', body)
        self.assertIn(r'\"coverage\"', body)
        self.assertIn(r'\"source_kind\"', body)
        self.assertIn(r'\"scanned_candidates\"', body)
        self.assertIn(r'\"unique_releases\"', body)
        self.assertIn(r'\"unique_unbound_direct_media\"', body)
        self.assertIn(r'\"size_rejected_candidates\"', body)
        self.assertIn(r'\"direct_media_size_matches\"', body)
        self.assertIn(r'\"verified_unbound_direct_media_occurrences\"', body)
        self.assertIn(r'\"hash_rejected_candidates\"', body)
        self.assertIn(r'\"unreadable_candidates\"', body)
        self.assertIn(r'\"symlink_rejected_entries\"', body)
        self.assertIn("runtime_diagnostics_for_release(release)", body)
        self.assertIn("diagnostics.coverage", body)
        self.assertIn("boundary.cpu", body)
        self.assertIn("boundary.documentation_anchor", body)
        self.assertIn("function.address_space", body)
        self.assertIn("function.documentation_anchor", body)
        self.assertIn("diagnostics.functions", body)
        self.assertNotIn("release.path", body)
        self.assertNotIn("scan_snapshot.path", body)

    def test_static_control_flow_sidecar_is_json_only_and_hash_bound(self) -> None:
        self.assertIn('argument == "--static-control-flow-sidecar"', LAUNCHER)
        self.assertIn("must be an absolute external path", LAUNCHER)
        self.assertIn("requires --inspect-json", LAUNCHER)
        self.assertIn("static_control_flow_sidecar", MAIN)
        self.assertIn(r'\"static_control_flow\"', MAIN)
        self.assertIn(r'\"release_bindings\"', MAIN)
        self.assertIn(r'\"function_map_direct_range_bindings\"', MAIN)
        self.assertIn("function_map_sidecar_coverage", MAIN)
        self.assertIn("Static control-flow sidecar must remain outside the repository and /tmp", MAIN)
        self.assertIn("path_is_system_temporary", MAIN)
        self.assertNotIn('canonical("/tmp"', MAIN)
        self.assertIn("document not bound to a reverified inspected release", MAIN)
        self.assertNotIn("report_static_control_flow_sidecar", MAIN)

    def test_f10_static_control_flow_readout_never_opens_a_sidecar(self) -> None:
        start = MAIN.index("auto modern_runtime_diagnostic_rows")
        body = MAIN[start:MAIN.index("void draw_recovery_function_map_popup", start)]
        self.assertIn('\"STATIC CONTROL FLOW\"', body)
        self.assertIn("static_control_flow_diagnostics_summary", body)
        self.assertIn("eon::diagnostic_text_pages(value)", body)
        self.assertIn('\"UNAVAILABLE (CLI INSPECTION ONLY)\"', MAIN)
        self.assertNotIn("read_static_control_flow_sidecar", body)
        self.assertNotIn("bind_static_control_flow_sidecar", body)

    def test_trace_json_is_diagnostics_only_and_omits_local_paths(self) -> None:
        self.assertIn('argument == "--reference-trace-json"', LAUNCHER)
        self.assertIn("--reference-trace-json requires --reference-trace", LAUNCHER)
        start = MAIN.index("void report_reference_trace_json")
        body = MAIN[start:MAIN.index("SDL_FRect aspect_viewport", start)]
        self.assertIn(r'\"project-eon.reference-trace/v1\"', body)
        self.assertIn(r'\"recovery_boundaries\"', body)
        self.assertIn(r'\"artifacts\"', body)
        self.assertIn(r'\"runtime_policy\"', body)
        self.assertIn("reference_trace_runtime_policy_label", body)
        self.assertNotIn("trace.manifest_path", body)
        self.assertNotIn("trace.events_path", body)
        self.assertNotIn("artifact.path", body)


if __name__ == "__main__":
    unittest.main()

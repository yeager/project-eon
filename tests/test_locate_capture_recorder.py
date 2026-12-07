"""Contracts for the read-only reviewed-recorder locator."""
from __future__ import annotations

import hashlib
import importlib.util
import json
import os
from pathlib import Path, PureWindowsPath
import stat
import unittest
from unittest import mock

from eon_test_paths import temporary_directory


ROOT = Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("locate_capture_recorder", ROOT / "tools" / "locate_capture_recorder.py")
assert SPEC and SPEC.loader
TOOL = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(TOOL)


class LocateCaptureRecorderTests(unittest.TestCase):
    def test_root_rejects_repository_temp_and_symlink_routes(self) -> None:
        with self.assertRaisesRegex(TOOL.LocatorError, "repository"):
            TOOL.require_root(ROOT)
        with self.assertRaisesRegex(TOOL.LocatorError, "/tmp"):
            TOOL.require_root(Path("/tmp"))
        with temporary_directory() as temporary:
            root = Path(temporary)
            link = root / "link"
            link.symlink_to(root)
            with self.assertRaisesRegex(TOOL.LocatorError, "non-symlink"):
                TOOL.require_root(link)

    def test_locator_hashes_only_regular_executable_candidates(self) -> None:
        with temporary_directory() as temporary:
            root = Path(temporary)
            recorder = root / ("reviewed-recorder.exe" if os.name == "nt" else "reviewed-recorder")
            recorder.write_bytes(b"recorder bytes")
            recorder.chmod(0o700)
            ignored = root / "ignored"
            ignored.write_bytes(b"recorder bytes")
            original = TOOL.reviewed_hashes
            try:
                TOOL.reviewed_hashes = lambda kind, protocol: {"fixture": hashlib.sha256(recorder.read_bytes()).hexdigest()}
                self.assertEqual(TOOL.locate("millennium-dos", [root], None, 2), [{
                    "protocol": "fixture", "sha256": hashlib.sha256(recorder.read_bytes()).hexdigest(),
                    "bytes": len(recorder.read_bytes()), "path": str(recorder)}])
            finally:
                TOOL.reviewed_hashes = original

    def test_diagnostics_retain_only_aggregate_candidate_counts(self) -> None:
        with temporary_directory() as temporary:
            root = Path(temporary)
            candidate = root / ("candidate.exe" if os.name == "nt" else "candidate")
            candidate.write_bytes(b"unreviewed recorder candidate")
            candidate.chmod(0o700)
            empty = root / ("empty.exe" if os.name == "nt" else "empty")
            empty.write_bytes(b"")
            empty.chmod(0o700)
            original = TOOL.reviewed_hashes
            try:
                TOOL.reviewed_hashes = lambda kind, protocol: {"fixture": "0" * 64}
                matches, diagnostics = TOOL.locate_with_diagnostics(
                    "millennium-dos", [root], None, 3)
            finally:
                TOOL.reviewed_hashes = original
            self.assertEqual(matches, [])
            self.assertEqual(diagnostics, {
                "roots": 1,
                "executable_candidates": 2,
                "size_rejected_candidates": 1,
                "hashes_checked": 1,
                "reviewed_matches": 0,
            })
            self.assertNotIn(str(candidate), repr(diagnostics))
            self.assertNotIn(hashlib.sha256(candidate.read_bytes()).hexdigest(), repr(diagnostics))

    def test_windows_executable_candidates_follow_pathext_not_posix_mode_bits(self) -> None:
        info = os.stat(__file__)
        non_executable_mode = os.stat_result((stat.S_IFREG | 0o600, *info[1:]))
        with mock.patch.object(TOOL.os, "name", "nt"), \
                mock.patch.dict(TOOL.os.environ, {"PATHEXT": ".COM;.EXE"}):
            self.assertTrue(TOOL.is_executable_candidate(PureWindowsPath("reviewed-recorder.EXE"),
                                                         non_executable_mode))
            self.assertFalse(TOOL.is_executable_candidate(PureWindowsPath("reviewed-recorder"),
                                                          non_executable_mode))

    def test_json_schema_is_stable(self) -> None:
        self.assertEqual(json.loads('{"schema":"project-eon.recorder-locator/v1"}')["schema"],
                         "project-eon.recorder-locator/v1")

    def test_deuteros_locator_uses_the_complete_reviewed_build_registry(self) -> None:
        runner = TOOL.load_runner("run_deuteros_amiga_capture")
        self.assertEqual(TOOL.reviewed_hashes("deuteros-amiga", None), runner.reviewed_recorder_hashes())
        self.assertEqual(runner.reviewed_recorder_hashes()["reviewed-fs-uae"],
                         "0e0bfb1fe73a6f37dc38992b39e34e355564adc516106c399c8be86fb38232ec")

    def test_experimental_dosbox_hash_is_opt_in_and_never_joins_release_pins(self) -> None:
        runner = TOOL.load_runner("run_millennium_dos_capture")
        protocol = "millennium-dos-en-driver-load-return-v1"
        candidate = "65da00a037f7127a8b8830c7e233a8b9b9fd02c5f4e4c3de63b2f320871cdc97"
        self.assertNotIn(candidate, TOOL.reviewed_hashes("millennium-dos", None).values())
        hashes = TOOL.reviewed_hashes("millennium-dos", protocol, include_experimental=True)
        self.assertIn(candidate, hashes.values())
        self.assertNotIn(protocol, runner.RECORDER_PROTOCOLS)
        with self.assertRaisesRegex(TOOL.LocatorError, "finite set"):
            TOOL.reviewed_hashes("millennium-dos", protocol)
        with self.assertRaisesRegex(TOOL.LocatorError, "only for Millennium DOS"):
            TOOL.reviewed_hashes("deuteros-amiga", None, include_experimental=True)

    def test_experimental_host_input_candidate_is_distinctly_opt_in(self) -> None:
        protocol = "millennium-titles-dos-service-returns-v1"
        candidate = "a64c3b7046e989a5b3f54b6fccc658a9068de56ce244de87c26246f65ca73fc5"
        self.assertNotIn(candidate, TOOL.reviewed_hashes("millennium-dos", None).values())
        hashes = TOOL.reviewed_hashes("millennium-dos", protocol, include_experimental=True)
        self.assertEqual(set(hashes.values()), {candidate})

    def test_video_function_zero_candidate_is_experimental_only(self) -> None:
        runner = TOOL.load_runner("run_millennium_dos_capture")
        protocol = "millennium-dos-video-function-zero-v1"
        candidate = "4fbabdb3739365ec5b3d386a053fd68cf38ba11e2b11ff764e4b5667a293174a"
        self.assertNotIn(candidate, TOOL.reviewed_hashes("millennium-dos", None).values())
        hashes = TOOL.reviewed_hashes("millennium-dos", protocol, include_experimental=True)
        self.assertEqual(set(hashes.values()), {candidate})
        self.assertNotIn(protocol, runner.RECORDER_PROTOCOLS)


if __name__ == "__main__":
    unittest.main()

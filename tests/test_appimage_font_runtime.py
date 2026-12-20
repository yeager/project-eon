"""Portable tests for AppImage font-library staging and closure checks."""

import importlib.util
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location(
    "font_runtime", ROOT / "packaging/appimage/stage-font-runtime.py")
runtime = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runtime)


class FontRuntimeTest(unittest.TestCase):
    def setUp(self):
        scratch = Path(os.environ.get("EON_TEST_TMPDIR")
                       or Path.home() / ".cache/project-eon-tools/test-scratch")
        scratch.mkdir(parents=True, exist_ok=True)
        self.tmp = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(self.tmp.cleanup)
        root = Path(self.tmp.name)
        self.prefix = root / "usr"
        self.lib = self.prefix / "lib/test-arch/project-eon"
        self.lib.mkdir(parents=True)
        (self.prefix / "bin").mkdir()
        (self.prefix / "bin/project-eon").write_text("executable")
        for name in runtime.SDL_LIBRARIES:
            (self.lib / name).write_text("SDL")
        self.source = root / "libharfbuzz.so.0"
        self.source.write_text("original")
        self.png = root / "libpng16.so.16"
        self.png.write_text("png")
        self.commands = []

    def dependencies(self, binary):
        sdl = {name: self.lib / name for name in runtime.SDL_LIBRARIES}
        if binary.name == "libSDL3_ttf.so.0":
            return {**sdl, "libharfbuzz.so.0": self.source,
                    "libc.so.6": Path("/lib/libc.so.6")}
        if binary.name == "libSDL3_image.so.0":
            return {**sdl, "libpng16.so.16": self.png}
        return {**sdl, "libharfbuzz.so.0": self.lib / "libharfbuzz.so.0",
                "libpng16.so.16": self.lib / "libpng16.so.16"}

    def test_stages_non_host_closure_and_checks_resolution(self):
        with patch.object(runtime, "loader_dependencies", side_effect=self.dependencies), \
             patch.object(runtime.subprocess, "run", side_effect=lambda *a, **k: self.commands.append(a)):
            runtime.stage(self.prefix)
        self.assertEqual((self.lib / self.source.name).read_text(), "original")
        self.assertEqual(self.source.read_text(), "original")
        self.assertEqual((self.lib / self.png.name).read_text(), "png")
        self.assertFalse((self.lib / "libc.so.6").exists())
        self.assertEqual(self.commands[0][0][:3], ["patchelf", "--set-rpath", "$ORIGIN"])

    def test_existing_target_rejected(self):
        (self.lib / self.source.name).write_text("existing")
        with patch.object(runtime, "loader_dependencies", side_effect=self.dependencies):
            with self.assertRaisesRegex(RuntimeError, "overwrite"):
                runtime.stage(self.prefix)
        self.assertEqual((self.lib / self.source.name).read_text(), "existing")

    def test_loader_resolving_host_copy_is_rejected(self):
        def dependencies(binary):
            result = self.dependencies(binary)
            if binary.name == "project-eon":
                result[self.source.name] = self.source
            return result
        with patch.object(runtime, "loader_dependencies", side_effect=dependencies), \
             patch.object(runtime.subprocess, "run"):
            with self.assertRaisesRegex(RuntimeError, "did not resolve"):
                runtime.stage(self.prefix)

    def test_unresolved_loader_output_rejected(self):
        result = subprocess.CompletedProcess([], 0, "libfoo.so.1 => not found\n", "")
        with patch.object(runtime.subprocess, "run", return_value=result):
            with self.assertRaisesRegex(RuntimeError, "Unresolved"):
                runtime.loader_dependencies(Path("binary"))

    def test_conflicting_closure_rejected(self):
        def dependencies(binary):
            return {**self.dependencies(binary),
                    "libshared.so.1": self.png if "image" in binary.name else self.source}
        with patch.object(runtime, "loader_dependencies", side_effect=dependencies):
            with self.assertRaisesRegex(RuntimeError, "Conflicting"):
                runtime.stage(self.prefix)

    def test_dynamic_png_loading_is_rejected(self):
        def dependencies(binary):
            result = self.dependencies(binary)
            if binary.name == "libSDL3_image.so.0":
                del result[self.png.name]
            return result
        with patch.object(runtime, "loader_dependencies", side_effect=dependencies):
            with self.assertRaisesRegex(RuntimeError, "must link libpng"):
                runtime.stage(self.prefix)

    def test_verify_requires_image_dependency(self):
        def dependencies(binary):
            result = self.dependencies(binary)
            if binary.name == "project-eon":
                result[self.png.name] = self.png
            return result
        with patch.object(runtime, "loader_dependencies", side_effect=dependencies), \
             patch.object(runtime.subprocess, "run"):
            with self.assertRaisesRegex(RuntimeError, "libpng16"):
                runtime.stage(self.prefix)


if __name__ == "__main__":
    unittest.main()

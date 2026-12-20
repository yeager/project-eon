"""Portable tests of the macOS install helper's dependency traversal."""

import importlib.util
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch


ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location(
    "install_runtime", ROOT / "packaging/macos/install-runtime.py")
runtime = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runtime)


class RuntimeInstallTest(unittest.TestCase):
    def setUp(self):
        # Keep test scratch outside the checkout and system temporary directory.
        scratch = Path(os.environ.get("EON_TEST_TMPDIR")
                       or Path.home() / ".cache/project-eon-tools/test-scratch")
        scratch.mkdir(parents=True, exist_ok=True)
        self.tmp = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(self.tmp.cleanup)
        root = Path(self.tmp.name)
        self.bin = root / "stage/bin/project-eon"
        self.dest = root / "stage/lib/project-eon"
        self.source = root / "source"
        self.bin.parent.mkdir(parents=True)
        self.source.mkdir()
        for path in (self.bin, self.source / "libSDL.dylib", self.source / "libfont.dylib"):
            path.write_text("fixture")
        self.dependencies = {
            "project-eon": ["@rpath/libSDL.dylib", "/usr/lib/libSystem.B.dylib"],
            "libSDL.dylib": ["@loader_path/libfont.dylib"],
            "libfont.dylib": [],
        }
        self.commands = []

    def output(self, command, flag, path):
        path = Path(path)
        if flag == "-D":
            return f"{path}:\n" + (f"{path.name}\n" if path.suffix == ".dylib" else "")
        if flag == "-l":
            return ""
        if flag == "-L":
            refs = self.dependencies[path.name]
            return f"{path}:\n" + "".join(
                f"\t{ref} (compatibility version 1.0.0, current version 1.0.0)\n"
                for ref in refs)
        raise AssertionError((command, flag, path))

    def run_command(self, *args):
        self.commands.append(args)
        if args[:2] == ("install_name_tool", "-change"):
            _, _, old, new, path = args
            name = Path(path).name
            self.dependencies[name] = [new if ref == old else ref
                                       for ref in self.dependencies[name]]

    def install(self):
        with patch.object(sys, "argv", ["install-runtime.py", str(self.bin),
                                        str(self.dest), str(self.source)]), \
             patch.object(runtime, "output", side_effect=self.output), \
             patch.object(runtime, "run", side_effect=self.run_command):
            runtime.main()

    def symlink(self, link, target, directory=False):
        try:
            link.symlink_to(target, target_is_directory=directory)
        except OSError as error:
            self.skipTest(f"Symbolic links unavailable: {error}")

    def test_closure_and_repeat(self):
        self.install()
        self.assertTrue((self.dest / "libSDL.dylib").is_file())
        self.assertTrue((self.dest / "libfont.dylib").is_file())
        self.assertIn("@loader_path/" + os.path.relpath(self.dest / "libSDL.dylib", self.bin.parent),
                      self.dependencies["project-eon"])
        self.assertIn("@loader_path/libfont.dylib", self.dependencies["libSDL.dylib"])
        self.install()
        self.assertEqual((self.source / "libSDL.dylib").read_text(), "fixture")

    def test_target_symlink_rejected(self):
        self.dest.mkdir(parents=True)
        outside = self.source / "outside"
        outside.write_text("unchanged")
        self.symlink(self.dest / "libSDL.dylib", outside)
        with self.assertRaises(RuntimeError):
            self.install()
        self.assertEqual(outside.read_text(), "unchanged")

    def test_destination_symlink_rejected(self):
        self.dest.parent.mkdir(parents=True)
        self.symlink(self.dest, self.source, directory=True)
        with self.assertRaises(RuntimeError):
            self.install()

    def test_conflicting_basenames_rejected(self):
        other = self.source / "other"
        other.mkdir()
        (other / "libfont.dylib").write_text("different")
        self.dependencies["project-eon"].append(str(other / "libfont.dylib"))
        with self.assertRaisesRegex(RuntimeError, "Conflicting dylib names"):
            self.install()


if __name__ == "__main__":
    unittest.main()

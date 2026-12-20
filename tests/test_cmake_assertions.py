"""Check that every assert-based test target keeps assertions in Release."""

from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]


class CMakeAssertionTests(unittest.TestCase):
    def test_assert_based_targets_undefine_ndebug_for_msvc_and_other_compilers(self):
        cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        targets = re.findall(r"add_executable\((eon-[\w-]+)\s+([^)]*)\)", cmake)
        checked = []
        for target, sources in targets:
            files = re.findall(r"tests/[\w.-]+\.cpp", sources)
            if not any(re.search(r"(?<![\w_])assert\s*\(", (ROOT / file).read_text(encoding="utf-8"))
                       for file in files):
                continue
            checked.append(target)
            with self.subTest(target=target):
                options = re.findall(
                    r"target_compile_options\(" + re.escape(target) + r" PRIVATE ([/-]UNDEBUG)\)", cmake)
                self.assertEqual(set(options), {"/UNDEBUG", "-UNDEBUG"})
        self.assertIn("eon-native-tests", checked)
        self.assertIn("eon-native-runtime-memory-tests", checked)
        self.assertIn("eon-game-text-localization-tests", checked)

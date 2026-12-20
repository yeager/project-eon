import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class NativeExecutionBoundaryTests(unittest.TestCase):
    def test_runtime_does_not_invoke_68000_interpreter(self):
        # The bounded interpreter is an offline reference used by its tests.
        # Native game paths must use the source-bound C++ translations.
        calls = []
        for path in (ROOT / "src").rglob("*"):
            if path.suffix not in {".cpp", ".hpp"}:
                continue
            for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
                if re.search(r"\bm68k::execute\s*\(", line):
                    calls.append(f"{path.relative_to(ROOT)}:{number}")
        self.assertEqual(calls, [])

    def test_interpreter_is_not_linked_into_application(self):
        cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        application = cmake.split("add_executable(project-eon", 1)[1].split(
            "get_target_property(EON_RUNTIME_SOURCES", 1
        )[0]
        self.assertNotIn("src/data/m68k_executor.cpp", application)


if __name__ == "__main__":
    unittest.main()

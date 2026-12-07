import io
from pathlib import Path
import unittest
import zipfile

from eon_test_paths import temporary_directory

from eon.inventory import classify, inventory


class InventoryTests(unittest.TestCase):
    def test_signature_classification(self):
        self.assertEqual(classify("GAME.EXE", b"MZ" + bytes(20)), "dos-mz-executable")
        self.assertEqual(classify("GAME.EXE", b"\x0e\x1f\xe9"), "dos-flat-executable")
        self.assertEqual(classify("disk.adf", b"DOS\0" + bytes(901_116)), "amiga-adf")
        self.assertEqual(classify("disk.adf", b"DEU\0" + bytes(901_116)), "amiga-adf")
        self.assertEqual(classify("disk.adf", b"MSCF" + bytes(901_116)), "unknown")
        self.assertEqual(classify("disk.st", bytes(10)), "atari-st-disk")

    def test_nested_archive(self):
        with temporary_directory() as directory:
            root = Path(directory)
            nested = io.BytesIO()
            with zipfile.ZipFile(nested, "w") as inner:
                inner.writestr("DISK.ADF", b"DOS\0" + bytes(901_116))
            with zipfile.ZipFile(root / "game.zip", "w") as outer:
                outer.writestr("disk.zip", nested.getvalue())
            result = inventory(root)
            self.assertEqual(result["counts"], {"amiga-adf": 1})


if __name__ == "__main__":
    unittest.main()

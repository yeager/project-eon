import os
import importlib.util
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit_millennium_post_gx_sprite import audit_prefix
from compare_millennium_pcrecomp_index import verified_image


class PostGxSpriteAuditTest(unittest.TestCase):
    def test_truncated_image_rejected(self):
        with self.assertRaises(ValueError):
            audit_prefix(bytes(10))

    @unittest.skipUnless(os.environ.get("EON_MILLENNIUM_DOS_ARCHIVE"),
                         "requires user-supplied DOS archive")
    @unittest.skipUnless(importlib.util.find_spec("capstone"), "requires Capstone")
    def test_admitted_windows(self):
        image = verified_image(Path(os.environ["EON_MILLENNIUM_DOS_ARCHIVE"]))
        windows = audit_prefix(image)["windows"]
        self.assertEqual(windows[0]["sha256"],
                         "e2d8ff36039b4870aada1b62bd3a0818fa23c9855e2442fe10b5f818ef93f889")
        self.assertEqual(windows[1]["sha256"],
                         "e162129c88300983e818fd816e1591dd06abb76c932011ee327315aaf771964a")


if __name__ == "__main__":
    unittest.main()

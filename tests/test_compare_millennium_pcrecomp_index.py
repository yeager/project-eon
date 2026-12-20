import io
from pathlib import Path
import sys
import unittest
from unittest.mock import Mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import compare_millennium_pcrecomp_index as comparison


class IndexComparisonAdmissionTest(unittest.TestCase):
    def test_rejects_unrecognised_archive_before_opening_zip(self):
        archive = Mock()
        archive.open.return_value = io.BytesIO(b"invalid archive")
        with self.assertRaisesRegex(ValueError, "archive identity"):
            comparison.verified_image(archive)

    def test_rejects_truncated_prefix(self):
        with self.assertRaisesRegex(ValueError, "truncated"):
            comparison.index_prefix(b"")

    def test_rejects_repository_as_cache(self):
        with self.assertRaisesRegex(ValueError, "outside repository"):
            comparison.external_cache(comparison.ROOT, Path.home() / "media.zip")


if __name__ == "__main__":
    unittest.main()

"""Guard the external, reproducible FS-UAE recorder candidate build."""

from hashlib import sha256
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
PATCH = ROOT / "tools" / "recorder_patches" / "fsuae-v29-custom-chip-write.patch"
SCRIPT = (ROOT / "tools" / "build_fsuae_v29_recorder.sh").read_text(encoding="utf-8")
WORKFLOW = (ROOT / ".github" / "workflows" / "build-deuteros-recorder.yml").read_text(
    encoding="utf-8")


class FsuaeRecorderBuildTests(unittest.TestCase):
    def test_patch_matches_independently_reviewed_source_identity(self) -> None:
        self.assertEqual(
            sha256(PATCH.read_bytes()).hexdigest(),
            "b2e1290ea092d7578b60e0615b0dc97281ea1964a959f2b22df0397d33163bba",
        )

    def test_build_script_pins_source_and_patch_and_stays_outside_repository(self) -> None:
        self.assertIn("4ae7ddaec50b567ed80d71ffbff067cb58e945a3", SCRIPT)
        self.assertIn("b2e1290ea092d7578b60e0615b0dc97281ea1964a959f2b22df0397d33163bba", SCRIPT)
        self.assertIn("git -C \"$source_root\" apply --check", SCRIPT)
        self.assertIn("--disable-jit --without-libmpeg2 --disable-cdtv", SCRIPT)
        self.assertIn("Build output must remain outside the repository", SCRIPT)
        self.assertIn("Build output must use an absolute cache path outside /tmp", SCRIPT)

    def test_workflow_is_manual_read_only_and_uploads_candidate_only(self) -> None:
        self.assertIn("workflow_dispatch:", WORKFLOW)
        self.assertIn("permissions:\n  contents: read", WORKFLOW)
        self.assertIn("actions/checkout@d23441a48e516b6c34aea4fa41551a30e30af803", WORKFLOW)
        self.assertIn("actions/upload-artifact@043fb46d1a93c77aae656e7c1c64a875d1fc6a0a", WORKFLOW)
        self.assertIn("retention-days: 3", WORKFLOW)
        self.assertIn("fs-uae-v29-candidate", WORKFLOW)
        self.assertNotIn("release.yml", WORKFLOW)


if __name__ == "__main__":
    unittest.main()

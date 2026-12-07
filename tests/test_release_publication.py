"""Publication fails closed before creating a release when prerequisites fail."""
import importlib.util
import os
from pathlib import Path
import re
import unittest
from unittest.mock import patch

SPEC = importlib.util.spec_from_file_location(
    "publish_release", Path(__file__).resolve().parents[1] / "packaging/publish-release.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)
WORKFLOW = (Path(__file__).resolve().parents[1] / ".github/workflows/build.yml").read_text(
    encoding="utf-8"
)


class ReleasePublicationTests(unittest.TestCase):
    def test_next_release_version_is_consistent_across_package_metadata(self):
        root = Path(__file__).resolve().parents[1]
        release_version = "0.1.10"
        for path in (
                root / "CMakeLists.txt",
                root / "packaging/debian/changelog.Debian",
                root / "packaging/windows/project-eon.iss",
                root / ".github/workflows/build.yml",
                root / ".github/workflows/release.yml",
                root / "docs/RELEASING.md"):
            with self.subTest(path=path.name):
                self.assertIn(release_version, path.read_text(encoding="utf-8"))

    def test_required_release_jobs_match_workflow_display_names(self):
        workflow_names = re.findall(r"^    name: (.+)$", WORKFLOW, re.MULTILINE)
        expected = set()
        for name in workflow_names:
            if name != "macOS app (${{ matrix.arch }})":
                expected.add(name)
                continue
            matrix = re.search(
                r"(?ms)^  package-macos:.*?^      matrix:\n(.*?)(?=^    steps:)",
                WORKFLOW,
            )
            self.assertIsNotNone(matrix)
            architectures = re.findall(r"^          - arch: (.+)$", matrix.group(1), re.MULTILINE)
            expected.update(f"macOS app ({architecture})" for architecture in architectures)
        self.assertEqual(MODULE.JOBS, expected)

    def setUp(self):
        self.environment = patch.dict(os.environ, {
            "GITHUB_EVENT_NAME": "workflow_dispatch",
            "GITHUB_REPOSITORY": "yeager/project-eon",
            "RELEASE_VERSION": "0.1.0", "RELEASE_BUILD_RUN": "123",
        }, clear=True)
        self.environment.start()
        self.addCleanup(self.environment.stop)
        self.build = {
            "head_repository": {"full_name": "yeager/project-eon"},
            "head_branch": "main", "path": ".github/workflows/build.yml",
            "event": "workflow_dispatch", "status": "completed",
            "conclusion": "success", "head_sha": "a" * 40,
        }

    def test_nonmanual_event_cannot_publish(self):
        os.environ["GITHUB_EVENT_NAME"] = "push"
        with patch.object(MODULE, "api") as api, self.assertRaisesRegex(RuntimeError, "manual"):
            MODULE.main()
        api.assert_not_called()

    def test_version_cannot_inject_shell_or_arguments(self):
        os.environ["RELEASE_VERSION"] = "0.1.0; echo unsafe"
        with patch.object(MODULE, "api") as api, self.assertRaisesRegex(RuntimeError, "version"):
            MODULE.main()
        api.assert_not_called()

    def test_foreign_build_cannot_publish(self):
        self.build["head_repository"]["full_name"] = "other/repo"
        with patch.object(MODULE, "api", return_value=self.build), \
                self.assertRaisesRegex(RuntimeError, "repository"):
            MODULE.main()

    def test_failed_build_cannot_publish(self):
        self.build["conclusion"] = "failure"
        with patch.object(MODULE, "api", return_value=self.build), \
                self.assertRaisesRegex(RuntimeError, "did not succeed"):
            MODULE.main()

    def test_missing_job_cannot_publish(self):
        with patch.object(MODULE, "api", side_effect=[self.build, {"jobs": []}]), \
                self.assertRaisesRegex(RuntimeError, "Every required"):
            MODULE.main()

    def test_repository_artifact_policy_job_is_required_for_release(self):
        self.assertIn("Repository artifact policy", MODULE.JOBS)
        jobs = {"jobs": [{"name": name, "conclusion": "success"}
                         for name in MODULE.JOBS
                         if name != "Repository artifact policy"]}
        with patch.object(MODULE, "api", side_effect=[self.build, jobs]), \
                self.assertRaisesRegex(RuntimeError, "Every required"):
            MODULE.main()

    def test_missing_packages_cannot_publish(self):
        jobs = {"jobs": [{"name": name, "conclusion": "success"} for name in MODULE.JOBS]}
        with patch.object(MODULE, "api", side_effect=[self.build, jobs, {"artifacts": []}]), \
                self.assertRaisesRegex(RuntimeError, "Complete"):
            MODULE.main()

    def test_gitleaks_report_is_not_a_release_package(self):
        packages = [{"name": name, "expired": False} for name in MODULE.ARTIFACTS]
        MODULE.check_artifacts(packages)
        MODULE.check_artifacts(packages + [{"name": "gitleaks-results.sarif", "expired": False}])
        with self.assertRaises(RuntimeError):
            MODULE.check_artifacts(packages + [{"name": "unexpected", "expired": False}])
        with self.assertRaises(RuntimeError):
            MODULE.check_artifacts(packages + [packages[0]])
        packages[0]["expired"] = True
        with self.assertRaises(RuntimeError):
            MODULE.check_artifacts(packages)

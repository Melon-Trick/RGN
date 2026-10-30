"""Headless guard storage lifecycle; no navigation campaign or native build."""

import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile, ZIP_STORED

STUDIO = Path(__file__).resolve().parents[2] / "modules/rgn-studio"
sys.path.insert(0, str(STUDIO))
sys.path.insert(0, str(STUDIO / "tests"))
from campaign.evidence import archive_reports
import headless_contracts
import retained_attempt
from retained_attempt import RetainedAttempt


def stored_archive(source, destination):
    """Independent synchronous ZIP adapter for the shared owner contract fixture."""
    with ZipFile(destination, "x", compression=ZIP_STORED) as target:
        for path in source.rglob("*"):
            if path.is_file():
                target.write(path, path.relative_to(source).as_posix())
    with ZipFile(destination) as target:
        for path in source.rglob("*"):
            if path.is_file():
                assert target.read(path.relative_to(source).as_posix()) == path.read_bytes()


class HeadlessRetentionTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        original = tempfile.mkdtemp
        creation = patch.object(retained_attempt.tempfile, "mkdtemp",
                                side_effect=lambda **kwargs: original(dir=self.root, **kwargs))
        self.creation = creation.start()
        self.addCleanup(creation.stop)
        self.output = self.root / "selected output with spaces"

    def test_repeated_invocations_bound_both_archive_adapters(self):
        for index, archive in enumerate((archive_reports, stored_archive)):
            output = self.output / str(index)
            for attempt in range(3):
                with RetainedAttempt(output, archive) as work:
                    (work / "scene.json").write_bytes(bytes([attempt]) * 2048)
                self.assertFalse(work.exists())
                retained = output / "retained-contracts"
                self.assertEqual({p.name for p in retained.iterdir()}, {"owner.txt", "latest.zip"})
                with ZipFile(retained / "latest.zip") as result:
                    self.assertEqual(result.read("scene.json"), bytes([attempt]) * 2048)
                    self.assertTrue(json.loads(result.read("attempt.json"))["passed"])

    def test_ordinary_failure_is_archived_before_scratch_retirement(self):
        with self.assertRaisesRegex(AssertionError, "original refusal"):
            with RetainedAttempt(self.output, archive_reports) as work:
                (work / "native.log").write_bytes(b"partial original evidence")
                raise AssertionError("original refusal")
        self.assertFalse(work.exists())
        with ZipFile(self.output / "retained-contracts/latest.zip") as result:
            self.assertEqual(result.read("native.log"), b"partial original evidence")
            self.assertEqual(json.loads(result.read("attempt.json"))["error_type"], "AssertionError")

    def test_timeout_pins_original_and_refuses_new_scratch(self):
        with self.assertRaises(subprocess.TimeoutExpired):
            with RetainedAttempt(self.output, archive_reports) as work:
                (work / "partial.json").write_bytes(b"original")
                raise subprocess.TimeoutExpired("child", 60)
        self.assertEqual((work / "partial.json").read_bytes(), b"original")
        self.creation.reset_mock()
        with self.assertRaises(FileExistsError):
            with RetainedAttempt(self.output, archive_reports):
                self.fail("Interrupted claim admitted a retry")
        self.creation.assert_not_called()

    def test_archival_failure_keeps_previous_archive_and_blocks_retries(self):
        with RetainedAttempt(self.output, archive_reports) as old:
            (old / "kept").write_bytes(b"validated")
        latest = self.output / "retained-contracts/latest.zip"
        before = latest.read_bytes()
        with self.assertRaisesRegex(OSError, "disk full"):
            with RetainedAttempt(self.output, lambda *_: (_ for _ in ()).throw(OSError("disk full"))) as work:
                (work / "failure.log").write_bytes(b"failed attempt")
        self.assertEqual(latest.read_bytes(), before)
        self.assertTrue((work / "failure.log").is_file())
        with self.assertRaises(FileExistsError):
            with RetainedAttempt(self.output, archive_reports):
                self.fail("Pinned output reused")

    def test_retirement_failure_preserves_verified_archive_and_claim(self):
        with patch.object(retained_attempt.shutil, "rmtree", side_effect=PermissionError("in use")):
            with self.assertRaises(PermissionError):
                with RetainedAttempt(self.output, archive_reports) as work:
                    (work / "evidence").write_bytes(b"original")
        with ZipFile(self.output / "retained-contracts/latest.zip") as result:
            self.assertEqual(result.read("evidence"), b"original")
        self.assertTrue(work.exists())
        self.assertTrue((self.output / "retained-contracts/active").is_dir())

    def test_concurrent_claim_and_real_child_process_refused(self):
        with RetainedAttempt(self.output, archive_reports) as work:
            with self.assertRaises(FileExistsError):
                with RetainedAttempt(self.output, archive_reports):
                    self.fail("Concurrent owner")
            child = """import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
from retained_attempt import RetainedAttempt
try:
    with RetainedAttempt(Path(sys.argv[2]), lambda *_: None):
        raise AssertionError('Competing process admitted')
except FileExistsError:
    print('claim_refused')
"""
            result = subprocess.run([sys.executable, "-c", child, str(STUDIO / "tests"), str(self.output)],
                                    capture_output=True, check=False, timeout=30)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(b"claim_refused", result.stdout)
            self.assertTrue(work.is_dir())

    def test_legacy_output_and_foreign_sibling_preserved(self):
        self.output.mkdir(parents=True)
        legacy = self.output / "contracts-legacy"
        legacy.mkdir()
        (legacy / "old.json").write_bytes(b"historical failure")
        (self.output / "summary.json").write_bytes(b"historical summary")
        with RetainedAttempt(self.output, archive_reports):
            pass
        self.assertEqual((legacy / "old.json").read_bytes(), b"historical failure")
        self.assertEqual((self.output / "summary.json").read_bytes(), b"historical summary")

    def test_unowned_container_and_foreign_owned_member_refused(self):
        target = self.output / "retained-contracts"
        target.mkdir(parents=True)
        (target / "user.txt").write_bytes(b"untouched")
        with self.assertRaises(ValueError):
            with RetainedAttempt(self.output, archive_reports):
                self.fail("Unowned output")
        self.assertEqual((target / "user.txt").read_bytes(), b"untouched")
        (target / "owner.txt").write_text(RetainedAttempt.IDENTITY, encoding="utf-8")
        with self.assertRaises(ValueError):
            with RetainedAttempt(self.output, archive_reports):
                self.fail("Foreign member")
        self.assertEqual((target / "user.txt").read_bytes(), b"untouched")

    def test_alias_refused_before_cleanup(self):
        if sys.platform == "win32":
            # Actual Windows junction is exercised by the integration driver.
            with patch.object(Path, "is_junction", return_value=True):
                with self.assertRaises(ValueError):
                    with RetainedAttempt(self.output, archive_reports):
                        self.fail("Junction followed")
        else:
            foreign = self.root / "foreign"
            foreign.mkdir()
            self.output.symlink_to(foreign, target_is_directory=True)
            with self.assertRaises(ValueError):
                with RetainedAttempt(self.output, archive_reports):
                    self.fail("Link followed")
            self.assertEqual(list(foreign.iterdir()), [])

    def test_guard_consumer_failure_keeps_cases_and_native_log(self):
        result = subprocess.CompletedProcess([], 7, stdout=b"native stdout", stderr=b"native stderr")
        with patch.object(headless_contracts.sys, "argv", ["guard", "native-runner", str(self.output)]), \
                patch.object(headless_contracts.subprocess, "run", return_value=result):
            with self.assertRaisesRegex(AssertionError, "arrival: 7"):
                headless_contracts.main()
        with ZipFile(self.output / "retained-contracts/latest.zip") as archive:
            self.assertEqual(archive.read("arrival.log"), b"native stdoutnative stderr")
            self.assertEqual(json.loads(archive.read("cases.json"))[0]["exit_code"], 7)
            self.assertEqual(json.loads(archive.read("attempt.json"))["passed"], False)


if __name__ == "__main__":
    unittest.main()

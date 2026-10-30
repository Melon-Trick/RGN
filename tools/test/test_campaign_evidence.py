"""Campaign archives preserve failed evidence without accumulating raw copies."""

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile

STUDIO = Path(__file__).resolve().parents[2] / "modules/rgn-studio"
sys.path.insert(0, str(STUDIO))
sys.path.insert(0, str(STUDIO / "tests"))

from campaign.evidence import archive_reports
import campaign_contracts


class CampaignEvidenceTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.source = self.root / "reports"
        self.source.mkdir()
        (self.source / "summary.json").write_bytes(b'{"passed":false}')
        (self.source / "scenes").mkdir()
        (self.source / "scenes/world.json").write_bytes(b'{"terrain":[]}' * 10000)
        self.target = self.root / "campaign.zip"

    def test_failure_and_nested_scene_survive_byte_for_byte(self):
        result = archive_reports(self.source, self.target)
        self.assertEqual(result["files"], 2)
        self.assertLess(result["archive_bytes"], result["source_bytes"])
        with ZipFile(self.target) as archive:
            for path in self.source.rglob("*.json"):
                self.assertEqual(archive.read(path.relative_to(self.source).as_posix()),
                                 path.read_bytes())
        self.assertFalse(self.target.with_suffix(".zip.partial").exists())

    def test_existing_archive_is_never_overwritten(self):
        self.target.write_bytes(b"previous evidence")
        with self.assertRaises(FileExistsError):
            archive_reports(self.source, self.target)
        self.assertEqual(self.target.read_bytes(), b"previous evidence")

    def test_archive_inside_source_is_rejected(self):
        with self.assertRaises(ValueError):
            archive_reports(self.source, self.source / "recursive.zip")

    def test_changed_source_is_not_published_or_removed(self):
        import campaign.evidence as evidence
        digest = evidence._digest
        count = 0

        def changed(stream):
            nonlocal count
            count += 1
            return "changed" if count == 3 else digest(stream)

        with patch.object(evidence, "_digest", side_effect=changed):
            with self.assertRaises(ValueError):
                archive_reports(self.source, self.target)
        self.assertFalse(self.target.exists())
        self.assertTrue((self.source / "summary.json").exists())

    def run_campaign(self, failure=None, archive_failure=False):
        output = self.root / "completed"

        def run(command, **_):
            reports = Path(command[-1])
            reports.mkdir()
            (reports / "failure.json").write_bytes(b'{"passed":false}')
            if failure:
                raise failure
            return subprocess.CompletedProcess(command, 1)

        with patch.object(campaign_contracts.sys, "argv", ["test", "native-runner", str(output)]), \
                patch.object(campaign_contracts.tempfile, "gettempdir", return_value=str(self.root)), \
                patch.object(campaign_contracts.subprocess, "run", side_effect=run):
            if archive_failure:
                with patch.object(campaign_contracts, "archive_reports", side_effect=OSError("disk full")):
                    campaign_contracts.main()
            else:
                return campaign_contracts.main()

    def test_failed_campaign_retains_archive_and_removes_temporary_reports(self):
        self.assertEqual(self.run_campaign(), 1)
        self.assertFalse(list(self.root.glob("rgn-campaign-*")))
        with ZipFile(next((self.root / "completed").glob("*.zip"))) as archive:
            self.assertEqual(archive.read("failure.json"), b'{"passed":false}')

    def test_timeout_preserves_partial_native_evidence(self):
        with self.assertRaises(subprocess.TimeoutExpired):
            self.run_campaign(subprocess.TimeoutExpired("native", 280))
        self.assertTrue(list((self.root / "completed").glob("*.zip")))
        self.assertFalse(list(self.root.glob("rgn-campaign-*")))

    def test_archival_failure_keeps_original_reports(self):
        with self.assertRaises(OSError):
            self.run_campaign(archive_failure=True)
        self.assertTrue(list(self.root.glob("rgn-campaign-*/reports/failure.json")))


if __name__ == "__main__":
    unittest.main()

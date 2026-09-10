"""Check the detector's sensitivity and explicitly reported blind spots."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import audit_method_duplication as audit


class MethodDuplicationTest(unittest.TestCase):
    def test_comments_identifiers_and_distinct_operators(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "sample.cpp").write_text("""
                int first(int x) { /* comment */ return x + 1; }
                int copied(int x) { return x + 1; }
                int renamed(int y) { return y + 2; }
                int different(int x) { return x - 1; }
            """, encoding="utf-8")
            with patch.object(audit, "ROOT", root):
                report = audit.analyze(["sample.cpp"])
            self.assertEqual(report["summary"]["methods"], 4)
            self.assertEqual(report["summary"]["files_with_parse_errors"], 0)
            self.assertEqual(len(report["exact"]), 1)
            self.assertEqual(len(report["exact"][0]["occurrences"]), 2)
            self.assertEqual(len(report["normalized"]), 1)
            self.assertEqual(len(report["normalized"][0]["occurrences"]), 3)

    def test_short_overloads_are_candidates_and_errors_are_visible(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "sample.java").write_text("""
                class Sample {
                    Sample() {}
                    int identity(int x) { return x; }
                    long identity(long x) { return x; }
                }
            """, encoding="utf-8")
            (root / "broken.cpp").write_text("int broken() { return ???; }", encoding="utf-8")
            with patch.object(audit, "ROOT", root):
                report = audit.analyze(["sample.java", "broken.cpp"])
            self.assertEqual(report["summary"]["methods"], 4)
            self.assertEqual(report["summary"]["files_with_parse_errors"], 1)
            self.assertEqual(report["exact"][0]["size"], "short")
            self.assertEqual(len(report["exact"][0]["occurrences"]), 2)
            self.assertEqual(report["parse_errors"][0]["file"], "broken.cpp")


if __name__ == "__main__":
    unittest.main()

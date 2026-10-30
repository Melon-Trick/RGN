"""Review identity across source relocation, plus the existing direct gate contracts."""

import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

LINT = Path(__file__).resolve().parents[1] / "lint"
sys.path.insert(0, str(LINT))
import check_duplication_review as review

SPEC = importlib.util.spec_from_file_location("lint_duplication_cases", LINT / "test_duplication_review.py")
EXISTING = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(EXISTING)


class RelocatedReviewIdentity(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.old = self.root / "bindings/java/src/Example.java"
        self.new = self.root / "modules/rgn-java/src/Example.java"
        self.old.parent.mkdir(parents=True)
        self.old.write_text("int first() { return 1; }\nint second() { return 1; }\n", encoding="utf-8")
        root = patch.object(review, "ROOT", self.root)
        root.start()
        self.addCleanup(root.stop)

    def candidate(self, path, lines=(1, 2)):
        return review.candidate("tree-sitter/exact", "production", "java", "short",
                                [dict(file=path, line=line, end_line=line) for line in lines])

    def relocate(self):
        original = self.candidate(self.old.relative_to(self.root).as_posix())
        self.new.parent.mkdir(parents=True)
        self.old.rename(self.new)
        return original

    def test_relocation_preserves_id_with_current_physical_diagnostics(self):
        original = self.relocate()
        path = self.new.relative_to(self.root).as_posix()
        actual = self.candidate(path)
        self.assertEqual(actual["id"], original["id"])
        self.assertTrue(all(item["file"] == path for item in actual["occurrences"]))
        self.assertEqual(review.relative(str(self.new)), path)
        self.assertEqual(review.relative(str(self.new).replace("/", "\\")), path)
        self.assertFalse(self.old.exists())

    def test_relocated_changes_and_occurrence_changes_still_invalidate_review(self):
        original = self.relocate()
        path = self.new.relative_to(self.root).as_posix()
        decision = {"decisions": {"typed": "Separate typed adapters preserve the independently reviewed contracts."},
                    "candidates": [{"id": original["id"], "decision": "typed"}]}
        review.verify_reviews([self.candidate(path)], decision)
        self.new.write_text(self.new.read_text().replace("return 1", "return 2"), encoding="utf-8")
        with self.assertRaisesRegex(ValueError, "unreviewed"):
            review.verify_reviews([self.candidate(path)], decision)
        self.new.write_text("int first() { return 1; }\nint second() { return 1; }\n", encoding="utf-8")
        for lines in ((1,), (1, 2, 2)):
            with self.subTest(lines=lines), self.assertRaisesRegex(ValueError, "unreviewed|obsolete"):
                review.verify_reviews([self.candidate(path, lines)], decision)

    def test_identity_alias_never_redirects_reads_or_the_source_manifest(self):
        original = self.candidate(self.old.relative_to(self.root).as_posix())
        path = self.new.relative_to(self.root).as_posix()
        with self.assertRaises(FileNotFoundError):
            self.candidate(path)
        self.relocate()
        with patch.object(review, "source_files", return_value=[path]):
            with self.assertRaisesRegex(ValueError, "manifest differs"):
                review.verify_sources([{"file": "bindings/java/src/Example.java", "sha256": "old"}])
        self.assertNotEqual(review.identity_path("modules/rgn-java-other/src/Example.java"),
                            "bindings/java/src/Example.java")
        self.assertTrue(original["id"])

    def test_native_products_keep_authenticated_identity_and_current_diagnostics(self):
        for previous, current, scope in (("native", "modules/rgn-engine", "production"),
                                         ("tools/editor", "modules/rgn-studio", "support")):
            with self.subTest(owner=current):
                old = self.root / previous / "src/Example.cpp"
                new = self.root / current / "src/Example.cpp"
                old.parent.mkdir(parents=True)
                old.write_text("int first() { return 1; }\n", encoding="utf-8")
                def candidate(path):
                    return review.candidate("tree-sitter/exact", scope, "cpp", "short",
                                            [dict(file=path.relative_to(self.root).as_posix(), line=1, end_line=1)])
                original = candidate(old)
                new.parent.mkdir(parents=True)
                old.rename(new)
                moved = candidate(new)
                self.assertEqual(original["id"], moved["id"])
                self.assertEqual(moved["occurrences"][0]["file"], current + "/src/Example.cpp")
                new.write_text("int first() { return 2; }\n", encoding="utf-8")
                self.assertNotEqual(candidate(new)["id"], original["id"])


def load_tests(loader, tests, pattern):
    tests.addTests(loader.loadTestsFromModule(EXISTING))
    return tests


if __name__ == "__main__":
    unittest.main()

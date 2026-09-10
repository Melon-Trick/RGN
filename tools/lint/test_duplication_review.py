"""Exercise review invalidation and the independent compiler coverage failure path."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import check_duplication_review as review


class ReviewTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        (self.root / 'native').mkdir()
        self.source = self.root / 'native/a.cpp'
        self.source.write_text('int first() { return 1; }\nint second() { return 1; }\n')
        self.patch = patch.object(review, 'ROOT', self.root)
        self.patch.start()
        self.addCleanup(self.patch.stop)

    def candidate(self, lines=(1, 2)):
        return review.candidate('tree-sitter/exact', 'production', 'cpp', 'short',
                                [dict(file='native/a.cpp', line=n, end_line=n) for n in lines])

    def decision(self, candidate):
        return dict(decisions={'typed': 'Distinct typed public adapters keep their signatures and ownership.'},
                    candidates=[dict(id=candidate['id'], decision='typed')])

    def test_added_occurrence_requires_review(self):
        original = self.candidate()
        self.source.write_text(self.source.read_text() + 'int third() { return 1; }\n')
        with self.assertRaisesRegex(ValueError, 'unreviewed'):
            review.verify_reviews([self.candidate((1, 2, 3))], self.decision(original))

    def test_modified_implementation_requires_review(self):
        original = self.candidate()
        self.source.write_text(self.source.read_text().replace('return 1', 'return 2'))
        with self.assertRaisesRegex(ValueError, 'unreviewed'):
            review.verify_reviews([self.candidate()], self.decision(original))

    def test_removed_candidate_requires_cleanup(self):
        with self.assertRaisesRegex(ValueError, 'obsolete'):
            review.verify_reviews([], self.decision(self.candidate()))

    def test_line_shift_preserves_review_but_not_source_inventory(self):
        original = self.candidate()
        inventory = [dict(file='native/a.cpp', sha256=review.sha(self.source.read_bytes()))]
        self.source.write_text('\n' + self.source.read_text())
        review.verify_reviews([self.candidate((2, 3))], self.decision(original))
        with patch.object(review, 'source_files', return_value=['native/a.cpp']):
            with self.assertRaisesRegex(ValueError, 'stale audit'):
                review.verify_sources(inventory)

    def test_new_file_and_missing_rationale_fail(self):
        with patch.object(review, 'source_files', return_value=['native/a.cpp']):
            with self.assertRaisesRegex(ValueError, 'manifest differs'):
                review.verify_sources([])
        candidate = self.candidate()
        decision = self.decision(candidate)
        decision['decisions']['typed'] = ''
        with self.assertRaisesRegex(ValueError, 'rationale'):
            review.verify_reviews([candidate], decision)


if __name__ == '__main__':
    unittest.main()

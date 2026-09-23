"""Keep the comparator sensitive to the sample-replacement bug it guards against."""

import copy
import unittest

from compare_congestion_corpus import ENDPOINTS, compare


class CongestionComparisonTest(unittest.TestCase):
    def setUp(self):
        row = dict.fromkeys(ENDPOINTS, "1.25")
        row.update(status="4", cost="0", query_ms="1")
        self.before = {("world.csv", 0): row, ("world.csv", 1): dict(row, status="0", cost="20")}
        self.after = {key: dict(value, status="0", cost="19") for key, value in self.before.items()}

    def test_recovery(self):
        self.assertEqual(compare(self.before, self.after, 2, 1)["recovered"], 1)

    def test_replaced_sample_is_not_a_recovery(self):
        changed = self.after.pop(("world.csv", 0))
        self.after[("world.csv", 2)] = changed
        with self.assertRaises(ValueError):
            compare(self.before, self.after, 2, 1)

    def test_changed_endpoints_failures_and_cost_regressions(self):
        for field, value in (("start_x", "2"), ("status", "4"), ("cost", "21"), ("cost", "nan")):
            with self.subTest(field=field, value=value):
                changed = copy.deepcopy(self.after)
                changed[("world.csv", 1)][field] = value
                with self.assertRaises(ValueError):
                    compare(self.before, changed, 2, 1)


if __name__ == "__main__":
    unittest.main()

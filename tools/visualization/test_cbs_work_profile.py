"""Native charge ownership survives the contact-band package extraction."""
import unittest

from render_cbs_work_profile import label, shares


class ContactBandOwnership(unittest.TestCase):
    def test_shared_package_and_historical_sites(self):
        for filename in ("cursor.h", "fixed_probe.h", "following_probe.h", "positive_scan.h"):
            for separator in ("/", "\\"):
                source = ("C:/RGN/native/internal/rgn/planning/coordination/contact_bands/" + filename).replace("/", separator)
                row = {"profile": {"charges": 5, "sites": [
                    {"file": source, "charges": 3},
                    {"file": "reservation_contact_band.h", "charges": 1},
                    {"file": "unrelated/following_probe.h", "charges": 1},
                ]}}
                self.assertEqual(tuple(shares(row)), (80., 0., 0., 0., 20.))

    def test_current_cbs_packages(self):
        packages = (("difference_bounds/affected_edge_closure.h", 1),
                    ("relative_bands/exact_contiguous.h", 1),
                    ("relative_conflicts/boolean_storage.h", 2),
                    ("coupling_bounds/first_positive_disjoint_groups.h", 3),
                    ("pair_matching/physical_pair_work.h", 3),
                    ("pairs/pair_estimate_slots.h", 3),
                    ("domains/relative.h", 3), ("search/kernel.h", 3),
                    ("conflict_selection/configured.h", 3))
        for package, category in packages:
            for separator in ("/", "\\"):
                with self.subTest(package=package, separator=separator):
                    source = ("C:/RGN/native/internal/rgn/motion/control/cbs/" + package).replace("/", separator)
                    expected = [0.] * 5
                    expected[category] = 100.
                    self.assertEqual(shares({"profile": {"charges": 7, "sites": [
                        {"file": source, "charges": 7}]}}), expected)

    def test_unrelated_names_stay_unclassified(self):
        for source in ("boolean_storage.h", "other/difference_bounds/affected_edge_closure.h",
                       "other/coupling_bounds/first_positive_disjoint_groups.h"):
            self.assertEqual(shares({"profile": {"charges": 3, "sites": [
                {"file": source, "charges": 3}]}}), [0., 0., 0., 0., 100.])

    def test_incomplete_ledger_is_refused(self):
        for total in (0, 2):
            with self.assertRaises(ValueError):
                shares({"profile": {"charges": total, "sites": [
                    {"file": "other.h", "charges": 1}]}})

    def test_preview_label(self):
        self.assertEqual(label({"name": "catalog-24-volume-True-order-bounded_arrival"}),
                         "24 retour\nordre borné")


if __name__ == "__main__":
    unittest.main()

"""Native charge ownership survives the contact-band package extraction."""
import unittest

from render_cbs_work_profile import shares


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


if __name__ == "__main__":
    unittest.main()

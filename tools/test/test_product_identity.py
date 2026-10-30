"""The identity guard protects product consumers without rewriting evidence."""

import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "product_identity", Path(__file__).resolve().parents[1] / "lint/check_product_identity.py"
)
identity = importlib.util.module_from_spec(spec)
spec.loader.exec_module(identity)


class ProductIdentityTests(unittest.TestCase):
    def test_rejects_retired_public_identities(self):
        for spelling in ("BeyondTheStars", "beyondthestar", "beyond_the_stars", "BTS_API", "BtsVec3", "bts_editor"):
            with self.subTest(spelling=spelling):
                self.assertTrue(identity.violations("native/api.h", spelling))

    def test_rejects_retired_package_paths(self):
        self.assertTrue(identity.violations("java/fr/vriege/beyondthestar/Api.java", "package fr.vriege.rgn;"))

    def test_accepts_rgn_and_unrelated_words(self):
        self.assertFalse(identity.violations("modules/rgn-engine/include/rgn/api.h", "RGN_API RgnVec3 rgn_editor beyond limits debts"))

    def test_preserves_external_evidence(self):
        for path in ("test/integrations/foxglove/api.java", "test/fixtures/recast/report.json", "test/benchmarks/reports/old/report.txt", "modules/rgn-studio/vendor/api.h"):
            self.assertFalse(identity.violations(path, "BTS_API BeyondTheStars"))

    def test_archive_exception_is_exact_and_read_only(self):
        path = "modules/rgn-engine/tests/math_svo_tests.cpp"
        self.assertFalse(identity.violations(path, 'legacyVolume.replace(0, 8, "BTSVOL01");'))
        self.assertTrue(identity.violations(path, 'writer.write("BTSVOL01");'))
        self.assertTrue(identity.violations("native/new.cpp", 'legacyVolume.replace(0, 8, "BTSVOL01");'))


if __name__ == "__main__":
    unittest.main()

"""Reject regressions of the private CBS/reservation consumer boundaries."""

import importlib.util
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location(
    "motion_packages", Path(__file__).resolve().parents[1] / "lint/check_motion_control_packages.py")
guard = importlib.util.module_from_spec(spec)
spec.loader.exec_module(guard)


class MotionPackagesTest(unittest.TestCase):
    def setUp(self):
        self.storage = tempfile.TemporaryDirectory()
        self.addCleanup(self.storage.cleanup)
        self.native = Path(self.storage.name)
        self.write("cbs/search/contract.h")
        self.assertEqual([], guard.audit(self.native)[0])

    def write(self, name, source="#pragma once\n"):
        path = self.native / "internal" / guard.PREFIX / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(source, encoding="utf-8")

    def rejects(self, message):
        self.assertTrue(any(message in item for item in guard.audit(self.native)[0]))

    def test_flat_feature(self):
        self.write("reservation_candidate_view.h")
        self.rejects("owning subpackage")

    def test_shared_controller_intent_is_a_kernel_value(self):
        self.write("controller_intent.h")
        self.assertEqual([], guard.audit(self.native)[0])

    def test_reservation_imports_cbs(self):
        self.write("reservation/candidate.h", "#include <rgn/motion/control/cbs/search/contract.h>\n")
        self.rejects("shared reservations")

    def test_cbs_imports_consumer(self):
        self.write("formation/moving/work.h")
        self.write("cbs/domain.h", "#include <rgn/motion/control/formation/moving/work.h>\n")
        self.rejects("consumer implementation")

    def test_domain_imports_kernel_transitively(self):
        self.write("cbs/search/kernel.h")
        self.write("cbs/intermediate.h", "#include <rgn/motion/control/cbs/search/kernel.h>\n")
        self.write("cbs/domains/options.h", "#include <rgn/motion/control/cbs/intermediate.h>\n")
        self.rejects("imports search implementation")

    def test_composition_imports_strategy(self):
        self.write("cbs/search/exact_search.h")
        self.write("cbs/domain_composition.h",
                   "#include <rgn/motion/control/cbs/search/exact_search.h>\n")
        self.rejects("imports search implementation")

    def test_include_cycle(self):
        self.write("cbs/a.h", "#include <rgn/motion/control/cbs/b.h>\n")
        self.write("cbs/b.h", "#include <rgn/motion/control/cbs/a.h>\n")
        self.rejects("private include cycle")
    def test_domain_imports_bounded(self):
        self.write("cbs/search/bounded_search.h")
        self.write("cbs/domains/options.h", "#include <rgn/motion/control/cbs/search/bounded_search.h>\n")
        self.rejects("imports search implementation")


if __name__ == "__main__":
    failures, _ = guard.audit()
    if failures:
        raise SystemExit("\n".join(failures))
    unittest.main()

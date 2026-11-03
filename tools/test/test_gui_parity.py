"""Wall-clock timings may differ; assignments, schedules and simulated time may not."""

import copy
import importlib.util
from pathlib import Path
import unittest

SPEC = importlib.util.spec_from_file_location(
    "gui_parity", Path(__file__).resolve().parents[2] / "modules/rgn-studio/tests/gui_parity.py"
)
PARITY = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(PARITY)


class FormationReportParityTests(unittest.TestCase):
    def test_reservation_wall_time_does_not_hide_schedule_differences(self):
        original = {"agents": [], "reservations": {
            "recovery_ms": 6.0913, "recovery_seconds": 3.0,
            "recovery_attempts": 1, "algorithm": "cbs",
            "trajectories": [{"agent": 1, "seconds": [0.0, 2.0]}],
        }}
        other = copy.deepcopy(original)
        other["reservations"]["recovery_ms"] = 5.4933
        self.assertEqual(PARITY.behavior(original), PARITY.behavior(other))
        self.assertEqual(original["reservations"]["recovery_ms"], 6.0913)
        for key, value in (("recovery_seconds", 4.0), ("recovery_attempts", 2),
                           ("algorithm", "priority"),
                           ("trajectories", [{"agent": 1, "seconds": [0.0, 3.0]}])):
            changed = copy.deepcopy(other)
            changed["reservations"][key] = value
            self.assertNotEqual(PARITY.behavior(original), PARITY.behavior(changed))

    def test_only_wall_clock_calculation_is_excluded(self):
        original = {"agents": [], "formation": {
            "calculation_ms": 2.0, "total_cost_seconds": 4.0,
            "assignments": [{"agent": 1, "slot": 2}], "evaluations": 35,
        }}
        other = copy.deepcopy(original)
        other["formation"]["calculation_ms"] = 3.0
        self.assertEqual(PARITY.behavior(original), PARITY.behavior(other))
        self.assertEqual(original["formation"]["calculation_ms"], 2.0)
        for key, value in (("total_cost_seconds", 5.0), ("evaluations", 36),
                           ("assignments", [{"agent": 1, "slot": 3}])):
            changed = copy.deepcopy(other)
            changed["formation"][key] = value
            self.assertNotEqual(PARITY.behavior(original), PARITY.behavior(changed))


if __name__ == "__main__":
    unittest.main()

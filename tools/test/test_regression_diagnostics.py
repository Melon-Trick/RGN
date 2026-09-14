"""Internal timer failures cannot hide behind a stable whole-process measurement."""

import copy
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from calibrate_native_regression import calibrate
from regression.policy import load_policy
from regression.telemetry import ProcessResourceReport
from test_regression_timing import ScriptedReport


class DiagnosticTests(unittest.TestCase):
    def run_calibration(self, value=100, **options):
        policy = load_policy(Path(__file__).parent / "regression/profiles/native-core.json")
        report = ScriptedReport()
        entry = {"timing": {"passed": True, "verdict": "passed"},
                 "samples": {role: [{"phase_ms": str(value)} for _ in range(8)]
                             for role in ("reference", "candidate", "reference_control")},
                 "warmups": [{role: {"phase_ms": "100"} for role in ("reference", "candidate")}]}
        if "mutate" in options:
            options.pop("mutate")(entry)
        args = SimpleNamespace(build=Path("."), cmake="cmake", jobs=2,
                               **{"benchmark": "one", "metric_ms": "phase_ms", "ceiling_ms": 320, **options})
        with patch("calibrate_native_regression.cache", return_value={"CMAKE_HOME_DIRECTORY": "."}), \
                patch("calibrate_native_regression.manifest", return_value={"one": ["one"], "two": ["two"]}), \
                patch("calibrate_native_regression.digest", return_value="hash"), \
                patch("calibrate_native_regression.measure_benchmark", return_value=copy.deepcopy(entry)) as measure:
            calibrate(args, policy, report)
        return report.data, measure.call_count

    def test_internal_ceiling_blocks_even_when_process_times_pass(self):
        data, calls = self.run_calibration(value=321)
        self.assertFalse(data["passed"])
        self.assertEqual(calls, 1)
        self.assertEqual(data["timing_failures"][0]["metric"], "phase_ms")

    def test_warmup_spike_is_retained_and_blocks_without_retry(self):
        def spike(entry):
            entry["warmups"][0]["reference"]["phase_ms"] = "321"
        data, calls = self.run_calibration(mutate=spike)
        self.assertFalse(data["passed"])
        self.assertEqual(calls, 1)

    def test_selected_timer_is_required_finite_and_positive(self):
        for value in ("nan", "inf", "-1", "0", "missing"):
            def corrupt(entry):
                row = entry["samples"]["reference_control"][0]
                if value == "missing":
                    row.pop("phase_ms")
                else:
                    row["phase_ms"] = value
            with self.subTest(value=value), self.assertRaises((KeyError, ValueError)):
                self.run_calibration(mutate=corrupt)

    def test_unknown_selection_and_orphan_ceiling_are_rejected(self):
        for options in ({"benchmark": "missing"}, {"metric_ms": None},
                        {"ceiling_ms": float("nan")}, {"ceiling_ms": -1}, {"benchmark": None}):
            with self.subTest(options=options), self.assertRaises(ValueError):
                self.run_calibration(**options)

    def test_default_full_inventory_remains_available(self):
        data, calls = self.run_calibration(benchmark=None, metric_ms=None, ceiling_ms=None)
        self.assertTrue(data["passed"])
        self.assertEqual(calls, 2)

    def test_resource_collection_preserves_failed_process_and_exact_deltas(self):
        with tempfile.TemporaryDirectory() as directory:
            with patch("regression.telemetry.sys", SimpleNamespace(platform="linux")), \
                    patch("regression.telemetry.child_resources", side_effect=[{"user_cpu_ms": 5}, {"user_cpu_ms": 12}]):
                report = ProcessResourceReport(directory)
                with self.assertRaises(RuntimeError):
                    report.run("failure", [sys.executable, "-c", "raise SystemExit(3)"], 10)
            saved = json.loads(report.path.read_text())
            self.assertFalse(saved["passed"])
            self.assertEqual(saved["stages"][0]["exit_code"], 3)
            self.assertEqual(saved["stages"][0]["process_resources"]["user_cpu_ms"], 7)


if __name__ == "__main__":
    unittest.main()

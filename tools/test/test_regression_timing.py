"""Timing controls must diagnose noise without excusing functional or timing faults."""

import gzip
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import patch

from calibrate_native_regression import calibrate
from regression.core import Report
from regression.policy import load_policy
from regression.timing import assess, measure_benchmark

TIMING = {"rounds": 8, "warmups": 1, "maximum_regression_percent": 10,
          "jitter_ms": 5, "reference_controls": True}
RULES = {"timing_pattern": "^duration_ms$", "resource_pattern": "^bytes$"}


class ScriptedReport:
    def __init__(self, durations=None, outputs=None):
        self.data = {"passed": False, "stages": []}
        self.durations = durations or {}
        self.outputs = outputs or {}

    def run(self, name, command, timeout):
        version = name.split("-", 3)[-1]
        self.data["stages"].append({"name": name, "command": command,
                                   "elapsed_ms": self.durations.get(version, 100)})
        return self.outputs.get(version, "result=42\nbytes=100\nduration_ms=1\n")

    def save(self):
        pass


class TimingTests(unittest.TestCase):
    def test_calibration_keeps_all_timing_failures_without_retry(self):
        policy = load_policy(Path(__file__).parent / "regression/profiles/native-core.json")
        report = ScriptedReport()
        entries = {"one": ["same-one"], "two": ["same-two"]}
        with patch("calibrate_native_regression.cache", return_value={"CMAKE_HOME_DIRECTORY": "."}), \
                patch("calibrate_native_regression.manifest", return_value=entries), \
                patch("calibrate_native_regression.digest", return_value="hash"), \
                patch("calibrate_native_regression.measure_benchmark", side_effect=[
                    {"timing": {"passed": False, "verdict": "inconclusive"}},
                    {"timing": {"passed": False, "verdict": "limit_exceeded"}}]) as measure:
            calibrate(SimpleNamespace(build=Path("."), cmake="cmake", jobs=2), policy, report)
        self.assertFalse(report.data["passed"])
        self.assertEqual(report.data["timing_failures"], [
            {"benchmark": "one", "verdict": "inconclusive"},
            {"benchmark": "two", "verdict": "limit_exceeded"}])
        self.assertEqual(measure.call_count, 2)
        for call in measure.call_args_list:
            self.assertEqual(call.args[1]["reference"], call.args[1]["candidate"])

    def test_stable_control_does_not_relax_candidate_limit(self):
        self.assertEqual(assess([100] * 8, [105] * 8, TIMING, [102] * 8)["verdict"], "passed")
        check = assess([100] * 8, [111] * 8, TIMING, [109] * 8)
        self.assertFalse(check["passed"])
        self.assertEqual(check["verdict"], "limit_exceeded")
        self.assertAlmostEqual(check["maximum_allowed_median_ms"], 110)

    def test_unstable_control_blocks_even_a_faster_candidate_in_both_directions(self):
        for control in (80, 120):
            for candidate in (90, 140):
                with self.subTest(control=control, candidate=candidate):
                    check = assess([100] * 8, [candidate] * 8, TIMING, [control] * 8)
                    self.assertFalse(check["passed"])
                    self.assertEqual(check["verdict"], "inconclusive")
                    self.assertFalse(check["reference_control"]["passed"])

    def test_controls_are_required_and_finite(self):
        for controls in (None, [], [100], [100, float("nan")], [0, 100], [100, float("inf")]):
            with self.subTest(controls=controls), self.assertRaises(ValueError):
                assess([100, 100], [100, 100], TIMING, controls)

    def test_fixed_schedule_raw_samples_and_legacy_policy(self):
        for controlled, expected_count in ((True, 26), (False, 18)):
            report = ScriptedReport()
            entry = measure_benchmark("sample", {"reference": ["old"], "candidate": ["new"]},
                                      {**TIMING, "reference_controls": controlled}, RULES, report, 1)
            stages = report.data["stages"]
            self.assertEqual(len(stages), expected_count)
            expected = ["reference", "candidate", "reference_control"] if controlled else ["reference", "candidate"]
            self.assertEqual([s["name"].split("-", 3)[-1] for s in stages[2:]],
                             [v for i in range(8) for v in (expected if i % 2 == 0 else expected[::-1])])
            for version in expected:
                self.assertEqual(len(entry["samples"][version]), 8)
                self.assertEqual(entry["elapsed_ms"][version], [100] * 8)
            self.assertEqual(entry["checked_metrics"], 2)
            self.assertTrue(entry["timing"]["passed"])
            for stage in stages:
                if stage["name"].endswith("reference_control"):
                    self.assertEqual(stage["command"], ["old"])

    def test_identical_commands_can_fail_without_retrying(self):
        report = ScriptedReport({"reference_control": 140})
        entry = measure_benchmark("sample", {"reference": ["same"], "candidate": ["same"]},
                                  TIMING, RULES, report, 1)
        self.assertEqual(entry["timing"]["verdict"], "inconclusive")
        self.assertEqual(len(report.data["stages"]), 26)

    def test_functional_and_resource_control_faults_cannot_be_excused_as_noise(self):
        for version, text in (("candidate", "result=43\nbytes=100\nduration_ms=1"),
                              ("reference_control", "result=42\nbytes=99\nduration_ms=1")):
            report = ScriptedReport({"reference_control": 140}, {version: text})
            with self.subTest(version=version), self.assertRaises(ValueError):
                measure_benchmark("sample", {"reference": ["old"], "candidate": ["new"]},
                                  TIMING, RULES, report, 1)
            self.assertFalse(report.data["passed"])
            self.assertNotIn("timing", report.data["benchmarks"]["sample"])

    def test_failed_process_and_invalid_cli_leave_failed_report(self):
        with tempfile.TemporaryDirectory() as directory:
            report = Report(directory)
            with self.assertRaises(RuntimeError):
                measure_benchmark("sample", {v: [sys.executable, "-c", "raise SystemExit(2)"]
                                              for v in ("reference", "candidate")}, TIMING, RULES, report, 10)
            self.assertFalse(json.loads(report.path.read_text())["passed"])
            cli = Path(__file__).with_name("calibrate_native_regression.py")
            result = subprocess.run([sys.executable, cli, "--build", directory, "--output", directory],
                                    capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
            saved = json.loads(report.path.read_text())
            self.assertFalse(saved["passed"])
            self.assertEqual(saved["purpose"], "timing-calibration")
            self.assertIn("error", saved)

    def test_reference_control_policy_is_boolean_and_legacy_profiles_remain_valid(self):
        policy = load_policy(Path(__file__).parent / "regression/profiles/native-core.json")
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "policy.json"
            for value in (0, 1, None, "true"):
                policy["timing"]["reference_controls"] = value
                path.write_text(json.dumps(policy), encoding="utf-8")
                with self.subTest(value=value), self.assertRaises(ValueError):
                    load_policy(path)
            del policy["timing"]["reference_controls"]
            path.write_text(json.dumps(policy), encoding="utf-8")
            self.assertNotIn("reference_controls", load_policy(path)["timing"])

    def test_archived_reg002_stays_failed_without_retrospective_noise_excuse(self):
        path = Path(__file__).resolve().parents[2] / "test/benchmarks/reports/morton-lut/initial-timing-failure.json.gz"
        with gzip.open(path, "rt", encoding="utf-8") as stream:
            report = json.load(stream)
        samples = report["benchmarks"]["world-state"]["elapsed_ms"]
        timing = {**TIMING, "reference_controls": False}
        result = assess(samples["reference"], samples["candidate"], timing)
        self.assertFalse(result["passed"])
        self.assertEqual(result["verdict"], "limit_exceeded")
        self.assertIsNone(result["reference_control"])


if __name__ == "__main__":
    unittest.main()

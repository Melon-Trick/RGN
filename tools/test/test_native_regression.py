"""Mutation tests for the guard, alongside its replay of the real native suites."""

import copy
from functools import partial
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from compare_ground_streaming import performance_checks, relative_timing_check
from check_benchmark_isolation import audit as audit_isolation
from regression.core import check_catalogs, check_junit, compare_metrics, parse_metrics, text_sha
from regression.policy import load_policy
from run_native_regression import DEFAULT_POLICY

POLICY = load_policy(DEFAULT_POLICY)
parse_metrics = partial(parse_metrics, rules=POLICY["metrics"])
compare_metrics = partial(compare_metrics, rules=POLICY["metrics"])
check_catalogs = partial(check_catalogs, required_patterns=POLICY["tests"]["required_patterns"])

ROOT = Path(__file__).resolve().parents[2]


class BenchmarkIsolationTests(unittest.TestCase):
    def test_lock_does_not_isolate_from_ordinary_tests(self):
        test = {"name": "rgn.benchmark-contract.fixture", "properties": [
            {"name": "RESOURCE_LOCK", "value": ["timing"]}]}
        result = audit_isolation({"tests": [test]})
        self.assertFalse(result["passed"])
        self.assertEqual(result["not_isolated"], [test["name"]])

    def test_serial_contracts_allow_parallel_functional_tests(self):
        benchmark = {"name": "custom-timing", "properties": [
            {"name": "LABELS", "value": ["benchmark"]}, {"name": "RUN_SERIAL", "value": True}]}
        result = audit_isolation({"tests": [benchmark, {"name": "functional"}]})
        self.assertTrue(result["passed"])
        self.assertEqual(result["benchmarks"], ["custom-timing"])

    def test_missing_benchmarks_are_not_an_isolation_pass(self):
        with self.assertRaisesRegex(ValueError, "No benchmark"):
            audit_isolation({"tests": [{"name": "functional"}]})


class BenchmarkContractTests(unittest.TestCase):
    def execute(self, baseline, output):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "metric_fixture.py"
            source.write_text('import os\nprint(os.environ["RGN_TEST_METRICS"], end="")\n')
            reviewed = root / "baseline.txt"
            reviewed.write_text(baseline, encoding="utf-8")
            return subprocess.run([os.environ.get("CMAKE", "cmake"),
                f"-DRGN_BENCHMARK_EXECUTABLE={sys.executable}",
                f"-DRGN_BENCHMARK_ARGUMENTS={source}",
                f"-DRGN_BENCHMARK_BASELINE={reviewed}", "-P",
                str(ROOT / "modules/rgn-engine/benchmarks/run_benchmark_contract.cmake")],
                env={**os.environ, "RGN_TEST_METRICS": output},
                capture_output=True, text=True, timeout=30)

    def test_real_cmake_accepts_valid_boundaries(self):
        result = self.execute("count==32\ntime_ms<=320\nminimum>=.5\nlegacy=old\n",
                              "count=32\ntime_ms=3.2e2\nminimum=0.5\nlegacy=new\n")
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_real_cmake_rejects_invalid_numeric_results(self):
        for value in ("nan", "NaN", "inf", "-inf", "1e9999", "word", ""):
            with self.subTest(value=value):
                result = self.execute("time_ms>=1\n", f"time_ms={value}\n")
                self.assertNotEqual(result.returncode, 0, result.stdout)

    def test_real_cmake_rejects_broken_function_and_slowdown(self):
        for baseline, output in (("count==32\n", "count=31\n"),
                                  ("time_ms<=320\n", "time_ms=321\n"),
                                  ("count>=2\n", "count=1\n")):
            with self.subTest(baseline=baseline):
                self.assertNotEqual(self.execute(baseline, output).returncode, 0)

    def test_real_cmake_rejects_schema_and_baseline_corruption(self):
        for baseline, output in (("", ""), ("count=1\n", "other=1\n"),
                                  ("count=1\n", "count=1\ncount=1\n"),
                                  ("count=1\ncount=1\n", "count=1\ncount=1\n"),
                                  ("count<1\n", "count=1\n"),
                                  ("count<=NaN\n", "count=1\n"),
                                  ("count<=1e9999\n", "count=1\n")):
            with self.subTest(baseline=baseline):
                self.assertNotEqual(self.execute(baseline, output).returncode, 0)


class ComparisonTests(unittest.TestCase):
    def test_resource_guard_preserves_large_integer_increments(self):
        for key in ("allocations", "allocated_bytes", "retained_bytes", "peak_bytes"):
            for limit in (2**53, 2**63, 2**64 - 2, 2**256):
                with self.subTest(key=key, limit=limit):
                    before = parse_metrics(f"{key}={limit}")
                    self.assertEqual(before[key], str(limit))
                    with self.assertRaisesRegex(ValueError, "Resource regression"):
                        compare_metrics(before, parse_metrics(f"{key}={limit + 1}"))
                    self.assertEqual(compare_metrics(before, parse_metrics(f"{key}={limit - 1}")), 1)
                    self.assertEqual(compare_metrics(before, before), 1)

    def test_resource_guard_compares_decimal_and_exponent_values_exactly(self):
        for limit, larger, smaller in (
            ("9007199254740992.5", "9007199254740992.6", "9007199254740992.4"),
            ("1e20", "1.00000000000000000001e20", "0.99999999999999999999e20"),
        ):
            with self.subTest(limit=limit):
                before = parse_metrics(f"retained_bytes={limit}")
                with self.assertRaisesRegex(ValueError, "Resource regression"):
                    compare_metrics(before, parse_metrics(f"retained_bytes={larger}"))
                self.assertEqual(compare_metrics(before, parse_metrics(f"retained_bytes={smaller}")), 1)
        self.assertEqual(compare_metrics(parse_metrics("retained_bytes=1e20"),
                                         parse_metrics("retained_bytes=100000000000000000000")), 1)

    def test_functional_digest_retains_full_width_text(self):
        value = 2**256
        before = parse_metrics(f"stdout_digest={value}")
        self.assertEqual(before["stdout_digest"], str(value))
        with self.assertRaisesRegex(ValueError, "Functional metric changed"):
            compare_metrics(before, parse_metrics(f"stdout_digest={value + 1}"))

    def test_reviewed_text_ignores_checkout_newlines_but_not_changed_limits(self):
        with tempfile.TemporaryDirectory() as directory:
            before, after = Path(directory) / "before", Path(directory) / "after"
            before.write_bytes(b"query_ms<=320\r\n")
            after.write_bytes(b"query_ms<=320\n")
            self.assertEqual(text_sha(before), text_sha(after))
            after.write_bytes(b"query_ms<=321\n")
            self.assertNotEqual(text_sha(before), text_sha(after))

    def test_historical_real_benchmark_outputs(self):
        historical = json.loads((ROOT / "test/benchmarks/reports/perf-001/benchmark-results.json")
                                .read_text(encoding="utf-8"))["results"]
        for name, values in historical.items():
            with self.subTest(benchmark=name):
                parsed = parse_metrics("\n".join(f"{key}={value}" for key, value in values.items()))
                self.assertGreater(compare_metrics(parsed, parsed), 0)

    def test_functional_mutation_and_resource_regression(self):
        before = parse_metrics("path_points=1140\nquery_checksum=38496\nallocated_bytes=400\nquery_total_ms=280")
        for key, value in (("path_points", "0"), ("query_checksum", "38495"),
                            ("allocated_bytes", "401")):
            with self.subTest(key=key):
                with self.assertRaises(ValueError):
                    compare_metrics(before, {**before, key: value})
        compare_metrics(before, {**before, "allocated_bytes": "200", "query_total_ms": "200"})
        for text in ("", "x=NaN", "x=inf", "x=1\nx=1", "x=garbage", "x=1xx", "query_ms=-1"):
            with self.assertRaises(ValueError):
                parse_metrics(text)

    def test_performance_gate_rejects_relative_and_absolute_slowdowns(self):
        historical = json.loads((ROOT / "test/benchmarks/reports/perf-001/comparison.json")
                                .read_text(encoding="utf-8"))
        baseline = ROOT / "test/benchmarks/baselines/native/ground-streaming.txt"
        self.assertTrue(performance_checks(historical["samples"], baseline, 10)["passed"])
        reverse = {"before": historical["samples"]["after"],
                   "after": historical["samples"]["before"]}
        self.assertFalse(performance_checks(reverse, baseline, 10)["passed"])
        self.assertFalse(relative_timing_check([100] * 8, [120] * 8, 10, 5)["passed"])
        self.assertTrue(relative_timing_check([1] * 8, [2] * 8, 10, 5)["passed"])
        for values in ([float("nan")] * 8, [float("inf")] * 8, [0] * 8, []):
            with self.assertRaises(ValueError):
                relative_timing_check([100] * 8, values, 10)

    def test_removed_disabled_and_missing_external_tests_fail(self):
        baseline = {"tests": [{"name": name} for name in (
            "rgn.ground-corpus.dungeon", "rgn.math-svo",
            "rgn.benchmark-contract.ground-streaming", "rgn.ground-obstacle-images")]}
        self.assertEqual(check_catalogs(baseline, baseline)["removed"], [])
        for index in range(3):
            removed = copy.deepcopy(baseline)
            removed["tests"].pop(index)
            with self.assertRaises(ValueError):
                check_catalogs(baseline, removed)
        disabled = copy.deepcopy(baseline)
        disabled["tests"][0]["properties"] = [{"name": "DISABLED", "value": True}]
        with self.assertRaises(ValueError):
            check_catalogs(baseline, disabled)

    def test_junit_cannot_hide_skips_or_no_tests(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "tests.xml"
            for content in ('<testsuite/>', '<testsuite><testcase><skipped/></testcase></testsuite>',
                            '<testsuite><testcase><failure/></testcase></testsuite>'):
                path.write_text(content)
                with self.assertRaises(ValueError):
                    check_junit(path)
            path.write_text('<testsuite><testcase name="real-test"/></testsuite>')
            self.assertEqual(check_junit(path), 1)
            with self.assertRaises(ValueError):
                check_junit(path, {"real-test", "silently-omitted-test"})
            path.write_text('<testsuite><testcase name="same"/><testcase name="same"/></testsuite>')
            with self.assertRaises(ValueError):
                check_junit(path)

    def test_failure_invalidates_old_success_report(self):
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            report = output / "regression.json"
            report.write_text('{"passed": true}')
            result = subprocess.run([sys.executable, str(ROOT / "tools/test/run_native_regression.py"),
                "--reference-build", str(output / "missing-reference"),
                "--candidate-build", str(output / "missing-candidate"),
                "--output", str(output)], capture_output=True, text=True, timeout=30)
            self.assertNotEqual(result.returncode, 0)
            self.assertFalse(json.loads(report.read_text())["passed"])


if __name__ == "__main__":
    unittest.main()

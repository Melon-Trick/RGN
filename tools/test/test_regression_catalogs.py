"""Exercise the catalog CLI with recorded native metrics and injected timing faults."""

import copy
import gzip
import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest.mock import patch

import compare_avoidance_catalogs as adapter
from regression.core import Report

ROOT = Path(__file__).resolve().parents[2]
SCENARIO = "bounded-wall-pressure-64"
ARCHIVE = ROOT / "test/benchmarks/reports/ground-estimates-20260914/catalogs.json.gz"


class CatalogTests(unittest.TestCase):
    def campaign(self, times, corrupt_control=False, catalog_count=1):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "source"
            catalogs = source / "test/benchmarks/catalogs"
            catalogs.mkdir(parents=True)
            driver = source / "test/benchmarks/src/avoidance_benchmarks.cpp"
            driver.parent.mkdir()
            driver.write_text("// The compiler process is replaced in this CLI regression.\n")
            library = root / "native.a"
            library.write_bytes(b"same library")
            catalog = json.loads((ROOT / "test/benchmarks/catalogs/avoidance_stress.json").read_text())
            catalog["scenarios"] = [s for s in catalog["scenarios"] if s["name"] == SCENARIO]
            (catalogs / "stress.json").write_text(json.dumps(catalog))
            for index in range(1, catalog_count):
                (catalogs / f"stress{index}.json").write_text(json.dumps(catalog))
            reference = root / "reference"
            shutil.copytree(source, reference)
            (reference / "native/include").mkdir(parents=True)
            (source / "modules/rgn-engine/include").mkdir(parents=True)
            with gzip.open(ARCHIVE, "rt", encoding="utf-8") as stream:
                recorded = json.load(stream)["catalogs"]["avoidance_stress.json"]
            metrics = recorded["samples"]["before"][0][SCENARIO]
            scenario = copy.deepcopy(catalog["scenarios"][0])
            scenario.update(passed=True, failures=[], checks={key: True for key in adapter.CHECKS},
                            metrics={key: float(metrics[key]) for key in adapter.METRICS})
            # Preserve integer hashes exactly, beyond the precision of a float.
            scenario["metrics"]["deterministic_hash"] = int(metrics["deterministic_hash"])
            for key in ("agents", "steps", "seed"):
                scenario[key] = int(metrics[f"workload_{key}"])
            calls = []

            def run(report, name, command, timeout):
                calls.append((name, list(map(str, command))))
                if name.startswith("compile-"):
                    include = (reference / "native/include" if name == "compile-before"
                               else source / "modules/rgn-engine/include")
                    self.assertIn(f"-I{include}", command)
                    Path(command[-1]).write_bytes(b"identical executable")
                    return ""
                role = name.rsplit("-", 1)[-1]
                result = copy.deepcopy(scenario)
                result["metrics"]["wall_clock_milliseconds"] = times[role]
                if corrupt_control and role == "before_control":
                    result["metrics"]["deterministic_hash"] += 1
                output = Path(command[command.index("--output") + 1])
                output.write_text(json.dumps({"suite": catalog["suite"], "scenario_count": 1,
                    "passed_count": 1, "passed": True, "scenarios": [result]}))
                return ""

            args = ["catalogs", "--before-source", str(reference), "--after-source", str(source),
                    "--before-library", str(library), "--after-library", str(library),
                    "--output", str(root / "report"), "--compiler", "c++", "--warmups", "1",
                    "--rounds", "8", "--maximum-regression-percent", "10", "--jitter-ms", "5"]
            with patch.object(sys, "argv", args), patch.object(Report, "run", run):
                status = adapter.main()
            return status, json.loads((root / "report/regression.json").read_text()), calls

    def test_unstable_reference_blocks_faster_candidate(self):
        status, report, calls = self.campaign({"before": 100, "after": 90, "before_control": 130})
        self.assertEqual(status, 1)
        self.assertFalse(report["passed"])
        check = report["catalogs"]["stress.json"]["timing"][SCENARIO]
        self.assertEqual(check["verdict"], "inconclusive")
        self.assertTrue(check["candidate_within_limit"])
        self.assertEqual(len(calls), 28)  # Two compiles, two warmups, eight triples; no retry.

    def test_stable_controls_do_not_excuse_slowdown_or_identical_binaries(self):
        status, report, _ = self.campaign({"before": 100, "after": 112, "before_control": 101})
        self.assertEqual(status, 1)
        check = report["catalogs"]["stress.json"]["timing"][SCENARIO]
        self.assertEqual(check["verdict"], "limit_exceeded")
        self.assertAlmostEqual(check["maximum_allowed_median_ms"], 110)
        self.assertEqual(report["binaries_sha256"]["before"], report["binaries_sha256"]["after"])

    def test_control_behavior_change_is_not_classified_as_noise(self):
        status, report, _ = self.campaign({"before": 100, "after": 90, "before_control": 130}, True)
        self.assertEqual(status, 1)
        self.assertFalse(report["passed"])
        self.assertIn("deterministic_hash", report["error"])

    def test_passing_campaign_keeps_warmups_controls_and_alternation(self):
        status, report, calls = self.campaign({"before": 100, "after": 105, "before_control": 101})
        self.assertEqual(status, 0, report.get("error"))
        entry = report["catalogs"]["stress.json"]
        self.assertEqual(len(entry["warmups"]), 1)
        self.assertEqual({v: len(rows) for v, rows in entry["samples"].items()},
                         {"before": 8, "after": 8, "before_control": 8})
        self.assertEqual([name.rsplit("-", 1)[-1] for name, _ in calls[4:]],
                         [v for i in range(8) for v in (("before", "after", "before_control")
                          if i % 2 == 0 else ("before_control", "after", "before"))])
        for name, command in calls:
            if name.endswith("before_control"):
                self.assertTrue(command[0].endswith("avoidance-before"))

    def test_timing_failure_keeps_the_complete_catalog_inventory_without_retry(self):
        status, report, calls = self.campaign({"before": 100, "after": 112, "before_control": 101},
                                              catalog_count=2)
        self.assertEqual(status, 1)
        self.assertEqual(set(report["catalogs"]), {"stress.json", "stress1.json"})
        self.assertEqual(len(report["timing_failures"]), 2)
        self.assertEqual(len(calls), 54)


if __name__ == "__main__":
    unittest.main()

"""Policy validation and real-process extension contracts, independent of Ground."""

import copy
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
import subprocess

from compare_avoidance_catalogs import CHECKS, METRICS, RULES, checked_scenarios
from regression.cmake import cache, manifest
from regression.core import Report, parse_metrics, compare_metrics
from regression.engine import run_checks
from regression.policy import command, load_policy, policy_digest

PROFILES = Path(__file__).resolve().parent / "regression/profiles"


class PolicyTests(unittest.TestCase):
    def test_engine_import_does_not_load_domain_adapters(self):
        program = ("import sys; sys.path.insert(0, " + repr(str(PROFILES.parents[1])) + "); "
                   "import regression.engine; "
                   "assert 'compare_ground_streaming' not in sys.modules; "
                   "assert 'compare_avoidance_catalogs' not in sys.modules")
        result = subprocess.run([sys.executable, "-c", program], capture_output=True, text=True, timeout=10)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_profiles_share_policy_and_core_has_no_ground_dependency(self):
        full = load_policy(PROFILES / "native-full.json")
        core = load_policy(PROFILES / "native-core.json")
        self.assertEqual(full["timing"], core["timing"])
        self.assertEqual(full["metrics"], core["metrics"])
        self.assertIn("streaming", full["checks"])
        self.assertEqual(core["checks"], {})
        self.assertEqual(core["build"]["required_cache"]["BEYONDTHESTARS_NATIVE_ENABLE_GROUND"], "OFF")
        self.assertFalse(any("ground" in p for p in core["tests"]["required_patterns"]))

    def test_invalid_policies_fail_closed(self):
        original = load_policy(PROFILES / "native-full.json")
        changes = [("version", 2), ("timing", {**original["timing"], "rounds": 1}),
                   ("timing", {**original["timing"], "rounds": True}),
                   ("timing", {**original["timing"], "jitter_ms": float("nan")}),
                   ("timing", {**original["timing"], "typo": 1}),
                   ("timeouts", {**original["timeouts"], "benchmark": 0}),
                   ("checks", {"bad": {"command": ["{unknown}"], "result_file": "result.json", "success_path": ["passed"]}}),
                   ("checks", {"bad": {"command": ["{python}"], "result_file": "../escape.json", "success_path": ["passed"]}})]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "policy.json"
            for field, value in changes:
                with self.subTest(field=field, value=value):
                    path.write_text(json.dumps({**original, field: value}), encoding="utf-8")
                    with self.assertRaises(ValueError):
                        load_policy(path)
            for text in ('{"version":1,"version":1}', '{"extends":"policy.json"}'):
                path.write_text(text, encoding="utf-8")
                with self.assertRaises(ValueError):
                    load_policy(path)

    def test_inheritance_and_fingerprint_include_effective_settings(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            original = load_policy(PROFILES / "native-core.json")
            (root / "base.json").write_text(json.dumps(original))
            (root / "custom.json").write_text(json.dumps({"extends": "base.json", "timing": {"rounds": 4}}))
            result = load_policy(root / "custom.json")
            self.assertEqual(result["timing"]["rounds"], 4)
            self.assertEqual(result["timing"]["jitter_ms"], 5)
            self.assertNotEqual(policy_digest(result), policy_digest(original))
        # Changing the build configuration also changes the compared active flags.
        with tempfile.TemporaryDirectory() as directory:
            profile = Path(directory) / "debug.json"
            profile.write_text(json.dumps({"extends": os.path.relpath(PROFILES / "native-core.json", profile.parent),
                                           "build": {"configuration": "Debug"}}))
            result = load_policy(profile)
            self.assertIn("CMAKE_CXX_FLAGS_DEBUG", result["build"]["equal_cache"])
            self.assertNotIn("CMAKE_CXX_FLAGS_RELEASE", result["build"]["equal_cache"])

    def test_custom_metric_names_work_without_engine_changes(self):
        rules = {"timing_pattern": "^duration$", "resource_pattern": "^memory$"}
        before = parse_metrics("duration=12\nmemory=20\nresult=3", rules)
        after = parse_metrics("duration=10\nmemory=10\nresult=3", rules)
        self.assertEqual(compare_metrics(before, after, rules), 2)
        with self.assertRaises(ValueError):
            compare_metrics(before, {**after, "result": "4"}, rules)

    def test_argument_templates_preserve_spaces_and_reject_attribute_access(self):
        self.assertEqual(command(["{output}/a file", "{candidate_benchmarks[sample]}"],
                                {"output": "dir with spaces", "candidate_benchmarks": {"sample": "exe"}}),
                         ["dir with spaces/a file", "exe"])
        for token in ("{output.real}", "{unknown}", "{rounds!r}"):
            with self.assertRaises(ValueError):
                command([token], {"output": "dir", "rounds": 8})

    def test_manifest_variants_and_multiconfiguration_cache(self):
        with tempfile.TemporaryDirectory() as directory:
            build = Path(directory)
            policy = copy.deepcopy(load_policy(PROFILES / "native-core.json")["build"])
            policy["manifest"] = "manifest-{configuration}.txt"
            policy["required_cache"] = {"BUILD_TESTING": "ON"}
            policy["additional_benchmarks"] = {"variant": {"from": "sample", "arguments": ["--extra"]}}
            (build / "CMakeCache.txt").write_text("CMAKE_CONFIGURATION_TYPES:STRING=Debug;Release\nBUILD_TESTING:BOOL=ON\n")
            self.assertIn("CMAKE_CONFIGURATION_TYPES", cache(build, policy))
            (build / "sample").touch()
            (build / "manifest-Release.txt").write_text(f"sample|{build / 'sample'}\n")
            self.assertEqual(manifest(build, policy)["variant"], [str(build / "sample"), "--extra"])
            policy["configuration"] = "Missing"
            with self.assertRaises(ValueError):
                cache(build, policy)


class ExtensionTests(unittest.TestCase):
    def test_catalog_validity_and_progress_are_not_timing_telemetry(self):
        definition = {"name": "scene", "category": "crowd", "layout": "crossing", "agents": 3, "steps": 2, "seed": 1}
        catalog = {"suite": "suite", "scenarios": [definition]}
        result = {"suite": "suite", "scenario_count": 1, "passed_count": 1, "passed": True,
                  "scenarios": [{**definition, "passed": True, "failures": [],
                                 "checks": dict.fromkeys(CHECKS, True), "metrics": dict.fromkeys(METRICS, 1)}]}
        before = checked_scenarios(result, catalog)
        defaults = copy.deepcopy(catalog)
        del defaults["scenarios"][0]["seed"]
        self.assertEqual(checked_scenarios(result, defaults)["scene"]["workload_seed"], "1")
        changed = copy.deepcopy(result)
        changed["scenarios"][0]["metrics"]["progress_ratio"] = .5
        after = checked_scenarios(changed, catalog)
        with self.assertRaises(ValueError):
            compare_metrics(before["scene"], after["scene"], RULES)
        for field in ("checks", "metrics"):
            changed = copy.deepcopy(result)
            changed["scenarios"][0][field].pop(next(iter(changed["scenarios"][0][field])))
            with self.assertRaises(ValueError):
                checked_scenarios(changed, catalog)

    def test_timeout_remains_a_failure(self):
        with tempfile.TemporaryDirectory() as directory:
            report = Report(directory)
            with self.assertRaises(subprocess.TimeoutExpired):
                report.run("timeout", [sys.executable, "-c", "import time; time.sleep(5)"], .1)
            report.save()
            saved = json.loads(report.path.read_text())
            self.assertFalse(saved["passed"])
            self.assertTrue(saved["stages"][0]["timed_out"])

    def test_real_process_extension_requires_fresh_explicit_success(self):
        with tempfile.TemporaryDirectory() as directory:
            report = Report(directory)
            script = Path(directory) / "check.py"
            check = {"command": ["{python}", str(script)], "result_file": "proof.json", "success_path": ["passed"]}
            context = {"python": sys.executable}
            for index, body in enumerate(("pass", "import json; json.dump({'passed': False}, open('PLACEHOLDER', 'w'))",
                                          "import json; json.dump({'passed': 'true'}, open('PLACEHOLDER', 'w'))")):
                (Path(directory) / "proof.json").write_text('{"passed":true}')
                script.write_text(body.replace("PLACEHOLDER", (Path(directory) / "proof.json").as_posix()))
                with self.assertRaises((OSError, ValueError)):
                    run_checks({f"failure{index}": check}, context, report, 10)
            script.write_text("import json; json.dump({'passed': True}, open(" + repr(str(Path(directory) / "proof.json")) + ", 'w'))")
            run_checks({"success": check}, context, report, 10)
            self.assertIs(report.data["checks"]["success"]["passed"], True)


if __name__ == "__main__":
    unittest.main()

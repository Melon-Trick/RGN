"""Safety of the short development loop, independent of native workloads."""

from contextlib import redirect_stderr
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from development import (POLICY, ROOT, changed_files, java_steps, load_policy, native_steps,
                         main, python_steps, python_test_patterns, select_tests)
from development_scopes import automatic_scope
from regression.core import Report, check_junit


class DevelopmentTests(unittest.TestCase):
    def test_python_selection_requires_distinct_exact_owned_files(self):
        names = ["test_development_scopes.py", "test_development.py"]
        self.assertEqual(python_test_patterns(names), tuple(names))
        self.assertIsNone(python_test_patterns(None))
        invalid = [[], names + names[:1], ["test*.py"], ["../test_development.py"],
                   ["tools/test/test_development.py"], ["--help"], ["test_missing.py"],
                   ["TEST_development.py"], ["test_development.py\n"]]
        for selection in invalid:
            with self.subTest(selection=selection), self.assertRaises(ValueError):
                python_test_patterns(selection)

    def test_python_selected_files_keep_order_and_never_use_broad_discovery(self):
        args = SimpleNamespace(cmake=None, timeout=17)
        report = SimpleNamespace(run=Mock(return_value="Ran 3 tests in 0.001s\n\nOK\n"))
        with patch.dict("os.environ"), patch("development.resolve_tool", return_value="owned-cmake"):
            python_steps(args, report, ("test_development_scopes.py", "test_development_inventory.py"))
        calls = report.run.call_args_list
        self.assertEqual([call.args[0] for call in calls],
                         ["python-test_development_scopes", "python-test_development_inventory"])
        for call, pattern in zip(calls, ["test_development_scopes.py", "test_development_inventory.py"]):
            command = call.args[1]
            self.assertEqual(command[-2:], [ROOT / "tools/test", Path(pattern).stem])
            self.assertNotIn("discover", command)
            self.assertNotIn("test*.py", command)
            self.assertEqual(call.args[2], 17)

    def test_python_failure_stops_before_the_next_selected_file(self):
        report = SimpleNamespace(run=Mock(side_effect=RuntimeError("selected suite failed")))
        with patch.dict("os.environ"), patch("development.resolve_tool", return_value="owned-cmake"):
            with self.assertRaisesRegex(RuntimeError, "selected suite failed"):
                python_steps(SimpleNamespace(cmake=None, timeout=17), report,
                             ("test_development.py", "test_development_scopes.py"))
        self.assertEqual(report.run.call_count, 1)

    def test_exact_file_does_not_import_other_packages_or_duplicate_basenames(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            tests = root / "tools/test"
            nested = tests / "unrelated"
            nested.mkdir(parents=True)
            (tests / "test_focus.py").write_text(
                "import unittest\nclass Focus(unittest.TestCase):\n"
                "    def test_selected(self): self.assertTrue(True)\n", encoding="utf-8")
            (nested / "__init__.py").write_text(
                "raise RuntimeError('unselected package was imported')\n", encoding="utf-8")
            (nested / "test_focus.py").write_text(
                "raise RuntimeError('unselected duplicate basename was executed')\n", encoding="utf-8")
            report = Report(root / "receipt")
            with patch("development.ROOT", root), patch.dict("os.environ"), \
                    patch("development.resolve_tool", return_value="unused-cmake"):
                python_steps(SimpleNamespace(cmake=None, timeout=17), report, ("test_focus.py",))
            log = (report.output / "python-test_focus.log").read_text(encoding="utf-8")
            self.assertIn("Ran 1 test", log)
            self.assertNotIn("unselected", log)

    def test_python_empty_selection_receipts_cannot_qualify(self):
        for output in ["Ran 0 tests in 0.001s\nOK\n", "no unittest summary"]:
            report = SimpleNamespace(run=Mock(return_value=output))
            with self.subTest(output=output), patch.dict("os.environ"), \
                    patch("development.resolve_tool", return_value="owned-cmake"):
                with self.assertRaisesRegex(ValueError, "no executed-test count"):
                    python_steps(SimpleNamespace(cmake=None, timeout=17), report, ("test_development.py",))

    def test_legacy_python_discovery_is_unchanged_when_no_files_are_requested(self):
        report = SimpleNamespace(run=Mock())
        with patch.dict("os.environ"), patch("development.resolve_tool", return_value="owned-cmake"):
            python_steps(SimpleNamespace(cmake=None, timeout=17), report, None)
        self.assertEqual(report.run.call_count, 1)
        self.assertEqual(report.run.call_args.args[0], "python")
        self.assertEqual(report.run.call_args.args[1][-2:], ["-p", "test*.py"])

    def test_cli_python_selection_refuses_incompatible_scope_before_output(self):
        for scopes in [[], ["--scope", "auto"], ["--scope", "docs"]]:
            with self.subTest(scopes=scopes), tempfile.TemporaryDirectory() as directory:
                output = Path(directory) / "output"
                result = subprocess.run(
                    [sys.executable, str(ROOT / "tools/test/development.py"), *scopes,
                     "--python-test", "test_development.py", "--path", "tools/test/development.py",
                     "--output", str(output)],
                    capture_output=True, text=True, check=False)
                self.assertEqual(result.returncode, 2, result.stdout + result.stderr)
                self.assertFalse(output.exists())

    def test_python_refused_scope_never_reads_repository(self):
        errors = io.StringIO()
        with patch("sys.argv", ["development.py", "--scope", "docs", "--python-test", "test_development.py"]), \
                patch("development.changed_files", side_effect=AssertionError("unexpected Git inventory")) as inventory, \
                redirect_stderr(errors), self.assertRaises(SystemExit) as failure:
            main()
        self.assertEqual(failure.exception.code, 2)
        self.assertIn("requires a Python-enabled scope", errors.getvalue())
        inventory.assert_not_called()

    def test_cli_runs_only_the_requested_python_file_and_records_it(self):
        with tempfile.TemporaryDirectory() as directory:
            result = subprocess.run(
                [sys.executable, str(ROOT / "tools/test/development.py"), "--scope", "tools",
                 "--python-test", "test_development_inventory.py",
                 "--path", "tools/test/development.py", "--output", directory],
                capture_output=True, text=True, check=False)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            receipts = list(Path(directory).glob("*/regression.json"))
            self.assertEqual(len(receipts), 1)
            receipt = json.loads(receipts[0].read_text(encoding="utf-8"))
            self.assertTrue(receipt["passed"])
            self.assertEqual(receipt["python_tests"], ["test_development_inventory.py"])
            self.assertEqual([stage["name"] for stage in receipt["stages"]],
                             ["diff", "revision", "python-test_development_inventory"])

    def native_fixture(self, directory):
        root = Path(directory)
        build = root / "configured build"
        build.mkdir()
        tools = root / "configured tools"
        tools.mkdir()
        cmake, ctest = tools / "cmake", tools / "ctest"
        cmake.touch()
        ctest.touch()
        (build / "CMakeCache.txt").write_text(
            f"CMAKE_HOME_DIRECTORY:INTERNAL={ROOT}\nCMAKE_BUILD_TYPE:STRING=Release\n"
            f"CMAKE_COMMAND:INTERNAL={cmake}\nCMAKE_CTEST_COMMAND:INTERNAL={ctest}\n",
            encoding="utf-8")
        args = SimpleNamespace(build=build, cmake=None, ctest=None, configuration=None,
                               jobs=2, timeout=17)
        scope = {"targets": ["fixture-target"], "tests": ["fixture"]}
        report = SimpleNamespace(output=root, data={}, run=Mock())

        def run(name, command, timeout):
            if name == "catalog":
                return json.dumps({"tests": [{"name": "rgn.fixture"}]})
            if name == "tests":
                (root / "tests.xml").write_text(
                    '<testsuite><testcase name="rgn.fixture"/></testsuite>', encoding="utf-8")
            return ""

        report.run.side_effect = run
        return args, scope, report, cmake, ctest

    def test_native_tools_come_from_cache_even_with_a_different_path(self):
        with tempfile.TemporaryDirectory() as directory:
            args, scope, report, cmake, ctest = self.native_fixture(directory)
            # This equivalent path must retain its cache spelling, like an 8.3
            # compiler/tool alias. Resolving it would change build commands.
            configured = str(cmake.parent / ".." / cmake.parent.name / cmake.name)
            cache = args.build / "CMakeCache.txt"
            cache.write_text(cache.read_text(encoding="utf-8").replace(str(cmake), configured), encoding="utf-8")
            with patch("development.shutil.which", return_value="another-cmake") as lookup:
                native_steps(args, scope, report)
            lookup.assert_not_called()
            commands = [call.args[1] for call in report.run.call_args_list]
            self.assertEqual(commands[0][0], configured)
            self.assertEqual([command[0] for command in commands[1:]], [str(ctest)] * 2)

    def test_explicit_tool_override_preserves_the_other_cached_tool(self):
        for tool in ("cmake", "ctest"):
            with self.subTest(tool=tool), tempfile.TemporaryDirectory() as directory:
                args, scope, report, cmake, ctest = self.native_fixture(directory)
                selected = Path(directory) / "explicit tool"
                setattr(args, tool, str(selected))
                native_steps(args, scope, report)
                commands = [call.args[1] for call in report.run.call_args_list]
                self.assertEqual(commands[0][0], str(selected if tool == "cmake" else cmake))
                self.assertEqual(commands[1][0], str(selected if tool == "ctest" else ctest))

    def test_missing_cached_tool_refuses_before_build_without_path_fallback(self):
        for tool in ("cmake", "ctest"):
            for missing in ("binary", "cache-entry"):
                with self.subTest(tool=tool, missing=missing), tempfile.TemporaryDirectory() as directory:
                    args, scope, report, cmake, ctest = self.native_fixture(directory)
                    if missing == "binary":
                        (cmake if tool == "cmake" else ctest).unlink()
                    else:
                        cache = args.build / "CMakeCache.txt"
                        key = "CMAKE_COMMAND" if tool == "cmake" else "CMAKE_CTEST_COMMAND"
                        cache.write_text("\n".join(line for line in cache.read_text(encoding="utf-8").splitlines()
                                                    if not line.startswith(key + ":")), encoding="utf-8")
                    with patch("development.shutil.which", return_value="another-cmake") as lookup:
                        with self.assertRaises(ValueError):
                            native_steps(args, scope, report)
                    lookup.assert_not_called()
                    report.run.assert_not_called()

    def test_failed_build_is_not_retried_or_followed_by_tests(self):
        with tempfile.TemporaryDirectory() as directory:
            args, scope, report, _, _ = self.native_fixture(directory)
            report.run.side_effect = RuntimeError("compiler failure")
            with self.assertRaisesRegex(RuntimeError, "compiler failure"):
                native_steps(args, scope, report)
            self.assertEqual([call.args[0] for call in report.run.call_args_list], ["build"])

    def test_manual_retry_after_test_failure_keeps_the_same_incremental_build(self):
        with tempfile.TemporaryDirectory() as directory:
            args, scope, report, _, _ = self.native_fixture(directory)
            success = report.run.side_effect

            def refuse(name, command, timeout):
                if name == "tests":
                    raise RuntimeError("contract failure")
                return success(name, command, timeout)

            report.run.side_effect = refuse
            with self.assertRaisesRegex(RuntimeError, "contract failure"):
                native_steps(args, scope, report)
            report.run.side_effect = success
            native_steps(args, scope, report)
            calls = report.run.call_args_list
            self.assertEqual([call.args[0] for call in calls], ["build", "catalog", "tests"] * 2)
            self.assertEqual(calls[0].args[1], calls[3].args[1])
            self.assertEqual(calls[0].args[1][1:3], ["--build", args.build.resolve()])
            self.assertNotIn("--clean-first", calls[0].args[1])
            self.assertEqual(report.data["tests"], 1)

    def test_unknown_and_empty_changes_require_full(self):
        for paths in ([], ["native/include/api.h"], ["test/fixtures/scene.obj"],
                      ["tools/test/development.py"], ["CMakeLists.txt"],
                      ["modules/rgn-java/src/A.java", "native/src/B.cpp"]):
            self.assertEqual(automatic_scope(paths), "full")

    def test_narrow_automatic_scope(self):
        self.assertEqual(automatic_scope(["docs/actions.md"]), "docs")
        self.assertEqual(automatic_scope(["modules/rgn-java/src/A.java", "README.md"]), "bindings")

    def test_policy_rejects_unbuildable_or_ambiguous_scope(self):
        policy = load_policy(POLICY)
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "policy.json"
            for value in (None, [], ["action", "action"], ["--bad"], "action"):
                broken = json.loads(json.dumps(policy))
                broken["scopes"]["actions"]["tests"] = value
                path.write_text(json.dumps(broken), encoding="utf-8")
                with self.assertRaises(ValueError):
                    load_policy(path)

    def test_missing_disabled_duplicate_tests_fail(self):
        test = {"name": "rgn.action"}
        self.assertEqual(select_tests({"tests": [test]}, ["action"]), [test["name"]])
        for catalog, selection in (({"tests": [test]}, ["missing"]),
                                   ({"tests": [test, test]}, ["action"]),
                                   ({"tests": [{**test, "properties": [{"name": "DISABLED", "value": True}]}]}, None),
                                   ({"tests": []}, None)):
            with self.assertRaises(ValueError):
                select_tests(catalog, selection)

    def test_junit_must_cover_exact_selection_without_skips(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "tests.xml"
            for body in ('<testcase name="unrelated"/>', '<testcase name="expected"><skipped/></testcase>',
                         '<testcase name="expected"><failure/></testcase>', ''):
                path.write_text(f"<testsuite>{body}</testsuite>", encoding="utf-8")
                with self.assertRaises(ValueError):
                    check_junit(path, ["expected"])

    def test_git_selection_preserves_deletions_renames_and_untracked(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)

            def git(*args):
                subprocess.run(["git", "-C", str(root), *args], check=True, capture_output=True)

            git("init")
            (root / "native.h").write_text("contract\n", encoding="utf-8")
            git("add", ".")
            git("-c", "user.name=Regression", "-c", "user.email=regression@example.invalid",
                "-c", "commit.gpgsign=false", "commit", "-m", "fixture")
            git("mv", "native.h", "README.md")
            (root / "untracked.java").write_text("test\n", encoding="utf-8")
            paths = changed_files("HEAD", root)
            self.assertEqual(paths, ["README.md", "native.h", "untracked.java"])
            self.assertEqual(automatic_scope(paths), "full")

    def test_default_java_outputs_follow_the_selected_native_build(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            commands = []
            for host in ("Windows", "Linux"):
                output = root / host / "report"
                output.mkdir(parents=True)
                report = SimpleNamespace(output=output, run=Mock())
                build = root / host / "native"
                args = SimpleNamespace(build=build, library=root / "native-library",
                                       layout_tool=root / "abi-tool", java_build_dir=None,
                                       publication=True, timeout=17)
                java_steps(args, report)
                command = report.run.call_args.args[1]
                self.assertEqual(command[0], ROOT / ("gradlew.bat" if os.name == "nt" else "gradlew"))
                self.assertEqual(command[command.index("-p") + 1], ROOT / "modules/rgn-java")
                self.assertIn("--project-cache-dir", command)
                cache = command[command.index("--project-cache-dir") + 1]
                self.assertEqual(cache, build.resolve() / "java-development" / "project-cache")
                self.assertIn(f"-Drgn.development.buildDirectory={cache.parent / 'build'}", command)
                initialization = (output / "java-layout.init.gradle").read_text(encoding="utf-8")
                self.assertIn("if (project.path != ':rgn-java') return", initialization)
                self.assertNotIn("--gradle-user-home", command)
                self.assertIn("nativeTest", command)
                self.assertIn("verifyPublication", command)
                commands.append(command)
            self.assertNotEqual(commands[0], commands[1])

    def test_java_output_override_keeps_the_existing_user_choice(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            report = SimpleNamespace(output=root, run=Mock())
            selected = root / "chosen"
            args = SimpleNamespace(build=root / "native", library=root / "native-library",
                                   layout_tool=root / "abi-tool", java_build_dir=selected,
                                   publication=False, timeout=17)
            java_steps(args, report)
            command = report.run.call_args.args[1]
            self.assertIn(selected.resolve() / "project-cache", command)
            self.assertIn(f"-Drgn.development.buildDirectory={selected.resolve() / 'build'}", command)


if __name__ == "__main__":
    unittest.main()

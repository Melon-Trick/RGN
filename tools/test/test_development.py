"""Safety of the short development loop, independent of native workloads."""

import json
from pathlib import Path
import subprocess
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from development import POLICY, ROOT, changed_files, java_steps, load_policy, native_steps, select_tests
from development_scopes import automatic_scope
from regression.core import check_junit


class DevelopmentTests(unittest.TestCase):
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
                      ["bindings/java/src/A.java", "native/src/B.cpp"]):
            self.assertEqual(automatic_scope(paths), "full")

    def test_narrow_automatic_scope(self):
        self.assertEqual(automatic_scope(["docs/actions.md"]), "docs")
        self.assertEqual(automatic_scope(["bindings/java/src/A.java", "README.md"]), "bindings")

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
                self.assertIn("--project-cache-dir", command)
                cache = command[command.index("--project-cache-dir") + 1]
                self.assertEqual(cache, build.resolve() / "java-development" / "project-cache")
                self.assertIn(f"-Drgn.development.buildDirectory={cache.parent / 'build'}", command)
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

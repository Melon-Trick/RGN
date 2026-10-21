"""Safety of the short development loop, independent of native workloads."""

import json
from pathlib import Path
import subprocess
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock

from development import POLICY, changed_files, java_steps, load_policy, select_tests
from development_scopes import automatic_scope
from regression.core import check_junit


class DevelopmentTests(unittest.TestCase):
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

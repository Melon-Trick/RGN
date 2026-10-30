"""Admission regressions for the Gradle/CMake adapter (no native compilation)."""

import importlib.util
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

SPEC = importlib.util.spec_from_file_location(
    "gradle_native", Path(__file__).resolve().parents[1] / "build/gradle_native.py")
BRIDGE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BRIDGE)


class GradleNativeContract(unittest.TestCase):
    def fixture(self, directory, **overrides):
        root = Path(directory)
        build = root / "configured tree"
        build.mkdir()
        tools = {key: root / name for key, name in (
            ("CMAKE_COMMAND", "cached cmake"), ("CMAKE_MAKE_PROGRAM", "cached ninja"),
            ("CMAKE_CTEST_COMMAND", "cached ctest"))}
        for path in tools.values():
            path.touch()
        config = {"CMAKE_HOME_DIRECTORY": str(BRIDGE.ROOT), "CMAKE_BUILD_TYPE": "Release",
                  **{key: str(path) for key, path in tools.items()}}
        self.write_cache(build, config)
        args = SimpleNamespace(operation="build", build=build, configuration=None, jobs=2,
                               target=["rgn_native", "rgn_c"], scope=None, path="modules/rgn-engine", output=None)
        for key, value in overrides.items():
            setattr(args, key, value)
        return args, config

    def write_cache(self, build, config):
        (build / "CMakeCache.txt").write_text(
            "\n".join(f"{key}:STRING={value}" for key, value in config.items()), encoding="utf-8")

    def test_build_uses_only_explicit_targets_and_cached_tool_spelling(self):
        with tempfile.TemporaryDirectory() as directory:
            args, config = self.fixture(directory)
            tool = Path(config["CMAKE_COMMAND"])
            config["CMAKE_COMMAND"] = str(tool.parent / ".." / tool.parent.name / tool.name)
            self.write_cache(args.build, config)
            with patch("development.shutil.which", side_effect=AssertionError("PATH fallback")):
                selected = BRIDGE.command(args)
            self.assertEqual(selected, [config["CMAKE_COMMAND"], "--build", str(args.build),
                                       "--config", "Release", "--parallel", "2", "--target",
                                       "rgn_native", "rgn_c"])
            self.assertNotIn("-S", selected)

    def test_foreign_tree_refuses_before_process_launch(self):
        for home in (None, "foreign", ""):
            with self.subTest(home=home), tempfile.TemporaryDirectory() as directory:
                args, config = self.fixture(directory)
                if home is None:
                    del config["CMAKE_HOME_DIRECTORY"]
                else:
                    config["CMAKE_HOME_DIRECTORY"] = home
                self.write_cache(args.build, config)
                with self.assertRaisesRegex(ValueError, "another checkout"), \
                        patch.object(BRIDGE.subprocess, "run", side_effect=AssertionError("build started")):
                    BRIDGE.command(args)

    def test_missing_cached_tools_never_fall_back(self):
        for name in ("CMAKE_COMMAND", "CMAKE_MAKE_PROGRAM", "CMAKE_CTEST_COMMAND"):
            for missing in ("file", "entry"):
                with self.subTest(name=name, missing=missing), tempfile.TemporaryDirectory() as directory:
                    args, config = self.fixture(directory, operation="check", target=None,
                                                scope=["vector-norm"], output=Path(directory) / "receipt")
                    if missing == "file":
                        Path(config[name]).unlink()
                    else:
                        del config[name]
                        self.write_cache(args.build, config)
                    with patch("development.shutil.which", side_effect=AssertionError("PATH fallback")), \
                            self.assertRaisesRegex(ValueError, "unavailable"):
                        BRIDGE.command(args)

    def test_multi_configuration_requires_an_explicit_member(self):
        with tempfile.TemporaryDirectory() as directory:
            args, config = self.fixture(directory)
            config["CMAKE_BUILD_TYPE"] = ""
            config["CMAKE_CONFIGURATION_TYPES"] = "Debug;Release"
            self.write_cache(args.build, config)
            with self.assertRaisesRegex(ValueError, "requires --configuration"):
                BRIDGE.command(args)
            args.configuration = "Missing"
            with self.assertRaisesRegex(ValueError, "Missing build configuration"):
                BRIDGE.command(args)
            args.configuration = "Debug"
            selected = BRIDGE.command(args)
            self.assertEqual(selected[selected.index("--config") + 1], "Debug")

    def test_check_delegates_one_exact_native_selection_to_development(self):
        with tempfile.TemporaryDirectory() as directory:
            args, config = self.fixture(directory, operation="check", target=None,
                                        scope=["vector-norm"], output=Path(directory) / "receipt")
            selected = BRIDGE.command(args)
            self.assertEqual(selected[:3], [BRIDGE.sys.executable, "-B",
                                           str(BRIDGE.ROOT / "tools/test/development.py")])
            self.assertEqual(selected[-2:], ["--scope", "vector-norm"])
            self.assertEqual(selected[selected.index("--cmake") + 1], config["CMAKE_COMMAND"])
            self.assertEqual(selected[selected.index("--path") + 1], "modules/rgn-engine")
            args.path = "modules\\rgn-studio"
            selected = BRIDGE.command(args)
            self.assertEqual(selected[selected.index("--path") + 1], "modules/rgn-studio")

    def test_broad_empty_or_recursive_check_selection_is_rejected(self):
        for scopes in (None, ["auto"], ["full"], ["bindings"], ["tools"], ["docs"], ["unknown"], [""]):
            with self.subTest(scopes=scopes), tempfile.TemporaryDirectory() as directory:
                args, _ = self.fixture(directory, operation="check", target=None,
                                       scope=scopes, output=Path(directory) / "receipt")
                with self.assertRaises(ValueError):
                    BRIDGE.command(args)

    def test_target_names_cannot_be_options_and_checks_require_owned_arguments(self):
        for target in (None, ["--clean-first"], ["rgn_native;all"], [""]):
            with self.subTest(target=target), tempfile.TemporaryDirectory() as directory:
                args, _ = self.fixture(directory, target=target)
                with self.assertRaises(ValueError):
                    BRIDGE.command(args)

        for override in ({"output": None}, {"path": "foreign"}, {"target": ["rgn_native"]}):
            with self.subTest(override=override), tempfile.TemporaryDirectory() as directory:
                args, _ = self.fixture(directory, operation="check", target=None,
                                       scope=["vector-norm"], output=Path(directory) / "receipt")
                for name, value in override.items():
                    setattr(args, name, value)
                with self.assertRaises(ValueError):
                    BRIDGE.command(args)

    def test_build_failure_is_returned_without_retry_or_reconfigure(self):
        with tempfile.TemporaryDirectory() as directory:
            args, _ = self.fixture(directory)
            argv = ["bridge", "--operation", "build", "--build", str(args.build),
                    "--jobs", "2", "--path", "modules/rgn-engine", "--target", "rgn_native"]
            with patch.object(BRIDGE.sys, "argv", argv), \
                    patch.object(BRIDGE.subprocess, "run", return_value=SimpleNamespace(returncode=17)) as run:
                self.assertEqual(BRIDGE.main(), 17)
            run.assert_called_once()
            self.assertEqual(run.call_args.kwargs, {"cwd": BRIDGE.ROOT, "check": False})


if __name__ == "__main__":
    unittest.main()

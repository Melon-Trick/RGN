"""Incremental development feedback; never a substitute for the performance gate."""

import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import uuid

from development_scopes import compose_scopes, format_catalog, scope_catalog
from development_inventory import ROOT, changed_files, declared_paths, diff_command
from regression.cmake import cache, read_cache
from regression.core import Report, check_catalogs, check_junit, digest

POLICY = Path(__file__).with_name("development.json")
# The explicit file worker imports one admitted top-level module. Unittest's
# recursive discovery can import unrelated package hooks or duplicate basenames
# even with an exact filename pattern. Insert the owning directory first while
# keeping the caller's working directory/environment and ordinary unittest output.
_PYTHON_FILE_SUITE = (
    "import sys, unittest; sys.path.insert(0, sys.argv.pop(1)); unittest.main(module=None)"
)


def load_policy(path):
    policy = json.loads(path.read_text(encoding="utf-8"))
    if set(policy) != {"version", "scopes"} or policy["version"] != 1:
        raise ValueError("Unsupported development policy")
    for name, scope in policy["scopes"].items():
        if not re.fullmatch(r"[a-z][a-z0-9-]*", name) or set(scope) != {"targets", "tests", "java", "python"}:
            raise ValueError(f"Invalid scope: {name}")
        for key in ("targets", "tests"):
            entries = scope[key]
            if entries is not None and (not isinstance(entries, list) or
                    any(not isinstance(entry, str) or not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.-]*", entry) for entry in entries) or
                    len(set(entries)) != len(entries)):
                raise ValueError(f"Invalid {key}: {name}")
        if any(type(scope[key]) is not bool for key in ("java", "python")):
            raise ValueError(f"Expected boolean switches: {name}")
        if (scope["targets"] is None) != (scope["tests"] is None):
            raise ValueError("Full test selection requires a full build")
        if bool(scope["targets"]) != bool(scope["tests"]):
            raise ValueError("Targeted tests and build targets must both be present")
    if not {"docs", "tools", "bindings", "full"} <= policy["scopes"].keys():
        raise ValueError("Missing automatic scopes")
    return policy


def select_tests(catalog, suffixes):
    names = {test["name"] for test in catalog["tests"]}
    selected = names if suffixes is None else {f"rgn.{suffix}" for suffix in suffixes}
    missing = selected - names
    if missing:
        raise ValueError(f"Required CTest contracts missing: {sorted(missing)}")
    filtered = {"tests": [test for test in catalog["tests"] if test["name"] in selected]}
    check_catalogs(filtered, filtered, [])  # Refuse disabled, duplicate or empty selections.
    return sorted(selected)


def resolve_tool(name, explicit=None, configured=None):
    if explicit:
        return str(Path(explicit).resolve())
    if configured is not None:
        if not Path(configured).is_file():
            raise ValueError(f"Configured {name} unavailable: {configured!r}; specify --{name} explicitly")
        # Keep the cache's spelling, including Windows short paths. Choosing a
        # different installation/alias can invalidate Ninja commands and rebuild
        # unchanged objects. An unavailable cached tool must never switch via PATH.
        return configured
    bundled = ROOT / "build/toolchains/editor-build-tools/cmake/data/bin" / (name + (".exe" if os.name == "nt" else ""))
    result = shutil.which(name) or (str(bundled) if bundled.is_file() else None)
    if result is None:
        raise ValueError(f"{name} not found; specify --{name}")
    return result


def native_steps(args, scope, report):
    build = args.build.resolve()
    args.configuration = args.configuration or read_cache(build).get("CMAKE_BUILD_TYPE") or "Debug"
    config = cache(build, {"configuration": args.configuration, "required_cache": {}})
    if Path(config["CMAKE_HOME_DIRECTORY"]).resolve() != ROOT:
        raise ValueError("Build belongs to another checkout")
    report.data["configuration"] = {key: value for key, value in config.items()
                                    if key.startswith(("CMAKE_", "RGN_"))}
    cmake = resolve_tool("cmake", args.cmake, config.get("CMAKE_COMMAND", ""))
    ctest = resolve_tool("ctest", args.ctest, config.get("CMAKE_CTEST_COMMAND", ""))
    command = [cmake, "--build", build, "--config", args.configuration, "--parallel", args.jobs]
    if scope["targets"] is not None:
        command.extend(["--target", *scope["targets"]])
    # Always ask the build system to check dependencies; never trust an old test receipt.
    report.run("build", command, args.timeout)
    catalog = json.loads(report.run("catalog", [ctest, "--test-dir", build, "-C", args.configuration,
                                               "--show-only=json-v1"], args.timeout))
    selected = select_tests(catalog, scope["tests"])
    report.data["selected_tests"] = selected
    report.data["catalog_count"] = len(catalog["tests"])
    junit = report.output / "tests.xml"
    command = [ctest, "--test-dir", build, "-C", args.configuration, "--parallel", args.jobs,
               "--output-on-failure", "--no-tests=error", "--output-junit", junit]
    if scope["tests"] is not None:
        command.extend(["-R", "^(" + "|".join(re.escape(name) for name in selected) + ")$"])
    # CTest retains RUN_SERIAL, fixtures, resource locks and timeouts from the original catalog.
    report.run("tests", command, args.timeout)
    report.data["tests"] = check_junit(junit, selected)


def java_steps(args, report):
    build = args.build.resolve()
    library = args.library
    if library is None:
        candidates = [path for path in (build / "native").rglob("*rgn_c.*")
                      if path.suffix in (".dll", ".so", ".dylib")]
        if len(candidates) != 1:
            raise ValueError("Specify --library (no unique native shared library)")
        library = candidates[0]
    layout = args.layout_tool
    if layout is None:
        candidates = list((build / "native/tests").rglob("rgn.java-abi-layout" +
                                                                      (".exe" if os.name == "nt" else "")))
        if len(candidates) != 1:
            raise ValueError("Specify --layout-tool (no unique ABI probe)")
        layout = candidates[0]
    wrapper = ROOT / "bindings/java" / ("gradlew.bat" if os.name == "nt" else "gradlew")
    # nativeTest already exists. One Gradle graph compiles once, reuses inputs and runs the full FFM suite.
    command = [wrapper, "-p", ROOT / "bindings/java", "--console=plain", "check", "nativeTest",
               f"-Drgn.native.library={library.resolve()}",
               f"-Drgn.native.abi.layout.tool={layout.resolve()}"]
    # A configured native build belongs to one host/toolchain. Its default Java
    # outputs must share that ownership too: project-local Gradle/Spotless state
    # can retain absolute source paths from another OS on a shared checkout.
    # Keep the host's dependency cache untouched; an explicit user root still wins.
    # Paths remain arguments, never interpolated into executable Gradle source.
    directory = (args.java_build_dir if args.java_build_dir is not None
                 else build / "java-development").resolve()
    initialization = report.output / "java-layout.init.gradle"
    initialization.write_text(
        "gradle.beforeProject { project ->\n"
        "    if (project.path != ':rgn-java') return\n"
        "    project.layout.buildDirectory.set(new File(\n"
        "        System.getProperty('rgn.development.buildDirectory')))\n"
        "}\n", encoding="utf-8")
    command.extend(["--project-cache-dir", directory / "project-cache", "--init-script", initialization,
                    f"-Drgn.development.buildDirectory={directory / 'build'}"])
    if args.publication:
        command.extend(["build", "verifyPublication"])
    report.run("java", command, args.timeout)


def python_test_patterns(requested):
    """Select exact first-party test filenames; None retains legacy full discovery."""
    if requested is None:
        return None
    root = ROOT / "tools/test"
    names = {path.name for path in root.iterdir()}
    selected = []
    for name in requested:
        if (not re.fullmatch(r"test[A-Za-z0-9_]*[.]py", name) or name in selected
                or name not in names or not (root / name).is_file()):
            raise ValueError(f"Expected a distinct existing Python test filename, without paths or wildcards: {name}")
        selected.append(name)
    if not selected:
        raise ValueError("Python test selection cannot be empty")
    return tuple(selected)


def python_steps(args, report, patterns):
    """Run only admitted files in order; a refusal never retries another suite."""
    os.environ["CMAKE"] = resolve_tool("cmake", args.cmake or os.environ.get("CMAKE"))
    for pattern in patterns if patterns is not None else ("test*.py",):
        stage = "python" if patterns is None else "python-" + Path(pattern).stem
        command = ([sys.executable, "-m", "unittest", "discover", "-s", ROOT / "tools/test", "-p", pattern]
                   if patterns is None else
                   [sys.executable, "-c", _PYTHON_FILE_SUITE, ROOT / "tools/test", Path(pattern).stem])
        output = report.run(stage, command, args.timeout)
        if patterns is not None:
            counts = re.findall(r"^Ran (\d+) tests? in ", output, re.MULTILINE)
            if not counts or int(counts[-1]) == 0:
                raise ValueError(f"Selected Python file produced no executed-test count: {pattern}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scope", action="append", help="Repeat to combine scopes in one build/test/Gradle graph; default: auto")
    parser.add_argument("--list-scopes", nargs="?", const="", metavar="QUERY",
                        help="List scopes, optionally filtering names/targets/tests; no Git/build/test needed")
    parser.add_argument("--policy", type=Path, default=POLICY)
    parser.add_argument("--base", default="HEAD", help="Git revision compared with working tree, including untracked files")
    parser.add_argument("--path", action="append",
                        help="Limit Git inventory/diff checks to a literal repo-relative path; repeat; requires explicit scopes")
    parser.add_argument("--build", type=Path, default=ROOT / ("build/Windows/native-dev" if os.name == "nt" else "build/native-dev"))
    parser.add_argument("--configuration", help="Existing build type; defaults to Debug for multi-config generators")
    parser.add_argument("--jobs", type=int, default=min(os.cpu_count() or 2, 4))
    parser.add_argument("--timeout", type=int, default=1800)
    parser.add_argument("--cmake")
    parser.add_argument("--ctest")
    parser.add_argument("--python-test", action="append", metavar="FILENAME",
                        help="Run only this exact tools/test/test*.py file; repeat; requires explicit Python-enabled scopes")
    parser.add_argument("--library", type=Path)
    parser.add_argument("--layout-tool", type=Path)
    parser.add_argument("--publication", action="store_true")
    parser.add_argument("--java-build-dir", type=Path,
                        help="Override Gradle output/cache root (default: <build>/java-development)")
    parser.add_argument("--output", type=Path, default=ROOT / "build/development")
    parser.add_argument("--plan", action="store_true", help="Print selection without running builds or tests")
    args = parser.parse_args()
    if args.python_test and (not args.scope or "auto" in args.scope):
        parser.error("--python-test requires explicit scopes, not auto")
    if args.jobs < 1 or args.timeout < 1:
        parser.error("jobs and timeout must be positive")
    started = time.perf_counter()
    policy = load_policy(args.policy)
    if args.list_scopes is not None:
        catalog = scope_catalog(policy, args.list_scopes)
        if not catalog:
            parser.error(f"No scopes match: {args.list_scopes}")
        print(format_catalog(catalog))
        return 0
    try:
        # Explicit scope composition depends on the registry, not changed files.
        # Admit the command before Git reads G repository paths: a rejected scope
        # must not scan G. Registry composition keeps its own costs; file admission
        # for D test-directory entries, P names and maximum name length L costs
        # expected O((D + P*P)*L) CPU/O(D*L + P) auxiliary storage, plus P file probes.
        # Filesystem latency, Git/subprocess work and reclamation are separate.
        # No cache or healthy-run CPU improvement is claimed for this ordering.
        if args.python_test:
            names, scope = compose_scopes(policy, args.scope, [])
            if not scope["python"]:
                raise ValueError("--python-test requires a Python-enabled scope")
            python_patterns = python_test_patterns(args.python_test)
        paths = declared_paths(args.path, args.scope)
        changes = changed_files(args.base, paths=paths, timeout=args.timeout)
        if not args.python_test:
            names, scope = compose_scopes(policy, args.scope, changes)
            python_patterns = None
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        parser.error(str(error))
    name = "+".join(names)
    if args.publication and not scope["java"]:
        parser.error("Publication requires a scope that validates Java")
    requested = args.scope or ["auto"]
    metadata = {"kind": "development-feedback", "scope": name, "scopes": names,
                "requested_scope": requested[0] if len(requested) == 1 else requested,
                "changed_files": changes, "policy_sha256": digest(args.policy), "selection": scope,
                "change_inventory": "repository" if paths is None else "declared-paths",
                "declared_paths": paths,
                "performance_gate": False, "publication": args.publication,
                "python_tests": list(python_patterns) if python_patterns is not None else None}
    if args.plan:
        print(json.dumps(metadata, indent=2))
        return 0
    # Unique output prevents stale JUnit reuse and concurrent report replacement.
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S") + "-" + uuid.uuid4().hex[:8]
    report = Report(args.output / stamp, **metadata)
    print(f"Scope: {name}; report: {report.path}", flush=True)
    try:
        report.run("diff", diff_command(args.base, paths=paths), args.timeout)
        report.data["head"] = report.run("revision", ["git", "-C", ROOT, "rev-parse", "HEAD"], args.timeout).strip()
        if scope["targets"] is None or scope["targets"]:
            native_steps(args, scope, report)
        if scope["python"]:
            python_steps(args, report, python_patterns)
        if scope["java"]:
            java_steps(args, report)
        report.data["passed"] = True
    except (ValueError, RuntimeError, OSError, subprocess.SubprocessError) as error:
        report.data["error"] = str(error)
        print(error, file=sys.stderr)
    finally:
        report.data["elapsed_seconds"] = time.perf_counter() - started
        report.save()
        for stage in report.data["stages"]:
            print(f"{stage['name']}: {stage.get('elapsed_ms', 0) / 1000:.2f} s; passed={stage['passed']}")
        print(f"Total: {report.data['elapsed_seconds']:.2f} s; passed={report.data['passed']}")
    return 0 if report.data["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())

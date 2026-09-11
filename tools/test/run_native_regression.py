"""Blocking Linux/WSL regression gate for two configured Release build trees.

Rebuilds both versions, checks retained test coverage, runs existing functional
tests and benchmark contracts, compares benchmark outputs, then checks streaming
route parity and eight alternating timing pairs. Reports failures as well as passes.
"""

import argparse
import hashlib
import json
import math
from pathlib import Path
import platform
import re
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

from compare_ground_streaming import digest as sha, relative_timing_check

ROOT = Path(__file__).resolve().parents[2]
TIMING = re.compile(r"(^|_)(ms|us|ns|seconds|time|speed|speedup|ratio|rate)(_|$)")
RESOURCE = re.compile(r"(^|_)(allocations|allocated_bytes|retained_bytes|bytes)$")


def text_sha(path):
    # Git may check out CRLF on Windows and LF on Linux; compare the same source text.
    return hashlib.sha256(path.read_text(encoding="utf-8").encode("utf-8")).hexdigest()


def cache(build):
    result = {}
    for line in (build / "CMakeCache.txt").read_text(encoding="utf-8").splitlines():
        if re.match(r"^[^#/][^:]*:[^=]+=", line):
            key, value = line.split("=", 1)
            result[key.split(":", 1)[0]] = value
    if result.get("CMAKE_BUILD_TYPE") != "Release":
        raise ValueError(f"Release build required: {build}")
    if result.get("BEYONDTHESTARS_ENABLE_PROFILING", "OFF").upper() not in ("OFF", "FALSE", "0", "NO"):
        raise ValueError(f"Profiling instrumentation must be disabled: {build}")
    for name in ("BUILD_TESTING", "BEYONDTHESTARS_NATIVE_BUILD_TESTS",
                 "BEYONDTHESTARS_NATIVE_BUILD_BENCHMARKS",
                 "BEYONDTHESTARS_NATIVE_VERIFY_BENCHMARKS",
                 "BEYONDTHESTARS_NATIVE_VISUAL_EVIDENCE",
                 "BEYONDTHESTARS_NATIVE_ENABLE_GROUND",
                 "BEYONDTHESTARS_NATIVE_ENABLE_AVOIDANCE"):
        if result.get(name, "").upper() not in ("ON", "TRUE", "1", "YES"):
            raise ValueError(f"Required configuration missing: {name} in {build}")
    return result


def check_catalogs(reference, candidate):
    names = []
    for catalog in (reference, candidate):
        tests = catalog["tests"]
        current = {test["name"] for test in tests}
        if len(current) != len(tests) or not current:
            raise ValueError("Empty or duplicate CTest catalog")
        if not any("benchmark-contract." in name for name in current):
            raise ValueError("Benchmark contracts missing from CTest")
        if not any("ground-corpus." in name for name in current):
            raise ValueError("External Recast corpus tests missing from CTest")
        for test in tests:
            if any(prop["name"] == "DISABLED" and prop["value"]
                   for prop in test.get("properties", [])):
                raise ValueError(f"Disabled test: {test['name']}")
        names.append(current)
    removed = names[0] - names[1]
    if removed:
        raise ValueError(f"Removed tests require review: {sorted(removed)}")
    return {"reference": len(names[0]), "candidate": len(names[1]),
            "added": sorted(names[1] - names[0]), "removed": []}


def check_junit(path, expected=None):
    cases = ET.parse(path).getroot().findall(".//testcase")
    if not cases or any(case.find(tag) is not None
                        for case in cases for tag in ("failure", "error", "skipped")):
        raise ValueError(f"Failed, skipped or empty test run: {path}")
    names = [case.get("name") for case in cases]
    if len(set(names)) != len(names) or (expected is not None and set(names) != set(expected)):
        raise ValueError(f"Executed tests differ from the CTest catalog: {path}")
    return len(cases)


def parse_metrics(text):
    result = {}
    for line in text.splitlines():
        key, separator, value = line.partition("=")
        if not separator or not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", key) or not value:
            raise ValueError(f"Invalid benchmark output: {line}")
        if key in result:
            raise ValueError(f"Duplicate benchmark metric: {key}")
        # Reject NaN/inf even in telemetry that the historical baseline only records.
        try:
            number = float(value.removesuffix("x"))
        except ValueError:
            raise ValueError(f"Non-numeric benchmark metric: {line}") from None
        if not math.isfinite(number):
            raise ValueError(f"Nonfinite benchmark metric: {line}")
        if TIMING.search(key) and number < 0:
            raise ValueError(f"Negative timing metric: {line}")
        result[key] = value
    if not result:
        raise ValueError("Empty benchmark output")
    return result


def compare_metrics(before, after):
    if before.keys() != after.keys():
        raise ValueError("Benchmark metric schema changed")
    checked = 0
    for key, value in before.items():
        if TIMING.search(key):
            continue
        checked += 1
        if RESOURCE.search(key):
            if not 0 <= float(after[key]) <= float(value):
                raise ValueError(f"Resource regression: {key} {value} -> {after[key]}")
        elif after[key] != value:
            raise ValueError(f"Functional metric changed: {key} {value} -> {after[key]}")
    return checked


def manifest(build):
    result = {}
    for line in (build / "native/benchmarks/benchmark-manifest-Release.txt").read_text().splitlines():
        name, executable = line.split("|", 1)
        if name in result or not Path(executable).is_file():
            raise ValueError(f"Duplicate or missing benchmark executable: {name}")
        result[name] = executable
    if not result:
        raise ValueError("Empty benchmark manifest")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference-build", type=Path, required=True)
    parser.add_argument("--candidate-build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--cmake", default="cmake")
    parser.add_argument("--ctest", default="ctest")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    report = {"passed": False, "stages": [], "scope": "native Linux/WSL Release",
              "environment": platform.platform()}
    report_path = output / "regression.json"

    def save():
        report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    def run(name, command, timeout=1800):
        print(name, flush=True)
        stage = {"name": name, "command": list(map(str, command)), "passed": False}
        report["stages"].append(stage)
        save()
        log = output / f"{name}.log"
        started = time.perf_counter()
        try:
            # Pipe EOF wakes communicate immediately; wait(timeout) with a file sink
            # polls with backoff and would quantize timings of short benchmarks.
            result = subprocess.run(stage["command"], stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, timeout=timeout)
        except subprocess.TimeoutExpired as error:
            log.write_bytes(error.output or b"")
            raise
        stage["elapsed_ms"] = (time.perf_counter() - started) * 1000
        log.write_bytes(result.stdout)
        stage["exit_code"] = result.returncode
        if result.returncode:
            raise RuntimeError(f"{name} failed ({result.returncode}); see {log}")
        stage["passed"] = True
        save()
        return log.read_text(encoding="utf-8", errors="replace")

    save()  # Invalidate an earlier success before any operation that can fail.
    try:
        builds = {"reference": args.reference_build.resolve(),
                  "candidate": args.candidate_build.resolve()}
        if builds["reference"] == builds["candidate"]:
            raise ValueError("Reference and candidate build trees must differ")
        configs = {}
        for name, build in builds.items():
            cache(build)
            run(f"build-{name}", [args.cmake, "--build", build, "--parallel", args.jobs])
            configs[name] = cache(build)
        for key in ("CMAKE_C_COMPILER", "CMAKE_CXX_COMPILER", "CMAKE_C_FLAGS",
                    "CMAKE_C_FLAGS_RELEASE", "CMAKE_CXX_FLAGS", "CMAKE_CXX_FLAGS_RELEASE",
                    "CMAKE_EXE_LINKER_FLAGS", "CMAKE_EXE_LINKER_FLAGS_RELEASE"):
            if configs["reference"].get(key) != configs["candidate"].get(key):
                raise ValueError(f"Different compiler/options invalidate comparison: {key}")
        sources = {name: Path(config["CMAKE_HOME_DIRECTORY"]) for name, config in configs.items()}
        report["compiler"] = run("compiler-version", [configs["candidate"]["CMAKE_CXX_COMPILER"],
                                                     "--version"]).splitlines()[0]
        report["source_commits"] = {name: run(f"revision-{name}",
                                    ["git", "-C", source, "rev-parse", "HEAD"]).strip()
                                    for name, source in sources.items()}
        report["configuration"] = {name: {key: value for key, value in config.items()
                                  if key.startswith("CMAKE_") and "FLAGS" in key
                                  or key in ("CMAKE_HOME_DIRECTORY", "CMAKE_BUILD_TYPE",
                                             "CMAKE_CXX_COMPILER")}
                                   for name, config in configs.items()}
        if sources["candidate"].resolve() != ROOT:
            raise ValueError("Candidate build belongs to another source tree")
        baseline_dir = "test/benchmarks/baselines/native"
        baselines = {name: {p.name: text_sha(p) for p in (source / baseline_dir).glob("*.txt")}
                     for name, source in sources.items()}
        if not baselines["reference"] or any(
                baselines["candidate"].get(name) != digest
                for name, digest in baselines["reference"].items()):
            raise ValueError("Benchmark baseline changes require separate review")
        report["added_baselines"] = sorted(baselines["candidate"].keys() - baselines["reference"].keys())
        workloads = {p.relative_to(sources["reference"]).as_posix(): text_sha(p)
                     for p in (sources["reference"] / "native/benchmarks").rglob("*")
                     if p.suffix in (".cpp", ".h", ".hpp")}
        for path, digest in workloads.items():
            if text_sha(ROOT / path) != digest:
                raise ValueError(f"Benchmark workload changed; comparison requires review: {path}")
        report["workload_sha256"] = workloads
        report["text_hash_encoding"] = "UTF-8 with universal newlines (LF)"
        report["baseline_sha256"] = baselines["reference"]
        catalogs = {name: json.loads(run(f"catalog-{name}",
                    [args.ctest, "--test-dir", build, "--show-only=json-v1", "-C", "Release"]))
                    for name, build in builds.items()}
        report["coverage"] = check_catalogs(catalogs["reference"], catalogs["candidate"])
        report["tests"] = {}
        for name, build in builds.items():
            junit = output / f"functional-{name}.xml"
            run(f"functional-{name}", [args.ctest, "--test-dir", build, "-C", "Release",
                "-E", "benchmark-contract", "--no-tests=error", "--output-on-failure",
                "--parallel", args.jobs, "--output-junit", junit])
            expected = {test["name"] for test in catalogs[name]["tests"]
                        if "benchmark-contract" not in test["name"]}
            report["tests"][name] = check_junit(junit, expected)
        junit = output / "benchmark-contracts.xml"
        run("benchmark-contracts", [args.ctest, "--test-dir", builds["candidate"],
            "-C", "Release", "-R", "benchmark-contract", "--no-tests=error",
            "--output-on-failure", "--parallel", 1, "--output-junit", junit])
        expected = {test["name"] for test in catalogs["candidate"]["tests"]
                    if "benchmark-contract" in test["name"]}
        report["benchmark_contracts"] = check_junit(junit, expected)
        manifests = {name: manifest(build) for name, build in builds.items()}
        report["binaries_sha256"] = {name: {key: sha(Path(executable))
                                           for key, executable in entries.items()}
                                     for name, entries in manifests.items()}
        if not manifests["reference"].keys() <= manifests["candidate"].keys():
            raise ValueError("Historical benchmark removed; review required")
        report["added_benchmarks"] = sorted(manifests["candidate"].keys() - manifests["reference"].keys())
        report["benchmarks"] = {}
        for benchmark in manifests["reference"]:
            warmups = {name: parse_metrics(run(f"warmup-{benchmark}-{name}",
                         [entries[benchmark]], timeout=180)) for name, entries in manifests.items()}
            entry = {"checked_metrics": compare_metrics(warmups["reference"], warmups["candidate"]),
                     "warmups": warmups, "samples": {"reference": [], "candidate": []}}
            report["benchmarks"][benchmark] = entry
            times = {"reference": [], "candidate": []}
            for pair in range(8):
                metrics = {}
                order = ("reference", "candidate") if pair % 2 == 0 else ("candidate", "reference")
                for name in order:
                    metrics[name] = parse_metrics(run(f"metrics-{benchmark}-{pair + 1}-{name}",
                                                   [manifests[name][benchmark]], timeout=180))
                    times[name].append(report["stages"][-1]["elapsed_ms"])
                    entry["samples"][name].append(metrics[name])
                compare_metrics(metrics["reference"], metrics["candidate"])
            # Whole-process timing includes startup; keep a 5 ms noise floor for tiny programs.
            # Streaming query timing below uses its existing absolute ceiling without this floor.
            entry["elapsed_ms"] = times
            entry["timing"] = relative_timing_check(times["reference"], times["candidate"], 10, 5)
            save()
            if not entry["timing"]["passed"]:
                raise ValueError(f"Median benchmark slowdown: {benchmark}; see regression.json")
        run("streaming-comparison", [sys.executable, ROOT / "tools/test/compare_ground_streaming.py",
            "--before", manifests["reference"]["ground-streaming"],
            "--after", manifests["candidate"]["ground-streaming"],
            "--before-library", builds["reference"] / "native/libbeyond_the_stars_native.a",
            "--after-library", builds["candidate"] / "native/libbeyond_the_stars_native.a",
            "--before-include", sources["reference"] / "native/include",
            "--after-include", ROOT / "native/include", "--compiler", configs["candidate"]["CMAKE_CXX_COMPILER"],
            "--baseline", sources["reference"] / baseline_dir / "ground-streaming.txt",
            "--output", output / "streaming", "--rounds", 8])
        report["streaming"] = json.loads((output / "streaming/comparison.json").read_text())
        if not report["streaming"]["checks"]["passed"]:
            raise ValueError("Streaming comparison did not approve performance")
        report["passed"] = True
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired, KeyError, ET.ParseError) as error:
        report["error"] = str(error)
    finally:
        save()
    print(f"Regression gate {'passed' if report['passed'] else 'FAILED'}: {report_path}")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())

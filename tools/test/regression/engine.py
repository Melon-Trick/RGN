"""Assemble CMake builds, retained tests, benchmark comparisons and optional checks."""

import json
from pathlib import Path
import platform
import re
import sys

from .cmake import cache, manifest, protected_files
from .core import check_catalogs, check_junit, compare_metrics, digest, parse_metrics, relative_timing_check
from .policy import command


def run_campaign(args, policy, report):
    if platform.system() not in policy["systems"]:
        raise ValueError(f"Policy {policy['name']} does not support {platform.system()}")
    data, run = report.data, report.run
    builds = {"reference": args.reference_build.resolve(), "candidate": args.candidate_build.resolve()}
    if builds["reference"] == builds["candidate"]:
        raise ValueError("Reference and candidate build trees must differ")
    build_policy, deadlines = policy["build"], policy["timeouts"]
    configuration = build_policy["configuration"]
    configs = {}
    for version, build in builds.items():
        cache(build, build_policy)
        run(f"build-{version}", [args.cmake, "--build", build, "--config", configuration,
                                 "--parallel", args.jobs], deadlines["build"])
        configs[version] = cache(build, build_policy)
    for key in build_policy["equal_cache"]:
        if configs["reference"].get(key) != configs["candidate"].get(key):
            raise ValueError(f"Different compiler/options invalidate comparison: {key}")
    sources = {version: Path(config["CMAKE_HOME_DIRECTORY"]).resolve() for version, config in configs.items()}
    if sources["candidate"] != args.source.resolve():
        raise ValueError("Candidate build belongs to another source tree")
    data["source_commits"] = {version: run(f"revision-{version}",
        ["git", "-C", source, "rev-parse", "HEAD"], deadlines["build"]).strip()
        for version, source in sources.items()}
    recorded = set(build_policy["required_cache"]) | set(build_policy["equal_cache"]) | {
        "CMAKE_HOME_DIRECTORY", "CMAKE_BUILD_TYPE", "CMAKE_CONFIGURATION_TYPES", "CMAKE_GENERATOR"}
    data["configuration"] = {version: {key: value for key, value in config.items() if key in recorded}
                              for version, config in configs.items()}
    data["protected_files"] = {name: protected_files(sources, patterns)
                                for name, patterns in policy["protected_files"].items()}
    data["text_hash_encoding"] = "UTF-8 with universal newlines (LF)"
    catalogs = {version: json.loads(run(f"catalog-{version}", [args.ctest, "--test-dir", build,
                "--show-only=json-v1", "-C", configuration], deadlines["tests"]))
                for version, build in builds.items()}
    data["coverage"] = check_catalogs(catalogs["reference"], catalogs["candidate"],
                                      policy["tests"]["required_patterns"])
    pattern = policy["tests"]["benchmark_pattern"]
    data["tests"] = {}
    for version, build in builds.items():
        junit = report.output / f"functional-{version}.xml"
        run(f"functional-{version}", [args.ctest, "--test-dir", build, "-C", configuration,
            "-E", pattern, "--no-tests=error", "--output-on-failure", "--parallel", args.jobs,
            "--output-junit", junit], deadlines["tests"])
        expected = {test["name"] for test in catalogs[version]["tests"] if not re.search(pattern, test["name"])}
        data["tests"][version] = check_junit(junit, expected)
    junit = report.output / "benchmark-contracts.xml"
    run("benchmark-contracts", [args.ctest, "--test-dir", builds["candidate"], "-C", configuration,
        "-R", pattern, "--no-tests=error", "--output-on-failure", "--parallel", 1,
        "--output-junit", junit], deadlines["tests"])
    expected = {test["name"] for test in catalogs["candidate"]["tests"] if re.search(pattern, test["name"])}
    data["benchmark_contracts"] = check_junit(junit, expected)
    manifests = {version: manifest(build, build_policy) for version, build in builds.items()}
    if not manifests["reference"].keys() <= manifests["candidate"].keys():
        raise ValueError("Historical benchmark removed; review required")
    data["added_benchmarks"] = sorted(manifests["candidate"].keys() - manifests["reference"].keys())
    data["benchmark_commands"] = manifests
    data["binaries_sha256"] = {version: {name: digest(Path(argv[0])) for name, argv in entries.items()}
                               for version, entries in manifests.items()}
    timing, rules = policy["timing"], policy["metrics"]
    data["benchmarks"] = {}
    for benchmark in manifests["reference"]:
        entry = {"warmups": [], "samples": {"reference": [], "candidate": []},
                 "elapsed_ms": {"reference": [], "candidate": []}}
        data["benchmarks"][benchmark] = entry
        for warmup in range(timing["warmups"]):
            results = {version: parse_metrics(run(f"warmup-{benchmark}-{warmup + 1}-{version}",
                        entries[benchmark], deadlines["benchmark"]), rules)
                        for version, entries in manifests.items()}
            entry["checked_metrics"] = compare_metrics(results["reference"], results["candidate"], rules)
            entry["warmups"].append(results)
        for pair in range(timing["rounds"]):
            metrics = {}
            order = ("reference", "candidate") if pair % 2 == 0 else ("candidate", "reference")
            for version in order:
                metrics[version] = parse_metrics(run(f"metrics-{benchmark}-{pair + 1}-{version}",
                    manifests[version][benchmark], deadlines["benchmark"]), rules)
                entry["elapsed_ms"][version].append(data["stages"][-1]["elapsed_ms"])
                entry["samples"][version].append(metrics[version])
            compare_metrics(metrics["reference"], metrics["candidate"], rules)
        entry["timing"] = relative_timing_check(entry["elapsed_ms"]["reference"],
            entry["elapsed_ms"]["candidate"], timing["maximum_regression_percent"], timing["jitter_ms"])
        report.save()
        if not entry["timing"]["passed"]:
            raise ValueError(f"Median benchmark slowdown: {benchmark}; see regression.json")
    context = {"python": sys.executable, "tools": str(args.tools.resolve()), "output": str(report.output),
               "compiler": configs["candidate"]["CMAKE_CXX_COMPILER"], "configuration": configuration,
               "rounds": timing["rounds"], "maximum_regression_percent": timing["maximum_regression_percent"],
               "jitter_ms": timing["jitter_ms"], "warmups": timing["warmups"]}
    for version in builds:
        context[f"{version}_source"] = str(sources[version])
        context[f"{version}_build"] = str(builds[version])
        context[f"{version}_benchmarks"] = {name: argv[0] for name, argv in manifests[version].items()}
    run_checks(policy["checks"], context, report, deadlines["check"])
    data["passed"] = True


def run_checks(checks, context, report, timeout):
    report.data["checks"] = {}
    for name, check in checks.items():
        result_path = (report.output / check["result_file"]).resolve()
        if not result_path.is_relative_to(report.output):
            raise ValueError("Check result escapes output directory")
        result_path.unlink(missing_ok=True)
        report.run(f"check-{name}", command(check["command"], context), timeout)
        result = json.loads(result_path.read_text(encoding="utf-8"))
        approved = result
        for key in check["success_path"]:
            approved = approved[key]
        report.data["checks"][name] = result
        if approved is not True:
            raise ValueError(f"Check did not approve the candidate: {name}")

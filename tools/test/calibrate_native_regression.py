"""Measure a build against itself with bounded reference controls, without retries.

This diagnoses whole-process and optional emitted-timer stability; it does not approve a candidate,
run domain extensions, or change any performance threshold.
"""

import argparse
import math
from pathlib import Path
import platform
import subprocess
import sys

from regression.cmake import cache, manifest
from regression.core import Report, digest
from regression.policy import load_policy, policy_digest
from regression.timing import assess_metric, environment, measure_benchmark
from regression.telemetry import ProcessResourceReport


def calibrate(args, policy, report):
    selected = getattr(args, "benchmark", None)
    metric = getattr(args, "metric_ms", None)
    ceiling = getattr(args, "ceiling_ms", None)
    if metric and not selected:
        raise ValueError("An internal timer requires one explicit --benchmark")
    if ceiling is not None and (not metric or not math.isfinite(ceiling) or ceiling <= 0):
        raise ValueError("--ceiling-ms requires --metric-ms and a positive finite value")
    if platform.system() not in policy["systems"]:
        raise ValueError(f"Policy {policy['name']} does not support {platform.system()}")
    if policy["timing"].get("reference_controls") is not True:
        raise ValueError("Calibration requires timing.reference_controls=true")
    build = args.build.resolve()
    cache(build, policy["build"])
    report.run("build", [args.cmake, "--build", build, "--config", policy["build"]["configuration"],
                        "--parallel", args.jobs], policy["timeouts"]["build"])
    config = cache(build, policy["build"])
    source = Path(config["CMAKE_HOME_DIRECTORY"])
    report.data["source_commit"] = report.run("revision", ["git", "-C", source, "rev-parse", "HEAD"], 30).strip()
    recorded = set(policy["build"]["required_cache"]) | set(policy["build"]["equal_cache"]) | {
        "CMAKE_HOME_DIRECTORY", "CMAKE_BUILD_TYPE", "CMAKE_CONFIGURATION_TYPES", "CMAKE_GENERATOR"}
    report.data["configuration"] = {k: v for k, v in config.items() if k in recorded}
    commands = manifest(build, policy["build"])
    if selected:
        if selected not in commands:
            raise ValueError(f"Unknown benchmark: {selected}")
        commands = {selected: commands[selected]}
    report.data["selection"] = {"benchmark": selected, "metric_ms": metric, "ceiling_ms": ceiling}
    report.data["benchmark_commands"] = commands
    report.data["binaries_sha256"] = {name: digest(Path(argv[0])) for name, argv in commands.items()}
    failures = report.data["timing_failures"] = []
    for name, argv in commands.items():
        entry = measure_benchmark(name, {"reference": argv, "candidate": argv}, policy["timing"],
                                  policy["metrics"], report, policy["timeouts"]["benchmark"])
        if not entry["timing"]["passed"]:
            failures.append({"benchmark": name, "verdict": entry["timing"]["verdict"]})
        if metric:
            check = entry["internal_timing"] = assess_metric(entry, metric, policy["timing"], ceiling)
            if not check["passed"]:
                failures.append({"benchmark": name, "metric": metric, "verdict": check["verdict"]})
        # Complete the predetermined inventory, including failures, without retries.
        report.save()
    report.data["passed"] = not failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--policy", type=Path,
                        default=Path(__file__).resolve().parent / "regression/profiles/native-all.json")
    parser.add_argument("--jobs", type=int, default=2)
    parser.add_argument("--cmake", default="cmake")
    parser.add_argument("--benchmark", help="Select one exact manifest entry; default: complete inventory")
    parser.add_argument("--metric-ms", help="Also assess one emitted timer in milliseconds")
    parser.add_argument("--ceiling-ms", type=float, help="Diagnostic ceiling for every timer sample, including warmups")
    parser.add_argument("--process-resources", action="store_true", help="Record Linux process CPU/fault/context-switch counters")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    report = Report(args.output, purpose="timing-calibration", timing_environment=environment())
    try:
        if args.process_resources:
            report = ProcessResourceReport(args.output, purpose="timing-calibration", timing_environment=environment())
        policy = load_policy(args.policy)
        report.data["policy"] = {"path": str(args.policy.resolve()), "sha256": policy_digest(policy), "effective": policy}
        report.save()
        calibrate(args, policy, report)
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError, KeyError, TypeError) as error:
        report.data["error"] = str(error)
    finally:
        report.save()
    print(f"Timing calibration {'passed' if report.data['passed'] else 'FAILED'}: {report.path}")
    return 0 if report.data["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())

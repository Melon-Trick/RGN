"""Replay every saved avoidance catalog using the existing native benchmark driver."""

import argparse
import json
from pathlib import Path
import subprocess
import sys

from regression.core import Report, compare_metrics, digest, parse_metrics, relative_timing_check, text_sha

RULES = {"timing_pattern": "^(wall_clock_milliseconds|agent_steps_per_second)$", "resource_pattern": "(?!)"}
CHECKS = {"finite", "deterministic", "progress", "completion", "penetration", "bounds", "runtime"}
METRICS = {"wall_clock_milliseconds", "agent_steps_per_second", "progress_ratio", "completion_fraction",
           "minimum_separation_margin", "maximum_penetration", "maximum_speed_excess", "overlap_samples",
           "pair_samples", "out_of_bounds", "deterministic_hash"}


def checked_scenarios(result, catalog):
    expected = {scenario["name"]: scenario for scenario in catalog["scenarios"]}
    scenarios = result["scenarios"]
    names = [scenario["name"] for scenario in scenarios]
    if (not expected or len(expected) != len(catalog["scenarios"]) or len(set(names)) != len(names)
            or set(names) != set(expected) or result["suite"] != catalog["suite"]
            or result["scenario_count"] != len(expected) or result["passed_count"] != len(expected)
            or result["passed"] is not True):
        raise ValueError("Missing, duplicate or failed avoidance scenario")
    rows = {}
    for scenario in scenarios:
        if scenario["passed"] is not True or scenario["failures"] or set(scenario["checks"]) != CHECKS or any(
                value is not True for value in scenario["checks"].values()):
            raise ValueError(f"Failed avoidance checks: {scenario['name']}")
        for key in ("name", "category", "layout", "agents", "steps", "seed"):
            if key in expected[scenario["name"]] and scenario[key] != expected[scenario["name"]][key]:
                raise ValueError(f"Changed avoidance workload: {key}")
        if set(scenario["metrics"]) != METRICS:
            raise ValueError("Missing or changed avoidance metrics")
        rows[scenario["name"]] = parse_metrics("\n".join(
            f"{key}={value}" for key, value in scenario["metrics"].items()), RULES)
        # Let the native driver resolve omitted defaults, then compare what it used.
        for key in ("agents", "steps", "seed"):
            rows[scenario["name"]][f"workload_{key}"] = str(scenario[key])
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("before-source", "after-source", "before-library", "after-library", "output"):
        parser.add_argument(f"--{name}", type=Path, required=True)
    parser.add_argument("--compiler", required=True)
    parser.add_argument("--warmups", type=int, required=True)
    parser.add_argument("--rounds", type=int, required=True)
    parser.add_argument("--maximum-regression-percent", type=float, required=True)
    parser.add_argument("--jitter-ms", type=float, required=True)
    args = parser.parse_args()
    report = Report(args.output, adapter="avoidance-catalogs")
    try:
        if args.warmups < 1:
            raise ValueError("At least one warmup is required")
        # Shared validation rejects invalid policies before any native execution.
        relative_timing_check([1] * args.rounds, [1] * args.rounds,
                              args.maximum_regression_percent, args.jitter_ms)
        sources = {"before": args.before_source.resolve(), "after": args.after_source.resolve()}
        libraries = {"before": args.before_library.resolve(), "after": args.after_library.resolve()}
        source_path = "test/benchmarks/src/avoidance_benchmarks.cpp"
        if text_sha(sources["before"] / source_path) != text_sha(sources["after"] / source_path):
            raise ValueError("Avoidance driver changed; review required")
        catalogs = {version: {path.name: path for path in (source / "test/benchmarks/catalogs").glob("*.json")}
                    for version, source in sources.items()}
        if not catalogs["before"] or catalogs["before"].keys() != catalogs["after"].keys():
            raise ValueError("Avoidance catalog inventory changed; review required")
        binaries = {}
        report.data["libraries_sha256"] = {version: digest(path) for version, path in libraries.items()}
        report.data["driver_sha256"] = text_sha(sources["before"] / source_path)
        for version, source in sources.items():
            executable = report.output / f"avoidance-{version}"
            report.run(f"compile-{version}", [args.compiler, "-O3", "-DNDEBUG", "-std=c++20",
                "-DBEYONDTHESTARS_HAS_GROUND=1", "-DBEYONDTHESTARS_HAS_AVOIDANCE=1",
                f"-I{source / 'native/include'}", f"-I{source / 'test/integrations/json/include'}",
                source / source_path, libraries[version], "-ldl", "-pthread", "-o", executable], 180)
            binaries[version] = executable
        report.data["catalogs"] = {}
        for name, catalog_path in catalogs["before"].items():
            if text_sha(catalog_path) != text_sha(catalogs["after"][name]):
                raise ValueError(f"Avoidance expectations changed; review required: {name}")
            catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
            samples = {"before": [], "after": []}
            entry = {"sha256": text_sha(catalog_path), "samples": samples}
            report.data["catalogs"][name] = entry
            for pair in range(args.rounds + args.warmups):
                rows = {}
                for version in (("before", "after") if pair % 2 == 0 else ("after", "before")):
                    output = report.output / f"{catalog_path.stem}-{pair}-{version}.json"
                    output.unlink(missing_ok=True)
                    report.run(f"{catalog_path.stem}-{pair}-{version}",
                        [binaries[version], "--catalog", catalogs[version][name], "--output", output], 180)
                    rows[version] = checked_scenarios(json.loads(output.read_text(encoding="utf-8")), catalog)
                    if pair >= args.warmups:
                        samples[version].append(rows[version])
                for scenario in rows["before"]:
                    compare_metrics(rows["before"][scenario], rows["after"][scenario], RULES)
            entry["timing"] = {}
            for scenario in samples["before"][0]:
                times = {version: [float(row[scenario]["wall_clock_milliseconds"]) for row in runs]
                         for version, runs in samples.items()}
                entry["timing"][scenario] = relative_timing_check(times["before"], times["after"],
                    args.maximum_regression_percent, args.jitter_ms)
            report.save()
            if not all(result["passed"] for result in entry["timing"].values()):
                raise ValueError(f"Avoidance scenario slowdown: {name}")
        report.data["passed"] = True
    except (OSError, ValueError, RuntimeError, KeyError, TypeError, subprocess.SubprocessError) as error:
        report.data["error"] = str(error)
    finally:
        report.save()
    return 0 if report.data["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())

"""Prove that the guard rejects faults in compiled copies of the real streaming benchmark."""

import argparse
import json
from pathlib import Path
import subprocess
import sys

from run_native_regression import ROOT, DEFAULT_POLICY
from regression.cmake import cache, manifest
from regression.core import digest as sha
from regression.policy import load_policy


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--policy", type=Path, default=DEFAULT_POLICY)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    report = {"passed": False, "mutations": {}}
    report_path = output / "mutations.json"

    def save():
        report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    save()
    try:
        build = args.build.resolve()
        policy = load_policy(args.policy)
        config = cache(build, policy["build"])
        if Path(config["CMAKE_HOME_DIRECTORY"]).resolve() != ROOT:
            raise ValueError("Build must belong to the current source tree")
        compiler = config["CMAKE_CXX_COMPILER"]
        binary = manifest(build, policy["build"])["ground-streaming"][0]
        library = build / "native/libbeyond_the_stars_native.a"
        source_path = ROOT / "native/benchmarks/ground_streaming_benchmark.cpp"
        source = source_path.read_text(encoding="utf-8")
        report["benchmark_source_sha256"] = sha(source_path)
        report["library_sha256"] = sha(library)
        changes = {
            "incorrect-result": ("pathPointCount = path.path.points.size();",
                                 "pathPointCount = path.path.points.size() + 1;",
                                 "Benchmark invariants changed during warmup"),
            "slow-query": ("const auto queriesStarted = Clock::now();",
                           "const auto queriesStarted = Clock::now();\n"
                           "    std::this_thread::sleep_for(std::chrono::milliseconds(400));",
                           "Absolute ceiling exceeded"),
        }
        for name, (old, new, expected) in changes.items():
            if source.count(old) != 1:
                raise ValueError(f"Benchmark structure changed; review mutation {name}")
            mutated_source = output / f"{name}.cpp"
            mutated_source.write_text("#include <thread>\n" + source.replace(old, new), encoding="utf-8")
            executable = output / name
            command = [compiler, "-O3", "-DNDEBUG", "-std=c++20",
                       "-DBEYONDTHESTARS_HAS_GROUND=1", "-DBEYONDTHESTARS_HAS_AVOIDANCE=1",
                       f"-I{ROOT / 'native/include'}", str(mutated_source), str(library),
                       "-ldl", "-pthread", "-o", str(executable)]
            compiled = subprocess.run(command, capture_output=True, timeout=120)
            (output / f"{name}-compile.log").write_bytes(compiled.stdout + compiled.stderr)
            compiled.check_returncode()
            result = subprocess.run([sys.executable, str(ROOT / "tools/test/compare_ground_streaming.py"),
                "--before", binary, "--after", str(executable),
                "--before-library", str(library), "--after-library", str(library),
                "--compiler", compiler, "--rounds", str(policy["timing"]["rounds"]),
                "--maximum-regression-percent", str(policy["timing"]["maximum_regression_percent"]),
                "--warmups", str(policy["timing"]["warmups"]), "--output", str(output / f"{name}-proof")],
                capture_output=True, text=True, timeout=240)
            log = result.stdout + result.stderr
            (output / f"{name}.log").write_text(log, encoding="utf-8")
            report["mutations"][name] = {
                "exit_code": result.returncode, "expected_rejection": expected,
                "rejected_as_expected": result.returncode != 0 and expected in log,
                "source_sha256": sha(mutated_source), "binary_sha256": sha(executable),
            }
            save()
            if not report["mutations"][name]["rejected_as_expected"]:
                raise ValueError(f"Native mutation {name} was not rejected for its intended fault")
            print(f"Rejected native mutation: {name}", flush=True)
        report["passed"] = True
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        report["error"] = str(error)
    finally:
        save()
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())

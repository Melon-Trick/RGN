"""Measure the synchronous regional reference using the retained native test binary."""

import argparse
import math
import os
from pathlib import Path
from statistics import median
import subprocess

from native_platform import cached_path


def run(executable, env, *arguments):
    result = subprocess.run([executable, *arguments], env=env, text=True,
                            stdout=subprocess.PIPE, check=True, timeout=30)
    return result.stdout.splitlines()


def collect(executable, env, domain, windows):
    fields = {}
    for line in run(executable, env, "profile-streaming", domain, str(windows)):
        event, *pairs = line.split()
        fields[event] = dict(pair.split("=", 1) for pair in pairs)
    timing = fields["regional-timing"]
    values = tuple(int(timing[key]) for key in ("provider_ns", "preparation_ns"))
    moving = fields["native-moving"]
    summary = fields["regional-summary"]
    counters = (int(timing["loads"]), int(fields["regional-work"]["load"]),
                int(moving["work"]), int(moving["peak"]), int(moving["joint"]), int(summary["peak"]))
    return counters, values


def timing_text(values):
    ordered = sorted(values)
    p95 = ordered[math.ceil(.95 * len(ordered)) - 1]
    return (f"{median(ordered) / 1e6:.3f} / {p95 / 1e6:.3f} "
            f"({ordered[0] / 1e6:.3f}-{ordered[-1] / 1e6:.3f})")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--repetitions", type=int, default=21)
    parser.add_argument("--windows", type=int, nargs="+", choices=(12, 32, 128), default=(12, 128))
    args = parser.parse_args()
    if args.repetitions < 1 or len(set(args.windows)) != len(args.windows):
        parser.error("Use positive repetitions and unique window counts")
    executable = args.executable.resolve(strict=True)
    compiler = cached_path(executable.parent, "CMAKE_CXX_COMPILER")
    env = {**os.environ, "PATH": os.pathsep.join((str(compiler.parent), os.environ["PATH"]))}
    cases = [(domain, windows) for windows in args.windows for domain in ("ground", "volume")]
    baseline = {case: collect(executable, env, *case)[0] for case in cases}
    samples = {case: [] for case in cases}
    for repetition in range(args.repetitions):
        offset = repetition % len(cases)
        for case in cases[offset:] + cases[:offset]:
            counters, times = collect(executable, env, *case)
            if counters != baseline[case]:
                raise RuntimeError(f"Regional work or memory counters changed for {case}")
            samples[case].append(times)

    print(f"{args.repetitions} process runs per case, after one warm-up per case")
    print("| Domain | Windows | Loads | Load / total work | Physical PMR peak / joint window (bytes) | Summary peak (bytes) | Provider median / p95 (min-max) ms | Owner preparation median / p95 (min-max) ms |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
    for case in cases:
        loads, load_work, total_work, peak, joint, summary = baseline[case]
        provider, preparation = zip(*samples[case])
        print(f"| {case[0]} | {case[1]} | {loads} | {load_work} / {total_work} | "
              f"{peak} / {joint} | {summary} | {timing_text(provider)} | {timing_text(preparation)} |")
    for domain in ("ground", "volume"):
        for line in run(executable, env, f"availability-{domain}"):
            if line.startswith("regional-wait "):
                print(line)


if __name__ == "__main__":
    main()

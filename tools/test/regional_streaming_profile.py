"""Measure regional loading and shared residence using the retained native test binary."""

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


def collect_residence(executable, env, domain):
    counters, elapsed = {}, {}
    for line in run(executable, env, f"resident-{domain}"):
        event, *pairs = line.split()
        if event != "resident-comparison":
            continue
        row = dict(pair.split("=", 1) for pair in pairs)
        mode = row.pop("mode")
        elapsed[mode] = int(row.pop("time_ns"))
        counters[mode] = row
    if set(counters) != {"private", "cold", "warm"}:
        raise RuntimeError(f"Missing regional residence samples for {domain}")
    return counters, elapsed


def residence_profile(executable, env, repetitions):
    domains = ("ground", "volume")
    baseline = {domain: collect_residence(executable, env, domain)[0] for domain in domains}
    samples = {(domain, mode): [] for domain in domains for mode in baseline[domain]}
    for repetition in range(repetitions):
        for domain in domains if repetition % 2 == 0 else reversed(domains):
            counters, elapsed = collect_residence(executable, env, domain)
            if counters != baseline[domain]:
                raise RuntimeError(f"Regional residence counters changed for {domain}")
            for mode, time_ns in elapsed.items():
                samples[domain, mode].append(time_ns)
    print(f"{repetitions} process runs per domain after one warm-up, paired private/cold/warm")
    print("| Domain | Mode | Builds / hits | Load / total work | Private peak (B) | "
          "Cache peak / final (B) | Median / p95 (min-max) ms |")
    print("| --- | --- | ---: | ---: | ---: | ---: | ---: |")
    for domain in domains:
        for mode, row in baseline[domain].items():
            print(f"| {domain} | {mode} | {row['builds']} / {row['hits']} | "
                  f"{row['load']} / {row['work']} | {row['private_peak']} | "
                  f"{row['detail_peak']} / {row['detail_resident']} | "
                  f"{timing_text(samples[domain, mode])} |")


def collect_frames(executable, env):
    counters, elapsed = {}, {}
    for line in run(executable, env, "profile-frames"):
        event, *pairs = line.split()
        if event != "regional-frame":
            continue
        row = dict(pair.split("=", 1) for pair in pairs)
        key = row.pop("domain"), row.pop("mode")
        elapsed[key] = tuple(int(row.pop(field)) for field in ("owner_ns", "wait_ns", "wall_ns"))
        counters[key] = row
    if set(counters) != {(domain, mode) for domain in ("ground", "volume")
                         for mode in ("sync", "worker")}:
        raise RuntimeError("Missing regional frame samples")
    return counters, elapsed


def frame_profile(executable, env, repetitions):
    baseline, _ = collect_frames(executable, env)
    samples = {key: [] for key in baseline}
    for _ in range(repetitions):
        counters, elapsed = collect_frames(executable, env)
        if counters != baseline:
            raise RuntimeError("Regional frame work or memory counters changed")
        for key, times in elapsed.items():
            samples[key].append(times)
    print(f"{repetitions} paired runs after warm-up, one cold region per domain and mode")
    print("| Domain | Mode | Builds | Owner / build work | Cache peak / final / controls (B) | "
          "Max owner pass | Post-admission wait | End-to-end |")
    print("| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    print("Median / p95 (min-max), ms")
    for key in sorted(baseline):
        domain, mode = key
        row = baseline[key]
        timing = [timing_text(series) for series in zip(*samples[key])]
        print(f"| {domain} | {mode} | {row['builds']} | "
              f"{row['owner_work']} / {row['build_work']} | "
              f"{row['cache_peak']} / {row['cache_resident']} / {row['controls']} | "
              f"{' | '.join(timing)} |")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--repetitions", type=int, default=21)
    parser.add_argument("--windows", type=int, nargs="+", choices=(12, 32, 128), default=(12, 128))
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--residence", action="store_true", help="Measure the paired two-agent case")
    modes.add_argument("--frames", action="store_true", help="Compare cold synchronous and worker frames")
    args = parser.parse_args()
    if args.repetitions < 1 or len(set(args.windows)) != len(args.windows):
        parser.error("Use positive repetitions and unique window counts")
    executable = args.executable.resolve(strict=True)
    compiler = cached_path(executable.parent, "CMAKE_CXX_COMPILER")
    env = {**os.environ, "PATH": os.pathsep.join((str(compiler.parent), os.environ["PATH"]))}
    if args.residence:
        residence_profile(executable, env, args.repetitions)
        return
    if args.frames:
        frame_profile(executable, env, args.repetitions)
        return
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

"""Bounded Linux query-CPU experiment derived from the unchanged historical benchmark."""

import argparse
import gzip
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "tools/test"))
from regression.core import Report, compare_metrics, digest, text_sha
from regression.policy import load_policy
from regression.timing import assess_metric, environment, measure_benchmark


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--baseline-report", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = Report(args.output, purpose="instrumented-query-cpu-diagnostic", timing_environment=environment())
    benchmark = ROOT / "native/benchmarks/ground_streaming_benchmark.cpp"
    library = args.build.resolve() / "native/libbeyond_the_stars_native.a"
    source = benchmark.read_text()
    changes = {
        "namespace {": '''#include <time.h>
namespace {
double cpuMilliseconds(clockid_t clock) {
    timespec value{};
    if (clock_gettime(clock, &value) != 0) std::abort();
    return static_cast<double>(value.tv_sec) * 1000.0 + static_cast<double>(value.tv_nsec) / 1.0e6;
}''',
        "    const auto queriesStarted = Clock::now();": '''    const double queryThreadStarted = cpuMilliseconds(CLOCK_THREAD_CPUTIME_ID);
    const double queryProcessStarted = cpuMilliseconds(CLOCK_PROCESS_CPUTIME_ID);
    const auto queriesStarted = Clock::now();''',
        "    const double queryTotalMilliseconds = milliseconds(queriesStarted);": '''    const double queryTotalMilliseconds = milliseconds(queriesStarted);
    const double queryThreadCpu = cpuMilliseconds(CLOCK_THREAD_CPUTIME_ID) - queryThreadStarted;
    const double queryProcessCpu = cpuMilliseconds(CLOCK_PROCESS_CPUTIME_ID) - queryProcessStarted;
    std::cout << "query_thread_cpu_ms=" << queryThreadCpu << '\\n'
              << "query_process_cpu_ms=" << queryProcessCpu << '\\n';''',
    }
    for before, after in changes.items():
        if source.count(before) != 1:
            raise ValueError("Benchmark changed: review instrumentation anchors")
        source = source.replace(before, after)
    probe = report.output / "phase_probe.cpp"
    probe.write_text(source)
    executable = report.output / "phase_probe"
    report.data.update(benchmark_source_sha256=text_sha(benchmark), probe_source_sha256=text_sha(probe),
                       library_sha256=digest(library), instrumentation="Four CPU clock reads around the existing 32-query loop; no workload/config changes")
    report.run("compile", ["c++", "-O3", "-DNDEBUG", "-std=c++20", "-DBEYONDTHESTARS_HAS_GROUND=1",
               "-DBEYONDTHESTARS_HAS_AVOIDANCE=1", f"-I{ROOT / 'native/include'}", probe, library,
               "-ldl", "-pthread", "-o", executable], 180)
    report.data["binary_sha256"] = digest(executable)
    policy = load_policy(ROOT / "tools/test/regression/profiles/native-all.json")
    report.data["timing_policy"] = policy["timing"]
    entry = measure_benchmark("ground-streaming-phase", {role: [executable] for role in ("reference", "candidate")},
                              policy["timing"], policy["metrics"], report, 180)
    data = args.baseline_report.read_bytes()
    if args.baseline_report.suffix == ".gz":
        data = gzip.decompress(data)
    original = json.loads(data)["benchmarks"]["ground-streaming"]["samples"]["reference"][0]
    observations = [row for rows in entry["samples"].values() for row in rows]
    observations += [row for rows in entry["warmups"] for row in rows.values()]
    for row in observations:
        stripped = {key: value for key, value in row.items() if key not in ("query_thread_cpu_ms", "query_process_cpu_ms")}
        compare_metrics(original, stripped, policy["metrics"])
    entry["internal_timing"] = assess_metric(entry, "query_total_ms", policy["timing"], 320)
    report.data["functional_observations_equal_to_original"] = len(observations)
    report.data["passed"] = entry["timing"]["passed"] and entry["internal_timing"]["passed"]
    report.save()
    return 0 if report.data["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())

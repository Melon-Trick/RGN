#!/usr/bin/env python3
"""Compare unchanged streaming benchmarks and native route data from two static libraries.

Run on the target Linux machine with no other benchmark/build running. Python only
orchestrates the actual C++ benchmark and captures its results; it computes no paths.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import platform
import statistics
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
BENCHMARK = ROOT / "native/benchmarks/ground_streaming_benchmark.cpp"
INVARIANTS = (
    "triangles", "tiles", "warm_rebuilt_tiles", "dirty_rebuilt_tiles",
    "query_repetitions", "path_points", "query_checksum",
)
BASELINE = ROOT / "test/benchmarks/baselines/native/ground-streaming.txt"

# Floating-point values use hexadecimal output, preserving exact float values.
# Process-local topology source identities depend on asynchronous build ordering;
# compare their geometry and ranges, not these ephemeral identity numbers.
SERIALIZER = r'''
template <typename... T> void row(const T&... values) {
    ((std::cout << values << ' '), ...);
    std::cout << '\n';
}
void vectorRow(beyond_the_stars::Vec3 v) { row(v.x, v.y, v.z); }
void dump(const beyond_the_stars::PathResult& result) {
    const auto& p = result.path;
    row("result", static_cast<int>(result.status), result.message);
    row(p.cost, p.length, p.minimumClearance, p.expandedNodes, p.lineOfSightChecks,
        p.volumeRevision, p.hierarchyLayer, p.hierarchyExpandedNodes, p.hierarchyFallback);
    const auto& stats = p.postProcess;
    row(stats.rawPointCount, stats.finalPointCount, stats.shortcutAttempts,
        stats.acceptedShortcuts, stats.smoothingAttempts, stats.acceptedSmoothSegments,
        stats.validationSamples, stats.revertedToRawPath);
    row("points", p.points.size());
    for (const auto& point : p.points) {
        vectorRow(point.position); vectorRow(point.direction); vectorRow(point.facingDirection);
        row(point.volume, point.voxel.x, point.voxel.y, point.voxel.z, point.referenceFrame,
            point.clearance, point.curvature, point.recommendedSpeed);
    }
    row("corridor", p.corridor.size());
    for (const auto& sample : p.corridor) {
        vectorRow(sample.center);
        row(sample.voxel.x, sample.voxel.y, sample.voxel.z, sample.availableRadius,
            sample.volume, sample.referenceFrame);
    }
    row("volume_revisions", p.volumeRevisions.size());
    for (const auto& revision : p.volumeRevisions) row(revision.volume, revision.revision);
    row("frame_revisions", p.referenceFrameRevisions.size());
    row("portals", p.portalTraversals.size());
    for (const auto& portal : p.portalTraversals) {
        row(portal.pathPointIndex, portal.portal.from, portal.portal.to,
            portal.portal.traversalCost, portal.portal.userData);
        vectorRow(portal.portal.exit); vectorRow(portal.portal.entry);
    }
    row("topology", p.topology.size());
    for (const auto& span : p.topology) {
        const auto& view = span.geometry;
        row(span.firstPathPoint, span.lastPathPoint, view.firstCell, view.cellCount,
            view.firstVertex(), view.firstTriangle(), view.valid());
        if (!view.snapshot) continue;
        row(view.snapshot->bakedAgentRadius, view.snapshot->bakedAgentHeight,
            view.snapshot->bakedVerticalResolution);
        row("cells", view.cells().size());
        for (const auto& cell : view.cells())
            row(cell.reference, cell.firstVertex, cell.boundaryVertexCount, cell.vertexCount,
                cell.firstTriangle, cell.triangleCount, cell.transition);
        row("vertices", view.vertices().size());
        for (const auto& vertex : view.vertices()) vectorRow(vertex);
        row("triangles", view.triangles().size());
        for (const auto& triangle : view.triangles()) row(triangle[0], triangle[1], triangle[2]);
    }
    row("discontinuities", p.discontinuities.size());
    for (const auto& link : p.discontinuities)
        row(link.reference, link.entryPathPoint, link.exitPathPoint);
    // This flat benchmark has neither moving frames nor traversal links. Refuse to
    // silently accept an extended fixture whose frame transforms are not serialized.
    if (!p.referenceFrameRevisions.empty() || !p.discontinuities.empty()) std::exit(2);
}
'''

QUERIES = r'''
    std::cout << std::hexfloat;
    const Vec3 endpoints[][2] = {
        {{2, 2, 0}, {498, 248, 0}}, {{498, 248, 0}, {2, 2, 0}},
        {{2, 248, 0}, {498, 2, 0}}, {{30, 30, 0}, {66, 66, 0}},
        {{2, 2, 0}, {3, 3, 0}}, {{2, 2, 0}, {550, 248, 0}},
        {{2, 2, 0}, {498, 248, 50}}
    };
    std::size_t index{};
    for (const auto& pair : endpoints) {
        for (const bool partial : {false, true}) {
            for (const bool limited : {false, true}) {
                QueryOptions options;
                options.search.allowPartial = partial;
                if (limited) options.search.maximumExpandedNodes = 1;
                row("case", index++, partial, limited);
                dump(stream.findPath(pair[0], pair[1], options));
            }
        }
    }
    QueryOptions expired;
    expired.execution.deadline = Clock::now() - std::chrono::seconds(1);
    row("case", index++);
    dump(stream.findPath(endpoints[0][0], endpoints[0][1], expired));
    return EXIT_SUCCESS;
}
'''


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def metrics(binary: Path) -> dict[str, float]:
    run = subprocess.run([str(binary)], check=True, text=True, capture_output=True, timeout=120)
    result = {}
    for line in run.stdout.splitlines():
        key, value = line.split("=", 1)
        if key in result:
            raise ValueError(f"Duplicate metric: {key}")
        result[key] = float(value)
        if not math.isfinite(result[key]):
            raise ValueError(f"Nonfinite metric: {line}")
    for key in (*INVARIANTS, "query_total_ms", "query_average_ms"):
        if key not in result:
            raise ValueError(f"Missing metric: {key}")
    return result


def relative_timing_check(before, after, maximum_regression_percent, jitter_ms=0):
    if not math.isfinite(maximum_regression_percent) or maximum_regression_percent < 0:
        raise ValueError("The allowed median regression must be finite and nonnegative")
    if not math.isfinite(jitter_ms) or jitter_ms < 0:
        raise ValueError("The timing jitter allowance must be finite and nonnegative")
    if (len(before) != len(after) or len(before) < 2
            or any(not math.isfinite(value) or value <= 0 for value in before + after)):
        raise ValueError("Expected equal nonempty pairs of positive finite query times")
    reference = statistics.median(before)
    candidate = statistics.median(after)
    allowed = max(reference * (1 + maximum_regression_percent / 100), reference + jitter_ms)
    return {"passed": candidate <= allowed, "reference_median_ms": reference,
            "candidate_median_ms": candidate, "maximum_allowed_median_ms": allowed,
            "maximum_median_regression_percent": maximum_regression_percent,
            "jitter_allowance_ms": jitter_ms}


def performance_checks(samples, baseline, maximum_regression_percent):
    """Use the reviewed absolute ceiling and compare medians on the same host."""
    limits = [float(line.split("<=", 1)[1])
              for line in baseline.read_text(encoding="utf-8").splitlines()
              if line.startswith("query_total_ms<=")]
    if len(limits) != 1 or not math.isfinite(limits[0]) or limits[0] <= 0:
        raise ValueError("Expected one positive finite query_total_ms ceiling")
    before = [row["query_total_ms"] for row in samples["before"]]
    after = [row["query_total_ms"] for row in samples["after"]]
    relative = relative_timing_check(before, after, maximum_regression_percent)
    errors = []
    if max(after) > limits[0]:
        errors.append(f"Absolute ceiling exceeded: {max(after):.3f} ms > {limits[0]:g} ms")
    if not relative["passed"]:
        errors.append(f"Median regression exceeded: {statistics.median(after):.3f} ms > "
                      f"{relative['maximum_allowed_median_ms']:.3f} ms "
                      f"({maximum_regression_percent:g}% allowed)")
    return {**relative, "passed": not errors, "errors": errors, "ceiling_ms": limits[0]}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--before", type=Path, required=True)
    parser.add_argument("--after", type=Path, required=True)
    parser.add_argument("--before-library", type=Path, required=True)
    parser.add_argument("--after-library", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--rounds", type=int, default=8)
    parser.add_argument("--compiler", default="c++")
    parser.add_argument("--before-include", type=Path, default=ROOT / "native/include")
    parser.add_argument("--after-include", type=Path, default=ROOT / "native/include")
    parser.add_argument("--baseline", type=Path, default=BASELINE)
    parser.add_argument("--maximum-regression-percent", type=float, default=10.0)
    parser.add_argument("--routes-only", action="store_true")
    args = parser.parse_args()
    if args.rounds < 2:
        parser.error("At least two alternating pairs are required")
    args.output.mkdir(parents=True, exist_ok=True)
    report_path = args.output / "comparison.json"
    report_path.unlink(missing_ok=True)
    source = BENCHMARK.read_text()
    setup, separator, _ = source.partition("    std::size_t queryChecksum{};")
    if not separator or source.count("int main() {") != 1:
        raise ValueError("Benchmark structure changed; review the probe before using it")
    probe = args.output / "route_probe.cpp"
    probe.write_text(setup.replace("int main() {", SERIALIZER + "\nint main() {") + QUERIES)
    routes = {}
    binaries = {"before": args.before.resolve(), "after": args.after.resolve()}
    libraries = {"before": args.before_library.resolve(), "after": args.after_library.resolve()}
    includes = {"before": args.before_include.resolve(), "after": args.after_include.resolve()}
    for name, library in libraries.items():
        executable = (args.output / f"route-probe-{name}").resolve()
        subprocess.run([
            args.compiler, "-O3", "-DNDEBUG", "-std=c++20",
            "-DBEYONDTHESTARS_HAS_GROUND=1", "-DBEYONDTHESTARS_HAS_AVOIDANCE=1",
            f"-I{includes[name]}", str(probe), str(library), "-ldl", "-o", str(executable),
        ], check=True, timeout=120)
        output = subprocess.run([str(executable)], check=True, capture_output=True, timeout=120)
        (args.output / f"routes-{name}.txt").write_bytes(output.stdout)
        routes[name] = output.stdout
    if routes["before"] != routes["after"]:
        raise ValueError("Native route data differs; inspect routes-before.txt and routes-after.txt")
    if args.routes_only:
        print(f"Native route data identical: {len(routes['before'])} bytes", flush=True)
        return
    samples = {name: [] for name in binaries}
    warmups = {name: metrics(binary) for name, binary in binaries.items()}
    reference = {key: warmups["before"][key] for key in INVARIANTS}
    if {key: warmups["after"][key] for key in INVARIANTS} != reference:
        raise ValueError("Benchmark invariants changed during warmup")
    for pair in range(args.rounds):
        for name in (("before", "after") if pair % 2 == 0 else ("after", "before")):
            sample = metrics(binaries[name])
            invariants = {key: sample[key] for key in INVARIANTS}
            if invariants != reference:
                raise ValueError(f"Benchmark invariants changed: {name}, pair {pair}")
            samples[name].append(sample)
            print(f"pair={pair + 1} {name} query_total_ms={sample['query_total_ms']}", flush=True)
    summaries = {}
    for name, runs in samples.items():
        values = [run["query_total_ms"] for run in runs]
        summaries[name] = {"min_ms": min(values), "median_ms": statistics.median(values),
                           "max_ms": max(values), "within_320_ms": sum(v <= 320 for v in values)}
    report = {
        "environment": platform.platform(),
        "compiler": subprocess.check_output([args.compiler, "--version"], text=True).splitlines()[0],
        "benchmark_source_sha256": digest(BENCHMARK),
        "binaries_sha256": {name: digest(binary) for name, binary in binaries.items()},
        "libraries_sha256": {name: digest(library) for name, library in libraries.items()},
        "route_cases": sum(line.startswith(b"case ") for line in routes["before"].splitlines()),
        "route_bytes": len(routes["before"]),
        "route_sha256": hashlib.sha256(routes["before"]).hexdigest(),
        "route_data_equal": True, "invariants": reference, "rounds": args.rounds,
        "warmups": warmups, "samples": samples, "summary": summaries,
        "median_reduction_percent": 100 * (1 - summaries["after"]["median_ms"]
                                               / summaries["before"]["median_ms"]),
        "checks": performance_checks(samples, args.baseline, args.maximum_regression_percent),
        "baseline_sha256": digest(args.baseline),
        "include_directories": {name: str(path) for name, path in includes.items()},
    }
    report_path.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(summaries, indent=2))
    if not report["checks"]["passed"]:
        raise SystemExit("; ".join(report["checks"]["errors"]))


if __name__ == "__main__":
    main()

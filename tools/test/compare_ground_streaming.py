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


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--before", type=Path, required=True)
    parser.add_argument("--after", type=Path, required=True)
    parser.add_argument("--before-library", type=Path, required=True)
    parser.add_argument("--after-library", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--rounds", type=int, default=8)
    parser.add_argument("--compiler", default="c++")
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
    for name, library in libraries.items():
        executable = (args.output / f"route-probe-{name}").resolve()
        subprocess.run([
            args.compiler, "-O3", "-DNDEBUG", "-std=c++20",
            "-DBEYONDTHESTARS_HAS_GROUND=1", "-DBEYONDTHESTARS_HAS_AVOIDANCE=1",
            f"-I{ROOT / 'native/include'}", str(probe), str(library), "-ldl", "-o", str(executable),
        ], check=True, timeout=120)
        output = subprocess.run([str(executable)], check=True, capture_output=True, timeout=120)
        (args.output / f"routes-{name}.txt").write_bytes(output.stdout)
        routes[name] = output.stdout
    if routes["before"] != routes["after"]:
        raise ValueError("Native route data differs; inspect routes-before.txt and routes-after.txt")
    if args.routes_only:
        print(f"Native route data identical: {len(routes['before'])} bytes", flush=True)
        return
    reference = None
    samples = {name: [] for name in binaries}
    warmups = {name: metrics(binary) for name, binary in binaries.items()}
    for pair in range(args.rounds):
        for name in (("before", "after") if pair % 2 == 0 else ("after", "before")):
            sample = metrics(binaries[name])
            invariants = {key: sample[key] for key in INVARIANTS}
            if reference is None:
                reference = invariants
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
    }
    report_path.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(summaries, indent=2))


if __name__ == "__main__":
    main()

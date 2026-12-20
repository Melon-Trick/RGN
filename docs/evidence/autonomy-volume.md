# Sparse Volume query and Robot measurements

The [Robot baseline](autonomy-baseline.md) identified Volume traversal as a frequent part of planning. The comparison below changes the native sparse tree from revision `32c50d3a7` while keeping the same instrumented drivers on both sides.

## What changed

Cell lookup and region traversal now share the scratch quota, exception mapping, work accounting and refusal precedence. Point lookup uses fixed storage. The builder additionally owns the retained memory limit. Those two distinct contracts keep their own checks.

A traversal starts with a query contained by the root and descends only into intersecting parents. Inside each parent, its three split planes determine the intersecting octants. A strict comparison excludes one half of an axis. A query touching the split keeps both halves. The mask is recomputed when a parent resumes, so each suspended frame retains the same size. This preserves the closed intersection rule, leaf order and work charged for every inspection.

With V inspected cells and M intersecting children, traversal costs O(V) plus callback work. The previous loop constructed a box for every inspected child. The new loop constructs M boxes and uses O(1) extra local space. The depth-dependent stack keeps its existing O(depth) cap. The three checks behind this decision are the public closed-boundary Volume contract, the independent full-leaf AABB intersection oracle and the paired measurements below.

## Linux Release

Use the Volume contract driver with GCC 13.3.0 under WSL and flags `-std=c++20 -O3 -DNDEBUG -g -fno-omit-frame-pointer`. The driver links the Volume and geometry sources. Each scene builds the tree, locates points, reconstructs cell bounds and classifies body envelopes. The three scenes contain empty space, obstacles and obstacles with missing coverage.

One warm-up per version preceded 21 alternating process pairs per workload. The table gives median and nearest-rank p95 in milliseconds, including process startup. CPU includes user and system time. All processes succeeded and produced identical counters and checksums for their workload.

| Workload | Wall before | Wall after | CPU before | CPU after | Faster pairs |
|---|---:|---:|---:|---:|---:|
| `profile 4 40000` | 461.12 / 472.18 | 240.33 / 284.28 | 458.23 / 472.86 | 236.64 / 279.94 | 21/21 |
| `profile 18` | 126.12 / 130.15 | 122.46 / 125.93 | 122.71 / 126.63 | 119.04 / 122.06 | 20/21 |

The first workload ran 480,000 query sequences. It charged 20,083,232 query credits, made 526,476 tracked query allocations, inspected 13,115,328 cells and offered 913,616 leaves. Each query inspects one root. Each expanded parent inspects eight children. These counts imply 12,635,328 child box constructions before and 2,013,032 after, including intersecting internal children. Peak tracked upstream storage was 72,896 bytes, retained storage 48,240 bytes and peak scratch 768 bytes in both builds. The second workload uses the original 200 queries per scene and spends a larger fraction of its time building geometry.

The [before](autonomy-volume-before.svg) and [after](autonomy-volume-after.svg) CPU FlameGraphs use a separate `profile 16 40000` run per version with `perf record --max-size=16M -e cpu-clock:u -F 199 --call-graph fp`. Fold the driver stacks with the pinned FlameGraph scripts and use period weight. There were 358 and 185 samples respectively. The inclusive traversal share moved from 63.41% to 38.92%, and the inclusive box construction share from 19.83% to 10.27%. These shares overlap. Both runs reported 80,332,928 query credits and checksum 12,333,243,200.

## Windows Release journey

The Robot session driver used MinGW GCC 13.1.0 at `-O3 -DNDEBUG`. Both versions linked the same session driver, kernel archive and force host, with their respective Volume object supplied first. Run `rgn.navigation-session-contracts robot-latency 5` in 21 alternating process pairs. Discard the first Ground and Volume journeys in each process. All 84 measured journeys per domain per version reached the expected terminal state and released authority.

Elapsed times start just before posting the mission event, after fixture construction. First command is measured before host submission. First motion requires a changed position in the observed host state. Release requires a settled physical owner. The host executes a simulation without real-time sleeps.

| Domain and version | First command, median / p95 ms | First motion, median / p95 ms | Release, median / p95 ms |
|---|---:|---:|---:|
| Ground before | 0.874 / 1.203 | 0.878 / 1.211 | 0.894 / 1.239 |
| Ground after | 0.889 / 1.121 | 0.893 / 1.132 | 0.909 / 1.166 |
| Volume before | 17.830 / 21.075 | 17.839 / 21.083 | 18.016 / 21.263 |
| Volume after | 15.128 / 18.677 | 15.137 / 18.689 | 15.319 / 18.948 |

The Volume median to first command fell by about 15%. Ground acts as a control with a 0.015 ms median increase and a lower p95. The fixture's tracked allocation count and peak bytes were identical per pair, 260 and 39,926 for Ground, 5,583 and 29,885 for Volume. Planning and execution credits matched the [original measurements](autonomy-baseline.md). These data cover the native simulation. Voyager and Java host latency remain separate measurements.

The targeted checks passed on Linux Debug (34 Volume, search, movement and Robot cases) and Windows Release (10 Volume and Robot cases). The query oracle compares the ordered results against a full leaf scan, including face, edge, corner and adjacent representable coordinates.

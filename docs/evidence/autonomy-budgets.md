# Attributing the cost of the first command

## Whole cubic bounds

The [six-profile harness](autonomy-profiles.md#shared-ground-and-simulated-execution) runs both configuration forms on a direct leg, a platform crossing and a shortcut trial. The native reference uses a Ground mesh and a force-driven box-body simulator. It has no JNI overhead. Search calls the generator, which prepares physical candidates and calls the host. A high inclusive search share alone cannot isolate any of those costs.

### CPU attribution

Linux x64 Debug on WSL, CPU clock at 399 Hz with frame pointers, `rgn.navigation-profile-contracts trips 8`, 288 trips per capture. The [original](autonomy-budget-ground.svg) and [optimized](autonomy-budget-ground-hull.svg) FlameGraphs use the same trip root. Percentages are inclusive / self, weighted by sample period. There were 1,802 and 1,407 process samples. Parent and child costs overlap.

| Frame | Original | Optimized |
| --- | ---: | ---: |
| Advance the plan | 93.5 / 0.0% | 91.5 / 0.0% |
| Expand movement search | 83.7 / 0.1% | 81.2 / 0.1% |
| Offer to validation | 82.9 / 0.2% | 79.6 / 0.4% |
| Prepare movement | 84.1 / 0.8% | 81.4 / 0.8% |
| Studio host validation | 59.4 / 0.3% | 60.6 / 0.5% |
| Cubic bounds | 56.7 / 4.1% | 49.3 / 4.6% |
| Interval blend | 37.0 / 6.5% | 23.1 / 5.7% |
| Interval product | 19.4 / 4.6% | 9.6 / 3.2% |

### Why the shortcut preserves the enclosure

The whole interval occurs during preparation and host validation. A cubic Bézier curve lies in the hull of its control points, as described by [Michigan Tech](https://pages.mtu.edu/~shene/COURSES/cs3621/NOTES/spline/Bezier/bezier-construct.html) and [MathWorld](https://mathworld.wolfram.com/BezierCurve.html). The implementation also has to enclose rounded evaluations. See the [interval inclusion property](https://www.boost.org/doc/libs/latest/libs/numeric/interval/doc/interval.htm) and [Goldberg on rounding and overflow](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html).

For a full normalized interval, the existing interval product and sum include each input because the two endpoint weights are possible. The existing interpolation then intersects the result with the input hull. Each general blend therefore returns exactly that hull when the arithmetic stays finite. Repeating this argument over the three levels gives the minimum and maximum of the four local control coordinates. For each eligible full query, the direct calculation removes six interval blend calls per axis, up to 18 per query. Both paths use constant time and stack for a cubic. No retained cache or allocation is added. Physical validation and the model credit are unchanged.

Coordinates beyond one quarter of the maximum finite double take the original path to preserve intermediate overflow behavior. Partial intervals always use the general computation. Outward translation to world coordinates and the exact declared endpoint union still run. The numerical test samples 160 deterministic trajectories at 101 positions each, including translated sites. For durations of at least one, a partial interval starting at the smallest positive double normalizes outward to the same lower endpoint. This exercises the original general path as an independent comparison for both corners. It passed before and after the optimization.

### Release timing

Windows x64 Release, 11 alternating process pairs using `trips 5`. Each process runs 180 trips, discarding the first pair for each profile and route for latency statistics. There are 528 retained observations per route and binary. The original binary used revision `2a9dd2f42`. The time origin is immediately before opening the plan, after shared profile and scene creation. The first movement is observed at the simulated actuator. All numbers below are median / p95 in microseconds.

| Route | Version | Planning | First command | First movement | Observed release |
| --- | --- | ---: | ---: | ---: | ---: |
| Direct | Original | 311 / 525 | 328 / 552 | 334 / 560 | 353 / 592 |
| Direct | Optimized | 158 / 272 | 171 / 290 | 176 / 296 | 191 / 320 |
| Platform | Original | 7,782 / 10,425 | 7,860 / 10,594 | 7,873 / 10,642 | 8,052 / 10,820 |
| Platform | Optimized | 4,786 / 6,402 | 4,867 / 6,479 | 4,879 / 6,491 | 5,035 / 6,685 |
| Shortcut | Original | 2,146 / 3,114 | 2,235 / 3,206 | 2,243 / 3,217 | 2,346 / 3,394 |
| Shortcut | Optimized | 1,185 / 1,750 | 1,259 / 1,882 | 1,266 / 1,895 | 1,368 / 2,044 |

Median paired first-command reductions were 46.79%, 38.20% and 44.09% respectively. All 11 pairs improved for each route. Median whole-process CPU including warm-up dropped from 640.6 to 406.2 ms. All 1,980 trips per binary arrived and released authority. Every retained row matched the original allocation count, PMR peak and live bytes, command count, smoothing trials, reported velocity variation and work by stage. The [profile report](autonomy-profiles.md#shared-ground-and-simulated-execution) lists those ranges. The separate zero-path-cap test still refuses publication.

The experiment covers the existing simulated host. It cannot predict a speedup for Voyager or establish a benefit from batching. No callback boundary, budget policy, JNI code or subdivision order changed.

Windows x64 Release and Linux x64 Debug on WSL each passed 18 native categories (movement, graphs, destinations and presets) and 11 checked-JNI categories covering Ground, profile composition and movement sources against the relinked kernel.

## Scalar Java boundary

The synthetic host isolates two variables. Each of two expansions offers F prebuilt transitions of distinct durations for the same leg. Each validation requests B fixed, independent cubic bounds. A* selects two one-second legs, cost 6. The driver integrates acceleration from references at 0.25 s steps and checks the released observation against the final state within 1e-12 along the travel axis. There is no mesh build, smoothing pass, live collision engine or Voyager data in this test.

Reproduce with JDK 25, the binding contract classes and `rgn.MovementBoundaryBenchmark <absolute-library> F B ARRIVE 150`. Use `BLOCK`, `FAULT` or `EXHAUST` for the negative controls at 16 × 8. The runtime is revision `1123d90b4`. Windows x64 Release, `-Xbatch -XX:TieredStopAtLevel=1`, five processes per case in alternating order. Discard the first 30 of 150 attempts per process. Each row represents 600 attempts. Context and profile creation precede the timer. Times are median / nearest-rank p95 in microseconds.

| F × B | Open | Advance | Admission and driver setup | First command | First observed movement | Arrival |
|---|---:|---:|---:|---:|---:|---:|
| 1 × 1 | 123 / 204 | 488 / 844 | 38 / 69 | 720 / 1,181 | 896 / 1,492 | 2,006 / 3,353 |
| 16 × 1 | 132 / 226 | 2,145 / 3,057 | 47 / 84 | 2,420 / 3,438 | 2,623 / 3,657 | 3,779 / 5,385 |
| 16 × 8 | 139 / 215 | 4,245 / 6,139 | 54 / 93 | 4,532 / 6,477 | 4,766 / 6,734 | 6,004 / 8,315 |
| Block | 129 / 293 | 1,983 / 2,972 | — | — | — | — |
| Fault | 101 / 271 | 278 / 585 | — | — | — | — |
| Exhaust | 114 / 304 | 305 / 681 | — | — | — | — |

Advance splits into four disjoint durations. Offers include Java enumeration, JNI conversion and native candidate processing with nested host validation subtracted. Bounds include conversion and checking the returned corners. Host covers the rest of the validator. Residual includes search, state lookup, sequence preparation outside offers and the report transfer. These medians are computed independently. Neither the offer time nor the residual measures pure JNI overhead.

| Case | Offers | Bounds | Host | Residual | Offers / validations / bounds in advance |
|---|---:|---:|---:|---:|---:|
| 1 × 1 | 100 / 190 | 39 / 67 | 0.5 / 6.0 | 344 / 569 | 2 / 4 / 4 |
| 16 × 1 | 1,401 / 1,983 | 287 / 445 | 2.5 / 3.5 | 434 / 707 | 32 / 34 / 34 |
| 16 × 8 | 1,467 / 2,197 | 2,266 / 3,197 | 2.8 / 4.1 | 471 / 815 | 32 / 34 / 272 |
| Block | 763 / 1,169 | 1,060 / 1,558 | 1.3 / 2.0 | 123 / 285 | 16 / 16 / 128 |
| Fault | 108 / 204 | 72 / 145 | 2.9 / 5.3 | 85 / 299 | 2 / 2 / 8 |
| Exhaust | 105 / 207 | 81 / 175 | 4.1 / 10.1 | 101 / 351 | 2 / 2 / 9 |

| Case | Planning credits | Peak / resident bytes reported by plan | Median Java bytes allocated | Mean thread CPU µs |
|---|---:|---:|---:|---:|
| 1 × 1 | 121 | 960 / 592 | 228,536 | 1,953 |
| 16 × 1 | 601 | 1,024 / 592 | 265,256 | 3,854 |
| 16 × 8 | 1,077 | 1,024 / 592 | 312,416 | 6,068 |
| Block | 467 | 256 / 0 | 43,400 | 2,188 |
| Fault | 59 | 288 / 0 | 7,048 | 365 |
| Exhaust | 59 | 288 / 0 | 7,088 | 391 |

Thread counters cover opening through arrival or failure, before printing and close. Windows CPU accounting is coarse, especially for short failures. All 1,800 retained journeys arrived, with one additional validation each after planning. All 600 blocked searches exhausted the first expansion and returned no path. All 600 faults preserved the original exception. All 600 credit overruns returned work limit. Both early exits stopped the producer on offer two. The ninth query on exhaustion probed the latched failure. Checked JNI reproduced the three negative cases and the smallest and largest successes on Windows and Linux.

The [scalar FlameGraph](autonomy-budgets-jni-scalar.svg) covers 850 attempts of 16 × 8 with the extra argument `quiet`, Linux x64 Debug on WSL, JDK 25 with frame pointers, CPU clock at 399 Hz, 2,954 process samples. Within stacks rooted at a JNI export, advance accounted for 75.2% inclusive / 0.0% self, offer 61.3 / 0.0%, bounds 39.6 / 0.5%, cubic enclosure 9.4 / 1.1%, field lookup 18.8 / 1.8% and class lookup 13.0 / 0.8%. These shares overlap. At fixed fan-out the 238 extra planning queries add about 1.98 ms to median bounds time. This makes independent bounds the first candidate for a bounded transfer. Adaptive checks still need the scalar path.

## Native interval batches

The [C++ contract](../cpp/world/README.md#query-independent-trajectory-bounds) borrows caller storage. Windows Release and Linux Debug passed all six movement categories. The resource test compares both corners exactly for out-of-order, zero-width, overlapping and full intervals. An empty span does no work. Invalid time and exhaustion after two successful queries both publish a prefix of two, spend four credits and propagate through preparation even when the validator returns ready.

`rgn.movement-contracts scalar` and `grouped` exercise 160 preparations × 256 repeats × 8 fixed intervals. Both versions returned the same width checksum `0x1.3380000000001p+18` and used 655,360 query credits. Linux Debug at 399 Hz recorded 261 and 266 samples. Cubic bounds accounted for 87.4% inclusive / 9.6% self in the [scalar loop](autonomy-budget-bounds-scalar.svg) and 87.2 / 10.5% in the [batch](autonomy-budget-bounds-grouped.svg).

Windows Release wall time including startup, 11 alternating pairs after a warm-up pair, median / nearest-rank p95 was 130.3 / 139.8 ms scalar and 133.4 / 145.8 ms grouped. Median paired ratio was 1.035. There is no native speedup. The grouped case writes all eight results before use. No native validator switches to this path automatically. The intended saving is fewer language crossings for a host that already needs all eight results.

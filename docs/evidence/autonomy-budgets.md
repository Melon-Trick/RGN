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

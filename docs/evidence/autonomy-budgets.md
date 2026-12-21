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

## Java batch comparison

The [reusable Java buffer](../java/world/README.md#query-independent-trajectory-bounds) calls the C++ prefix operation on up to 16 intervals at a time. One call accepts any number up to the configured capacity. Region copies avoid holding pinned Java storage across a model callback. The host chooses each batch and still owns adaptive subdivision. The underlying model performs the same queries. Returned Java boxes are copied on access.

Repeat the scalar benchmark above with 90 attempts per JVM and `-Drgn.benchmark.batch=false` or `true`. The two sides use the same JNI revision 135 and absolute library path. Windows x64 Release, JDK 25 with the same compiler flags. Seven alternating pairs per case, discarding the first 20 attempts per process. Each cell shows scalar → batch, median/p95 in µs across 490 attempts per mode. Paired gains compare per-process medians for the first command, or advance where there is no command. Negative controls use 16 × 8. Cancel advances one expansion and then cancels. Its timing excludes the cancellation call.

| F × B | Bounds | Advance | Command | Movement | Arrival | Paired gain (wins) |
|---|---:|---:|---:|---:|---:|---:|
| 16 × 1 | 293/473 → 215/333 | 2200/3487 → 2177/3267 | 2470/3853 → 2463/3641 | 2679/4190 → 2692/4007 | 3964/7340 → 4008/6795 | 3.0% (4/7) |
| 4 × 8 | 675/1110 → 342/570 | 1493/2496 → 1144/1895 | 1780/2853 → 1392/2233 | 1991/3275 → 1610/2577 | 3343/6753 → 2927/5825 | 23.0% (7/7) |
| 16 × 8 | 2268/3036 → 1150/1729 | 4267/5762 → 3119/4692 | 4539/6031 → 3409/5093 | 4765/6353 → 3650/5410 | 6146/9917 → 4946/8711 | 27.0% (7/7) |
| 16 × 24 | 6929/9485 → 3278/4396 | 9093/12502 → 5428/7090 | 9402/12842 → 5710/7470 | 9633/13069 → 5949/7801 | 11243/19814 → 7461/10851 | 39.0% (7/7) |
| Block | 1043/1444 → 536/822 | 1948/2759 → 1451/2250 | — | — | — | 26.5% (7/7) |
| Fault | 73/203 → 42/167 | 284/719 → 248/599 | — | — | — | 11.5% (6/7) |
| Exhaust | 77/186 → 44/141 | 277/718 → 231/748 | — | — | — | 15.6% (7/7) |
| Cancel | 1039/1558 → 507/793 | 1962/2935 → 1413/2118 | — | — | — | 28.3% (7/7) |

| Case | Credits | Plan peak / live bytes | Mean thread CPU µs | Median allocated Java bytes | Offers / validations / bounds in advance |
|---|---:|---:|---:|---:|---:|
| 16 × 1 | 601 | 1024 / 592 | 4305 → 3795 | 265256 → 264696 | 32 / 34 / 34 |
| 4 × 8 | 357 | 960 / 592 | 3316 → 2902 | 250664 → 247408 | 8 / 10 / 80 |
| 16 × 8 | 1077 | 1024 / 592 | 6186 → 4974 | 312416 → 302056 | 32 / 34 / 272 |
| 16 × 24 | 2165 | 1024 / 592 | 11065 → 7398 | 419936 → 387176 | 32 / 34 / 816 |
| Block | 467 | 256 / 0 | 1945 → 1499 | 43400 → 38664 | 16 / 16 / 128 |
| Fault | 59 | 288 / 0 | 383 → 446 | 7048 → 6752 | 2 / 2 / 8 |
| Exhaust | 59 | 288 / 0 | 383 → 319 | 7088 → 6792 | 2 / 2 / 9 |
| Cancel | 504 | 1024 / 848 | 1849 → 1499 | 46160 → 41424 | 16 / 16 / 128 |

The peak and live values describe the advance report, before admission or cancellation. The allocation counter excludes the reusable buffer, which has 64 bytes of array payload at one interval, 512 at eight and 1,536 at 24. Across both modes, 3,920 retained journeys reached the observed goal. The other 3,920 attempts ended in the four requested controls. Invariant checks covered work, reported memory, counts, stops and the accumulated width checksum. Each success checked the begin command against the observation, the first advance to x = 0.25, the sequence cost and duration, and observed release. Eight and 24 intervals improved every paired first-command median. One interval won only four pairs and the median first movement was slightly slower. Prefer scalar queries for a single box. Failure timing has noisy tails, including a higher work-limit p95 for the batch.

At 16 × 8, median advance outside the bounds loop remained similar. Offer time went from 1,483 to 1,463 µs, remaining host validation from 3 to 3 µs and residual from 474 to 477 µs. Open was 141 → 139 µs and admission with driver setup 52 → 52 µs. Planning used 34 JNI bounds calls in place of 272, with 272 physical queries in both cases.

Linux x64 Debug on WSL, same 850-attempt capture procedure as the baseline. The [single](autonomy-budgets-jni-single.svg) and [batch](autonomy-budgets-jni-batch.svg) profiles recorded 2,854 and 2,979 process samples. Within JNI stacks, bounds dropped from 41.9% inclusive / 0.6% self to 29.9 / 0.3%. Cubic computation accounted for 9.6 / 1.2% on both. Field lookup went from 18.8 / 1.9% to 22.4 / 2.1%. Total weighted time under JNI was slightly higher in the Debug batch capture. The Release paired measurements support the speed claim for the synthetic workloads only.

Windows x64 Release and Linux x64 Debug passed the five trajectory and five movement-source categories with checked JNI. Each platform also compared both modes on all eight cases with checked JNI and verified 489 exports. A separate 35-interval check compared every corner exactly, with reversed request order, overlapping time windows and zero-width intervals. Invalid input and credit exhaustion at index 17 preserved the first 17 results and hid the previous suffix across a transfer block boundary. Wrong-thread and expired borrows failed before native queries. Cancellation after one expansion produced no sequence or additional validation. A stopped producer made no third offer after a fault or credit failure.

## Cooperative planning frames

The [native API](../cpp/navigation/README.md#schedule-a-planning-frame) adds a time limit to step scheduling. The same solver, grant and allocator survive the frame boundary. Initial search and repair include candidate checks. Validation covers final path preparation, including assembly and any partial-route selection. The resource report uses the owner grant and, where available, its upstream quota. Nothing allocates a fixed percentage of a grant to an idle stage.

Windows x64 Release and Linux x64 Debug on WSL each passed 13 targeted categories. These cover Ground and Volume, direct and detour routes, the three incremental strategies, cancellation, ownership, authority, resource limits, profiles and partial routes. One-step frames distinguish a complete wall from a paused search. Reopening the graph restores observed arrival. A host solver delayed by 6 ms against a 2 ms budget retains its answer without publishing. A zero-duration frame stays paused. The next frame validates with no further solver credits. An exact work grant succeeds and one fewer credit cannot publish. A direct quota resource matches the reported limit, live bytes and peak.

The six-profile Ground benchmark compared the pre-change binary at `074c54cce` running `trips 5` with `frames 5` using 64 steps and 2 ms per frame. The test immediately starts the next frame, with no simulated idle time between frames. Windows x64 Release, 11 alternating process pairs, 528 retained attempts per route and mode after warm-up. All 1,980 attempts per mode reached observed release. Every retained row matched for allocation count, peak and live bytes, commands, smoothing attempts, velocity variation and work by stage. The profile contract separately checks the actual command kinds and velocities. Values below are median / p95 in microseconds.

| Route | Mode | Planning | Command | First movement | Arrival |
|---|---|---:|---:|---:|---:|
| Direct | Original | 113 / 126 | 119 / 134 | 122 / 137 | 133 / 150 |
| Direct | Timed | 114 / 157 | 121 / 164 | 123 / 168 | 134 / 184 |
| Platform | Original | 3249 / 3853 | 3290 / 3910 | 3293 / 3915 | 3401 / 4086 |
| Platform | Timed | 3299 / 3829 | 3341 / 3874 | 3344 / 3878 | 3456 / 4000 |
| Shortcut | Original | 853 / 1043 | 895 / 1091 | 898 / 1101 | 968 / 1183 |
| Shortcut | Timed | 861 / 979 | 902 / 1030 | 905 / 1033 | 977 / 1132 |

Paired median first-command overhead was 1.02%, 1.33% and 1.03%. Process CPU was 281.2 / 296.9 ms for both modes. Short runs have noticeable tail noise. The purpose is to yield control between steps. A single expensive callback or final validation may overrun.

Linux Debug at 399 Hz, 288 trips per capture, [before](autonomy-frame-before.svg) and [timed](autonomy-frame-after.svg), 1,118 and 1,137 process samples. Within trip stacks, advance was 92.2 / 0.0% and 93.8 / 0.0% inclusive / self. Movement expansion was 82.1 / 0.0% and 84.6 / 0.0%. Cubic bounds accounted for 50.2 / 5.4% and 52.8 / 5.6%. The scheduler adds clock reads and avoids rerunning a completed search after a yield. It saves no physical queries.

## Timed JNI frames

The [Java frame API](../java/navigation/README.md#schedule-a-planning-frame) returns the existing owner report and the native counters together. JNI revision 136 has 491 verified exports on Windows x64 Release and Linux x64 Debug on WSL. Both platforms passed five public plan and five public session categories under checked JNI. Static tests use A* and Dijkstra. Session tests cover LPA*, D* Lite and D* through a committed repair, admission and observed arrival. A zero allowance does no validation. Cancellation retains the last Java-owned work grant and permits no further steps.

Use the same eight cases as the batch comparison, always with `-Drgn.benchmark.batch=true`. Compare `-Drgn.benchmark.frame=false` and `true` for step-only → timed. The timer allowance of one second isolates reporting overhead on these short attempts. It is not a recommended frame duration. Five alternating Windows process pairs per case, 90 attempts per JVM, first 20 discarded. Each mode retained 350 attempts per case, including 1,400 successful arrivals and 1,400 negative controls. Median/p95 in µs. Paired gain refers to first command or advance when no command is issued. Negative values mean overhead.

| F × B | Bounds | Advance | Command | Movement | Arrival | Paired gain (wins) |
|---|---:|---:|---:|---:|---:|---:|
| 16 × 1 | 171/254 → 170/211 | 1677/2489 → 1689/2156 | 1874/2767 → 1858/2379 | 2031/2944 → 2000/2533 | 2973/5687 → 2897/4844 | 0.8% (3/5) |
| 4 × 8 | 275/378 → 282/431 | 874/1270 → 931/1420 | 1044/1520 → 1108/1641 | 1190/1708 → 1253/1806 | 2116/4082 → 2191/4368 | -4.5% (0/5) |
| 16 × 8 | 919/1164 → 931/1274 | 2413/3135 → 2503/3468 | 2578/3301 → 2695/3674 | 2724/3479 → 2853/3836 | 3656/7067 → 3863/7686 | -3.6% (0/5) |
| 16 × 24 | 2509/2792 → 2509/2808 | 3991/4486 → 4022/4585 | 4159/4683 → 4184/4838 | 4303/4860 → 4328/4988 | 5306/7714 → 5309/7828 | -0.5% (0/5) |
| Block | 421/561 → 418/570 | 1092/1486 → 1094/1509 | — | — | — | -0.2% (2/5) |
| Fault | 34/101 → 33/117 | 190/465 → 192/476 | — | — | — | -0.6% (1/5) |
| Exhaust | 37/78 → 36/61 | 186/551 → 194/544 | — | — | — | -3.7% (0/5) |
| Cancel | 419/553 → 419/565 | 1104/1510 → 1113/1566 | — | — | — | -1.1% (2/5) |

| Case | Credits | Plan peak / live bytes | Mean thread CPU µs | Median allocated Java bytes | Offers / validations / bounds in advance |
|---|---:|---:|---:|---:|---:|
| 16 × 1 | 601 | 1024 / 592 | 3080 → 2812 | 264696 → 265456 | 32 / 34 / 34 |
| 4 × 8 | 357 | 960 / 592 | 1964 → 2143 | 247408 → 248168 | 8 / 10 / 80 |
| 16 × 8 | 1077 | 1024 / 592 | 3438 → 3795 | 302056 → 302816 | 32 / 34 / 272 |
| 16 × 24 | 2165 | 1024 / 592 | 5312 → 5000 | 387176 → 387936 | 32 / 34 / 816 |
| Block | 467 | 256 / 0 | 1295 → 982 | 38664 → 38976 | 16 / 16 / 128 |
| Fault | 59 | 288 / 0 | 179 → 312 | 6752 → 7064 | 2 / 2 / 8 |
| Exhaust | 59 | 288 / 0 | 268 → 179 | 6792 → 7104 | 2 / 2 / 9 |
| Cancel | 504 | 1024 / 848 | 1027 → 1161 | 41424 → 41736 | 16 / 16 / 128 |

Both platforms matched all eight sets of counts, work, plan bytes, width checksums and terminal assertions with checked JNI. The effect of timed scheduling on paired first-command medians ranged from 0.8% faster to 4.5% slower. Java allocations include the extra typed report and the benchmark limits. They increased by 760 bytes for successful journeys and 312 for negative controls. At 16 × 8, median open, offers excluding validator, other validation, residual planning and admission were 88, 1147, 2, 343 and 31 µs before and 102, 1168, 2, 393 and 34 µs with timing. Short failure CPU figures are especially noisy on this clock.

The [previous binding](autonomy-frame-java-before.svg) and [timed binding](autonomy-frame-java-after.svg) used the same 850-attempt 16 × 8 workload on Linux Debug at 399 Hz with 1,609 and 1,786 process samples. Within JNI stacks, advance accounted for 72.7 / 0.0% and 71.2 / 0.0% inclusive / self, offers 60.3 / 0.1% and 57.9 / 0.0%, batched bounds 31.9 / 0.4% and 31.5 / 0.5%. The timed option makes work visible and interruptible at safe boundaries. Keep step-only scheduling where a deadline and the extra report are unnecessary.

## Regional load baseline

The existing Windows Release `profile-streaming` harness completed Ground and Volume journeys at 12, 32 and 128 windows. At these lengths, Ground loads consumed 6,389,538 / 7,744,224, 17,501,778 / 21,191,744 and 70,840,530 / 85,739,840 credits respectively. The corresponding Volume figures were 12,190 / 378,691, 33,390 / 1,014,711 and 135,150 / 4,067,607. Peak physical bytes remained 93,896 on Ground and 11,960 in Volume. A single 12-window diagnostic run spent 45.1 ms in the Ground provider inside 112.6 ms of preparation. Volume used 0.32 ms inside 10.5 ms. These are aggregate timings over a route, not per-frame latency estimates. Credits and wall time have different distributions. Timing the local plan alone cannot cap the cost of acquiring a window.

### Timed regional refinement

On Windows x64 Release and Linux x64 Debug, five native categories (Ground,
Volume, refusals, revision changes and route refusals) and all five checked
JNI regional plan categories passed. A zero-duration slice holds the lease
without expanding, transferring ownership or consuming new credits. A stale
selection still releases it. A one-step slice can resume through ordinary
advance. Java can now finish the original refinement through advanceFrame,
including no path and missing detail. Acquisition by an explicit call to
refine occurs before the plan exists and is outside that plan's slice.

Linux Debug, perf at 399 Hz with frame pointers. Twenty four-window Ground
repairs yielded 1,784 samples [before](autonomy-frame-repair-before.svg) and
1,728 [with mixed timed and ordinary calls](autonomy-frame-repair-after.svg).
Expansion accounted for 71.1% and 68.0% of sampled weight within the route.
Forty-five repetitions of the five Java repair checks yielded 513 samples
[before](autonomy-frame-repair-java-before.svg) and 520
[after](autonomy-frame-repair-java-after.svg). World revision checks remained
near 25% of JNI weight. These are diagnostic runs with additional checks in
the second variant. They do not measure a speedup.

## Robot planning polls

The [native opt-in](../cpp/missions/regional.md#limit-planning-time-per-poll)
shares one allowance across lookup, provider, local plan and final validation.
Each elapsed interval and credit delta enters the report once. Time remains
cooperative. The grant and quota stay hard limits. The clock excludes actuator
calls and receipt handling. The original constructor runs without a timer.

Twenty-one native categories passed on Windows x64 Release and Linux x64 Debug.
Ground and Volume each delayed load 1 and load 3 by 40 ms with a 20 ms allowance.
The delayed poll retained the detail, used zero solver steps and issued no
command or permit. All four traces matched the manual three-window traversal,
with five loads each. The tests also exercise timed stopped restart after an
edit, a one-step local session, invalid fixed durations, refusal, cancellation,
lost receipts, isolation and replay.

Windows Release, three warmups and 21 alternating triples, three windows.
Each cell gives median / nearest-rank p95 in milliseconds. Before is the
pre-refinement build. Off and on use the same new binary, with the latter
requesting 20 ms per planning poll. The measured trials add no forced sleeps.

| Domain | Mode | First command | First observed motion | Completion |
|---|---|---:|---:|---:|
| Ground | Before | 19.073 / 19.318 | 19.080 / 19.324 | 24.447 / 24.843 |
| Ground | Off | 18.794 / 19.275 | 18.802 / 19.283 | 24.111 / 24.597 |
| Ground | On | 18.896 / 19.208 | 18.904 / 19.216 | 24.264 / 24.699 |
| Volume | Before | 1.645 / 1.732 | 1.647 / 1.734 | 2.424 / 2.535 |
| Volume | Off | 1.620 / 1.703 | 1.621 / 1.704 | 2.390 / 2.471 |
| Volume | On | 1.640 / 1.747 | 1.642 / 1.749 | 2.406 / 2.525 |

All 126 retained trips arrived. Paired median first-command changes with
timing enabled versus before were -0.6% and +0.4%, within run variation.
Combined process CPU median was 31.25 ms for each mode, including startup
and both routes. Windows process accounting is too coarse here for a speed claim.
The retained frame adds 168 bytes per attempt even when disabled. Peak bytes
rose from 101,441 to 101,609 on Ground and from 19,505 to 19,673 in Volume.
Allocation counts stayed at 772 and 1,834, peak window residence at 48,800
and 2,272 bytes, planning work at 1,692,602 and 92,055, execution work at
238 and 427, commands at 24 and 51, and confirmed transfers at two each.

Linux Debug, 32 repetitions of each route at 399 Hz, frame pointers.
The [original](autonomy-frame-robot-before.svg) and
[timed](autonomy-frame-robot-after.svg) captures contained 1,833 and 1,853
process samples. Within the route the physical refinement took 91.6% and
92.5% inclusive, below 0.1% self. Expansion took 66.8% and 68.2% inclusive,
and cubic bounds took 15.0% and 15.5% inclusive, 2.5% self in both.

### Scheduling and transfer decisions

A fixed expansion count cannot predict a host callback's duration. A timer
around one complete solve would only reveal overruns after publication.
The existing owners instead check a monotonic clock between indivisible units
of work, retaining results across polls. This preserves simulation time and
the cumulative grant. Compare [Detour's sliced query and finalization](https://recastnav.com/classdtNavMeshQuery.html),
[OMPL termination conditions](https://ompl.kavrakilab.org/plannerTerminationConditions.html)
and the [C++ steady clock](https://eel.is/c%2B%2Bdraft/time.clock.steady).

Only group independently requested bounds. A speculative batch can perform
work after rejection and change the observed prefix. A caller-owned span
keeps native storage bounded. Java array regions avoid pinning during callbacks.
See the [C++ Core Guidelines on ranges](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-range),
[Box2D early termination](https://box2d.org/documentation/group__tree.html),
[JNI region calls](https://developer.android.com/ndk/guides/jni-tips#region_calls)
and [JNI exception handling](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html).

### Java Robot frames

The [Java opt-in](../java/missions/regional.md#limit-planning-time-per-poll)
uses the same native poll. JNI revision 137 keeps the 491 exports unchanged.
The new record components require the matching native library. Old constructor
signatures are available. The binding projects a frame when reading navigation.
The timed path retains the last measurement across later movement ticks.

Each platform passed 23 checked JNI categories (five regional Robot, thirteen
mission Robot and five regional plan). All three detail kinds delayed a
provider by 40 ms with a 20 ms slice. The timed poll reported acquisition,
zero steps and no command. Validation counts, peak residence and every
effect matched the explicit run. A local one-step session matched the
explicit trace. Cross-language checks matched 18 commands and receipts,
54 regional commands and observations, and 14,344 bytes of replay input.
The replay check used the standard deterministic, untimed fixture. A wall
clock cutoff can change the poll of publication between runs.

Windows x64 Release, JDK 25, fixed library path, tier 1, synchronous
compilation. Nine alternating pairs of JVMs, ten warmup trips and twenty
retained trips per kind and mode per JVM. All 1,080 retained trips arrived.
Reported times are median / nearest-rank p95 milliseconds, CPU is the mean
Java thread CPU for the whole trip. Bytes are median thread allocations.

| Detail | Timer | First command | First observed motion | Completion | CPU ms | Bytes |
|---|---|---:|---:|---:|---:|---:|
| Declared | Off | 1.668 / 4.373 | 1.768 / 4.470 | 9.444 / 12.681 | 9.64 | 255856 |
| Declared | On | 1.704 / 4.544 | 1.806 / 4.745 | 9.487 / 12.782 | 10.50 | 258600 |
| Ground | Off | 4.626 / 9.827 | 4.724 / 9.926 | 11.583 / 16.746 | 11.98 | 262240 |
| Ground | On | 4.670 / 9.002 | 4.776 / 9.115 | 11.580 / 16.640 | 11.81 | 264168 |
| Volume | Off | 1.647 / 2.124 | 1.743 / 2.229 | 6.998 / 7.937 | 6.68 | 182008 |
| Volume | On | 1.689 / 2.264 | 1.789 / 2.368 | 7.085 / 7.974 | 5.90 | 183936 |

Paired median changes to first command were +3.55%, +2.01% and +3.00%.
The optional timer buys scheduling control. The fixture reads navigation at
handoffs and settlement. Additional projections can increase allocation.
Validation counts stayed at 29, 104 and 23, effects at 81, 54 and 54, and
peak window residence at 2,368, 3,552 and 480 bytes respectively.

Linux Debug, 399 Hz with frame pointers, five warmup and 45 measured trips
per kind. The [baseline](autonomy-frame-robot-java-before.svg) recorded 943
process samples and the [timed build](autonomy-frame-robot-java-after.svg)
876. Within JNI stacks, the journey tick entry took 67.7% and 70.6%
inclusive, below 0.1% self. Field lookup took 19.3% and 17.9% inclusive,
2.1% and 1.9% self. These samples include JNI setup and reporting.

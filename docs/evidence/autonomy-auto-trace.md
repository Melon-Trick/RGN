# Recording automatic Robot targets

A Voyager capture should observe the integration that actually runs. Previously, a Java host had to replace its automatic target with a command loop to record a journey. The [C++ writer](../cpp/missions/replay.md) now observes the existing decision and receipt calls. The [Java facade](../java/missions/replay.md) passes the writer and bounded event bytes into that same path. There is one submission or reconciliation per eligible tick. Capture never grants additional motion or retries a failed command.

The alternative of wrapping only the target misses waits and the decision budget. A separate delivery loop can grant different work on receipt. We kept the [existing format and clock assumptions](autonomy-replay.md). A recording describes observable inputs, decisions and receipts. Offline verification has no target and cannot establish how a real device responds to a different command. An exhausted pre-dispatch grant marks a gap because the manual reader cannot replay that gate.

## Equivalence

Windows x64 Release and Linux x64 Debug under WSL each passed 15 native and nine checked JNI categories. The four [control loss cases](autonomy-faults.md) cover a lost response, stale world, refused begin and takeover. Native manual and automatic recordings match byte for byte with the same grants, including cancellation events and receipt reconciliation. A one-byte destination fails capture without changing any of the four physical sequences. Java replays automatic and manual recordings independently. Its explicit driver can issue fresh receipt grants, so byte identity across those two drivers is not required.

The [discrete](autonomy-discrete.md), [differential](autonomy-differential.md) and [mixed](autonomy-mixed.md) pilots matched 136, 99 and 112 effect rows across languages per platform. The Java fixtures share one delivery comparison and check both planning and live validation counts separately. The discrete and differential native pilots additionally compare recorded bytes. Five native flight recordings replayed in both languages and the standard 18 commands and receipts still matched. These are simulated hosts.

## Automatic dispatch cost

Baseline `c91b04870`, native `db05a2bae`, Java `d29dda8d6`. The [discrete course](autonomy-discrete.md) uses four starting headings and two preflight refusals. Each arrival has 34 effects and 24 validation calls. Each refusal has ten checks and zero effects. No regenerated topology, smoothing, disk I/O, offline replay or Java byte extraction is timed.

Windows x64 Release used seven blocks reversing process order on alternate blocks, copying each executable or library to the same absolute path. B is the previous automatic path, D is the updated default and R enables automatic recording. Each elapsed cell gives median / p95, measured from opening an already configured journey through first dispatch, first positive observation time or settlement. Missing times indicate refusal. Each mode reached 2,800 of 4,200 native destinations and 420 of 630 Java destinations after warmup. All other runs were expected refusals.

Native C++ ran 120 trips per case and process with 20 warmups discarded. Times are microseconds across 700 trips per cell. Process CPU including warmup and setup was 46.875 / 62.5 ms for B and 62.5 / 62.5 ms for D and R. This counter changes in large steps. Across successful cases, recording adds about 7 microseconds to median settlement over D. The small default-path differences are within the observed timing spread.

| Case | Mode | Command | Motion | End | Allocations | Peak bytes | Work |
|---:|:---:|---:|---:|---:|---:|---:|---:|
| 1 | B | 36.9/42.5 | 38.5/44.6 | 81.6/91.2 | 64 | 8137 | 612 |
| 1 | D | 37.2/44.7 | 38.7/47.1 | 82.1/96.2 | 64 | 8137 | 612 |
| 1 | R | 38.0/44.1 | 39.7/46.3 | 89.0/98.7 | 64 | 8137 | 612 |
| 2 | B | 36.8/42.6 | 38.3/44.5 | 81.3/90.6 | 64 | 8137 | 612 |
| 2 | D | 37.2/43.7 | 38.7/45.8 | 82.1/92.9 | 64 | 8137 | 612 |
| 2 | R | 37.8/42.9 | 39.6/44.8 | 88.7/98.1 | 64 | 8137 | 612 |
| 3 | B | 36.7/43.1 | 38.3/44.7 | 81.3/93.3 | 64 | 8137 | 612 |
| 3 | D | 37.1/42.5 | 38.6/44.5 | 81.9/89.1 | 64 | 8137 | 612 |
| 3 | R | 37.8/42.6 | 39.6/44.7 | 88.65/97.6 | 64 | 8137 | 612 |
| 4 | B | 36.6/41.7 | 38.1/43.3 | 81.0/89.3 | 64 | 8137 | 612 |
| 4 | D | 37.1/43.9 | 38.6/45.5 | 81.95/92.5 | 64 | 8137 | 612 |
| 4 | R | 37.8/48.7 | 39.5/50.7 | 88.6/107.4 | 64 | 8137 | 612 |
| 5 | B | - | - | 21.8/32.6 | 55 | 6089 | 348 |
| 5 | D | - | - | 21.9/22.9 | 55 | 6089 | 348 |
| 5 | R | - | - | 22.2/33.3 | 55 | 6089 | 348 |
| 6 | B | - | - | 21.1/31.6 | 54 | 6089 | 334 |
| 6 | D | - | - | 21.5/32.8 | 54 | 6089 | 334 |
| 6 | R | - | - | 21.6/32.3 | 54 | 6089 | 334 |

JDK 25 with batch compilation and tier 1 ran 21 trips per case and JVM with six warmups discarded. Elapsed times and mean calling-thread CPU are milliseconds across 105 trips per cell. The first JVM case has a wider tail. Recording adds 408 median allocated Java bytes. Timing differences are small relative to JVM variation. Native recorder storage is separate.

| Case | Mode | Command | Motion | End | Mean CPU | Java bytes | Work |
|---:|:---:|---:|---:|---:|---:|---:|---:|
| 1 | B | 2.273/4.608 | 2.407/4.743 | 5.703/10.976 | 4.911 | 249880/249880 | 756 |
| 1 | D | 2.199/4.544 | 2.304/4.698 | 5.493/11.165 | 5.357 | 249880/249880 | 756 |
| 1 | R | 2.255/4.556 | 2.374/4.699 | 5.432/11.251 | 4.613 | 250288/250288 | 756 |
| 2 | B | 1.98/2.862 | 2.103/3.005 | 5.059/6.458 | 5.06 | 250208/250256 | 756 |
| 2 | D | 1.892/2.623 | 1.993/2.796 | 4.975/5.741 | 5.06 | 250208/250256 | 756 |
| 2 | R | 1.94/2.39 | 2.048/2.519 | 4.976/5.675 | 4.911 | 250616/250664 | 756 |
| 3 | B | 1.929/2.407 | 2.037/2.523 | 5.007/5.99 | 5.208 | 250656/250656 | 756 |
| 3 | D | 1.876/2.375 | 1.984/2.482 | 4.91/5.507 | 4.762 | 250656/250656 | 756 |
| 3 | R | 1.908/2.346 | 2.01/2.452 | 4.911/5.747 | 4.911 | 251064/251064 | 756 |
| 4 | B | 1.901/2.545 | 2.008/2.684 | 5.034/6.215 | 4.762 | 250248/250248 | 756 |
| 4 | D | 1.883/2.371 | 1.99/2.486 | 4.89/5.404 | 4.762 | 250248/250248 | 756 |
| 4 | R | 1.921/2.493 | 2.025/2.598 | 4.98/5.577 | 4.315 | 250656/250656 | 756 |
| 5 | B | - | - | 1.147/1.409 | 1.19 | 69080/69080 | 436 |
| 5 | D | - | - | 1.125/1.36 | 1.042 | 69080/69080 | 436 |
| 5 | R | - | - | 1.159/1.316 | 0.744 | 69488/69488 | 436 |
| 6 | B | - | - | 1.128/1.585 | 1.042 | 66368/66368 | 420 |
| 6 | D | - | - | 1.099/1.646 | 1.19 | 66368/66368 | 420 |
| 6 | R | - | - | 1.125/1.603 | 1.339 | 66776/66776 | 420 |

The native resource measures journey allocations and peak bytes. Java allocation cells show median / p95 on the calling thread. Both exclude host topology and native recording storage. Source residence is zero for this host-owned graph. The native caller provided 128 KiB, the binding reserved 256 KiB and one byte of event scratch. An arrival used 26,707 trace bytes and a refusal used 999. The observer retains constant control state and writes in proportion to encoded bytes up to the supplied capacity.

## Sampled CPU

Linux Debug, perf user CPU, 399 Hz with frame pointers. The C++ graphs start at main with 800 trips per case. The Java graphs start at the first RGN JNI entry with 100 trips per case and preserved JVM frame pointers. Values are inclusive / leaf percentages of retained period weight. Families overlap. A zero can indicate insufficient samples. The JNI graphs omit work outside those entries.

| Family | [C++ B](autonomy-auto-trace-before-target.svg) | [C++ D](autonomy-auto-trace-after-target.svg) | [C++ R](autonomy-auto-trace-after-captured.svg) | [JNI B](autonomy-auto-trace-before-java-target.svg) | [JNI D](autonomy-auto-trace-after-java-target.svg) | [JNI R](autonomy-auto-trace-after-java-captured.svg) |
|---|---:|---:|---:|---:|---:|---:|
| Raw samples | 1113 | 1101 | 1299 | 1348 | 1336 | 1409 |
| Advance | 47.5/.1 | 48.7/.1 | 42.3/.4 | 41.7/.1 | 42.9/0 | 42/0 |
| Step | 29.9/0 | 28.4/0 | 26/.1 | 29.9/0 | 30.1/0 | 28.5/0 |
| Prepare | 23.5/.6 | 22.3/.9 | 22.4/1.1 | 15.1/.1 | 16.9/.4 | 15.1/0 |
| Validate | .7/.2 | .6/0 | .6/0 | 8.2/.1 | 8.5/.2 | 9/.1 |
| Admit | .4/0 | .1/0 | .2/0 | .3/0 | .1/0 | .2/0 |
| Capture | 0/0 | 0/0 | 0/0 | 1.7/0 | 1.1/.2 | 1.6/.2 |
| Submit | .1/.1 | 0/0 | 0/0 | 37/.3 | 36.9/.2 | 35.5/.2 |
| Planar drive | 7.6/.7 | 8.7/.7 | 6.5/.8 | 1.3/.2 | 1.2/.3 | 1.7/.3 |
| Trace writer | 0/0 | 0/0 | 11.1/.2 | 0/0 | 0/0 | 2/.1 |
| Field lookup | - | - | - | 15/2 | 13.6/1.4 | 14.7/1.5 |
| Method lookup | - | - | - | 4.9/.2 | 6.3/.2 | 4.7/.2 |

With capture disabled the writer is absent from both sampled paths. With capture enabled, submission and field lookup still account for substantial JNI time. The fixture establishes an optional diagnostic cost and equivalent effects. It cannot explain the original Voyager latency without that application's input and actuator observations.

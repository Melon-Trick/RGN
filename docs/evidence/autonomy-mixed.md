# Mixed terrain qualification

The [C++](../cpp/missions/mixed-terrain.md) and [Java](../java/missions/mixed-terrain.md) exercises use the existing Robot API, movement catalogue and Ground / Volume composition. The native test shares its mesh, host validator, independent Hermite integrator and profile setup with the joined-movement tests. The Java test builds the same map with the public DSL and integrates the sampled accelerations through the existing execution driver. This change adds tests and documentation only. The profile comparison below contrasts delivery modes on the same runtime.

## Reasoning and controls

We test direction, trajectory and observed completion separately. [Detour](https://recastnav.com/structdtNavMeshCreateParams.html) associates direction with an off-mesh connection. [OMPL](https://ompl.kavrakilab.org/classompl_1_1base_1_1MotionValidator.html) makes motion validity between states a separate check. [Unity](https://docs.unity3d.com/ja/current/ScriptReference/AI.NavMeshAgent.CompleteOffMeshLink.html) exposes explicit completion for custom link traversal. RGN uses its own observed receipts. A valid exit port alone cannot certify clearance, assign support or release a body.

| ID | Start | Exit evidence | Effects | Expected result |
|---|---|---|---:|---|
| 1 | Platform | Whole movement | 69 | Support 2 on receipt 60, arrival at 8 s |
| 2 | Airborne, vertical velocity +1 | Whole movement | 43 | Support 2 on receipt 34, arrival at 5 s |
| 3 / 4 | Platform / air | Endpoints only | 0 | Failed preparation, Java UNSUPPORTED |
| 5 / 6 | Platform / air | No exit link | 0 | Exhausted graph, Java NO_PATH |

A free volume still requires the live world and snapshot to validate the body. The negative coverage cases downgrade only the descent to the right platform. A reverse transfer to the launch platform remains valid. The disconnected cases leave the same ports but remove both directed edges on the right. Every refusal preserves the original observation and free owner. A mid-flight world change is outside these six preflight cases.

On Windows x64 Release and Linux x64 Debug under WSL, all 38 selected native cases passed. They cover joined movement, composition, destination ranking, partial frames, Robot replay and mixed terrain. Each language compared automatic delivery with explicit command dispatch, recorded the explicit journey, and replayed all six variants with a fresh pilot and no actuator effects. The 256 KiB recording allowance held each trace. The native captures measured 51,611, 32,445, 1,030, 990, 1,030 and 990 bytes in case order.

Checked JNI and C++ matched 112 ordered command and observation rows on each platform. The comparator checks the scenario, command kind, sequence, model revision, support and final release independently of the two exports. It compares all three position and velocity axes and time at 1e-6 resolution, with ties rounded away from zero. The eight Python controls include both early and late contact mutations. Regression comparisons also matched 18 mission rows, 2,520 planar decisions, 12 calibration rows, 357 drone rows, 938 shared-flight rows, 54 regional rows, 326 streamed rows and five replay files on each platform.

## Release measurements

All times below are milliseconds, median / p95. Each measured journey starts after profile resolution, geometry capture and pilot construction. The clock includes opening, planning, admission, host checks, dispatch, observations and settlement. Explicit delivery enables recording. Offline verification and extraction of the Java byte array are outside the timed interval. No smoothing is requested. A dash means no command or motion. Times describe simulated bodies on one machine.

### Native

Windows x64, seven alternating process pairs. Each process runs 120 journeys per case for one mode. Discarding the first 20 gives 700 samples per case and mode. Total process CPU, including warmup and fixture setup, was 453.125 / 468.750 ms for both modes.

| Case | Automatic command | Automatic motion | Automatic end | Recorded command | Recorded motion | Recorded end |
|---|---:|---:|---:|---:|---:|---:|
| 1 | .874 / 1.062 | .875 / 1.063 | .942 / 1.135 | .869 / .970 | .870 / .971 | .946 / 1.059 |
| 2 | .350 / .413 | .351 / .414 | .388 / .454 | .354 / .390 | .355 / .391 | .397 / .439 |
| 3 | — | — | .690 / .944 | — | — | .689 / .819 |
| 4 | — | — | .113 / .126 | — | — | .114 / .137 |
| 5 | — | — | .711 / .838 | — | — | .715 / .779 |
| 6 | — | — | .683 / .989 | — | — | .681 / .739 |

| Case | Tracked allocations | Peak resource bytes | Source bytes | Planning credits C++ / Java | Right descent checks |
|---|---:|---:|---:|---:|---:|
| 1 | 461 | 17,137 | 3,256 | 17,912 / 18,321 | 5 |
| 2 | 346 | 12,097 | 3,368 | 7,908 / 8,055 | 5 |
| 3 | 358 | 17,137 | 3,256 | 14,168 / 14,497 | 1 |
| 4 | 174 | 9,585 | 3,368 | 2,578 / 2,616 | 1 |
| 5 | 395 | 17,041 | 3,160 | 14,781 / 15,120 | 0 |
| 6 | 464 | 17,153 | 3,272 | 14,603 / 14,915 | 0 |

Resource statistics exclude host containers, shared geometry and recording storage. Source residency and descent checks matched across languages. Work was identical between the two delivery modes within each language. Java charges additional work at the host boundary. Credits do not convert directly to elapsed time.

### Java

Windows x64, JDK 25, batch compilation at tier 1, five alternating process pairs. Each JVM ran 21 trips per case for one mode. Discarding six per case leaves 75 observations per cell. Each trajectory bound and ground sample calls through the binding. The fixture uses allocating Java callbacks. Java timing includes host object creation during the query and native transitions.

| Case | Automatic command | Automatic motion | Automatic end | Recorded command | Recorded motion | Recorded end |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 46.853 / 50.288 | 46.933 / 50.368 | 51.635 / 55.267 | 46.736 / 55.505 | 46.827 / 55.609 | 52.394 / 60.940 |
| 2 | 16.906 / 17.712 | 16.983 / 17.791 | 19.933 / 20.853 | 16.946 / 17.817 | 17.030 / 17.899 | 20.296 / 21.296 |
| 3 | — | — | 37.168 / 40.623 | — | — | 37.267 / 40.205 |
| 4 | — | — | 4.569 / 5.211 | — | — | 4.639 / 5.411 |
| 5 | — | — | 39.668 / 57.993 | — | — | 40.145 / 55.434 |
| 6 | — | — | 37.202 / 54.952 | — | — | 36.659 / 60.464 |

| Case | Mean thread CPU, automatic / recorded | Median Java thread bytes, automatic / recorded |
|---|---:|---:|
| 1 | 52.292 / 52.708 | 2,016,352 / 2,034,536 |
| 2 | 20.000 / 19.792 | 793,592 / 805,152 |
| 3 | 37.083 / 37.292 | 1,434,560 / 1,434,928 |
| 4 | 4.792 / 4.167 | 172,296 / 172,664 |
| 5 | 42.500 / 42.500 | 1,487,760 / 1,488,128 |
| 6 | 39.375 / 40.417 | 1,375,064 / 1,375,432 |

Thread allocation p95 matched each median except case 2, where it was 64 bytes higher for both modes. These are allocated bytes over a trip. Peak Java heap and total process residency were not measured.

## Sampled cost and limits

Linux Debug, perf user CPU at 399 Hz with frame pointers. The [native target](autonomy-mixed-target.svg) and [native recording](autonomy-mixed-recorded.svg) graphs start at the fixture drive function with 48 journeys per case and 557 / 541 raw samples. The [Java target](autonomy-mixed-java-target.svg) and [Java recording](autonomy-mixed-java-recorded.svg) start at the first RGN JNI entry with 26 journeys per case and 2,526 / 2,504 raw samples. The JVM preserved frame pointers. Values are inclusive / leaf percentages of period weight. Stack families overlap.

| Family | Automatic | Recorded |
|---|---:|---:|
| Native advance frames | 94.4 / .2 | 93.9 / 0 |
| Native prepare frames | 33.5 / .4 | 32.8 / .6 |
| Native validate frames | 9.2 / .5 | 7.4 / .2 |
| Native trace writer | 0 / 0 | 1.3 / 0 |
| JNI journey tick entry | 99.2 / 0 | 96.7 / 0 |
| JNI advance frames | 94.4 / 0 | 93.9 / 0 |
| JNI validation frames | 14.0 / .4 | 13.9 / .2 |
| JNI field lookup | 29.1 / 3.3 | 29.3 / 3.5 |
| JNI class lookup | 3.9 / .2 | 4.2 / .2 |
| JNI receipt entry | 0 / 0 | 1.6 / 0 |

The supported automatic trip spends about 47 ms reaching its first command in this Java fixture. Native C++ needs under 1 ms at the median. Both modes show a substantial field lookup share in the Java run. These graphs do not isolate the cost of each callback, prove that all of the gap comes from JNI or establish a safe cache lifetime. The [subsequent paired experiment](autonomy-metadata.md) isolates the effect of resolving field IDs once per owner, with new latency, fixed memory and regression measurements.

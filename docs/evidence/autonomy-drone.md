# Drone qualification — ceiling and climb

Run the [C++](../cpp/missions/drone.md) and [Java](../java/missions/drone.md) procedures on the depth-two sparse volume. The host resolves only the goal. The graph contains the structural roof, while the planning snapshot and live validator also see a panel 0.75 m below it. The two controls differ only in how they deliver commands and receipts within each language.

## Observations

| Half-height (m) | Clearance at Y = 1 (m) | Commands per driver | Observed outcome |
|---:|---:|---:|---|
| 0.10 | 0.25 | 119 | Arrived and released |
| 0.20 | 0.15 | 119 | Arrived and released |
| 0.30 | 0.05 | 119 | Arrived and released |
| 0.40 | −0.05 | 0 | Whole-body collision during planning, stationary |

The pilots used seven two-second phases. At simulation times 2, 4, 6 and 8 seconds the body was at X = 1, 3, 5 and 7 respectively, at Y = 1. At 10, 12 and 14 seconds Y was 3, 5 and 5.5 with X fixed at 7. The Z coordinate stayed 1. Actual movement came from the force integrator in C++ and the test actuator's independent integration of linearly varying acceleration in Java. The samples alone would miss between-tick collisions. The native box validator also checks the integrated sweep. Java tests whole-phase bounds before execution and checks each resulting observation.

The rejection concerns these cells and motions. A continuous free-space solver could descend before entering. These tests cover fixed orientation, no gravity and no moving objects. They do not model rotors or a real flight controller.

## Verification

- Windows x64 Release and Linux x64 Debug under WSL each passed eleven targeted CTest categories covering the drone, six recording cases and four journey regressions. Use the navigation session contract target and select `rgn.robot-drone` for the individual case.
- The Java binding contract `JniDrone` category `ceiling` ran with JDK 25 and checked JNI. Both languages compared automatic and explicit effect histories and replayed all four explicit runs with zero effects on a fresh actuator. Each recording had a 128 KiB ceiling.
- On both platforms `mission_parity.py --drone` compared 357 ordered rows. Each row includes variant, sequence, command kind, simulated time, three position components, three velocity components and release. Values are rounded to millionths. The comparison rejects missing or extra rows even if both drivers truncate equally. Five mutation tests and all five previous [shared flight recordings](autonomy-faults.md) passed on both platforms.
- Each drone replay uses the originating host schema. The C++ profile offers durations 2 and 3, and Java offers 2. They select identical physical phases. The comparison covers effects, not interchangeable serialized drone traces or identical search work.

## Profiling scope

Only test drivers, checks and documentation changed. The new scene has no earlier equivalent workload. These diagnostic captures establish a baseline for the scene. The [existing paired journey measurements](autonomy-faults.md#profiling-scope) cover a different workload. No performance gain or production latency is inferred.

Linux Debug, frame pointers, user CPU at 399 Hz. Percentages use period weights within the named stack filter. Inclusive stacks can overlap. Temporary perf recordings were discarded.

| Capture | Runs and raw samples | Inclusive / exclusive |
|---|---|---|
| [Native drone](autonomy-drone.svg) | 12 full suites, 2,451 samples, drone driver stacks | Session advance 97.8% / 0.0%, body validation 5.3% / 0.1%, trace writer 0.2% / 0.0% |
| [Java drone](autonomy-drone-java.svg) | 4 full suites, 1,863 samples, JNI entry stacks with JDK 25 and frame pointers | Session advance 83.9% / 0.0%, field lookup 21.4% / 2.5%, class lookup 5.6% / 0.3% |

Each suite ran automatic, explicit and offline modes for all four heights. The JNI filter excludes Java-only and startup stacks. The profile points to planning and repeated boundary lookups for further investigation. It does not isolate a cost per lookup.

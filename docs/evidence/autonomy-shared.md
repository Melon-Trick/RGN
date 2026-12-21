# Sharing a sparse volume between two bodies

The [C++](../cpp/missions/shared-flight.md) and [Java](../java/missions/shared-flight.md) SDK examples use one captured sparse volume and one catalogue for the entire four-case sequence. A common pilot driver handles both the earlier drone and the shared flights. The test code owns the two lanes, the panel heights and the actuator models. No kernel behavior, public API, JNI transport or product defaults changed.

## What was observed

Each pair uses two independently opened journeys. One poll advances the two journeys in a fixed order on the owner thread. For a successful pair, a poll must observe two different active execution owners at once. The harness checks the complete effect history within each language against the explicit driver and verifies the recorded journey against an isolated pilot. A refusal requires a completed no-path report, an unchanged initial observation, no physical command and no arrival.

| Case | Light, body 1 | Cargo, body 2 |
|---|---|---|
| Original lanes | 119 commands, 14 s | 231 commands, 28 s |
| Lanes exchanged | 119 commands, 14 s | No path. A whole-body collision was observed in the low lane |
| Original lanes with only a short cargo phase | 119 commands, 14 s | No path. No low-panel collision. The acceleration limit rules out the two-metre edges |
| Original profiles, cargo polled first | Same 119 commands | Same 231 commands |

The cargo profile admits four seconds per phase at an acceleration limit of 1 m/s². Its negative control preserves that limit and offers only two seconds. For a rest-to-rest cubic over distance d, peak acceleration is 6d/T². At d = 2 these choices require 0.75 and 3 m/s². This attribution uses the paired input change and the physical model. The journey itself reports no path. The graph constrains cell-centre velocities to zero. This does not prove that every possible flight model would fail.

On Windows x64 Release and Linux x64 Debug under WSL, 14 targeted native categories passed per platform. The two Java drone categories ran under JDK 25 with checked JNI. The parity tool's `--shared-flight` mode matched 938 ordered effects per platform. Each row has a case/body slot, sequence, command kind, time, position, velocity and release. The values use millionths for physical quantities. The checker compares the light body's short-cargo run to its original route and both reversed runs to the original pair before comparing languages. Six negative-control tests exercised the checker. The 357 single-drone effects and five shared fault recordings also passed again.

The test covers two independent journeys in separated lanes. It does not measure cooperative traffic avoidance, worker-thread concurrency, or a real device. Each host replays its own flight schema. An explicit recording used 86,310 bytes for the light body and 166,389 for cargo in C++, and 86,318 and 166,397 in Java. Refusals used at most 1,044 bytes. The recording ceilings were 128 KiB for two-second profiles and 256 KiB for the four-second profile. These are capture sizes, not process memory.

## Windows diagnostic timings

Each run sums only that body's time inside the test driver's tick, including host validation and delivery. The first interval ends after the first command and its immediate receipt, or at terminal refusal. Later polls include movement, receipts and settlement. Neither interval includes the other pilot, setup, trace export, offline replay or printing. Numbers below are median / nearest-rank p95 in milliseconds. There were three discarded suites and ten measured suites per language, with automatic delivery first and explicit recording second. The native suites ran in fresh processes. Java reused one JDK 25 VM with blocking compilation and tier 1. Timings include test assertions. These fixtures have different physical implementations. Differences cannot be attributed entirely to JNI or to recording.

| Body and mode | Samples | C++ through first | C++ later polls | Java through first | Java later polls |
|---|---:|---:|---:|---:|---:|
| Light automatic | 40 | 1.99 / 2.76 | 0.18 / 0.33 | 25.36 / 31.80 | 10.29 / 12.91 |
| Light recorded | 40 | 1.93 / 3.04 | 0.19 / 0.34 | 26.32 / 30.02 | 11.53 / 14.89 |
| Cargo automatic | 20 | 1.91 / 2.79 | 0.33 / 0.66 | 26.30 / 35.09 | 19.60 / 24.06 |
| Cargo recorded | 20 | 1.94 / 2.99 | 0.36 / 0.64 | 26.23 / 30.40 | 22.15 / 27.24 |
| Low panel automatic | 10 | 0.78 / 1.18 | — | 11.13 / 15.01 | — |
| Low panel recorded | 10 | 0.78 / 1.13 | — | 10.05 / 12.15 | — |
| Short phase automatic | 10 | 0.06 / 0.09 | — | 0.68 / 0.97 | — |
| Short phase recorded | 10 | 0.06 / 0.12 | — | 0.71 / 3.32 | — |

## Sampled stacks

Linux Debug, user CPU at 399 Hz with frame pointers. Percentages use inclusive / exclusive period weight within the named stack filter. The same single-drone flight inputs check the test driver extraction. The new shared workload establishes a baseline. No runtime optimization or latency improvement is claimed.

- The single drone used twelve native suites [before](autonomy-drone.svg) and [after](autonomy-drone-after.svg) the extraction. The captures had 2,451 and 2,491 samples. Within the scenario driver, session advance accounted for 97.8% / 0.0% and 97.1% / 0.0%. The whole-body validator accounted for 5.3% / 0.1% and 5.5% / 0.0%.
- Four Java suites [before](autonomy-drone-java.svg) and [after](autonomy-drone-java-after.svg) had 1,863 and 1,858 samples. Within JNI stacks, session advance accounted for 83.9% / 0.0% and 84.4% / 0.0%. Field lookup accounted for 21.4% / 2.5% and 22.7% / 2.5%.
- [Shared flights in C++](autonomy-shared.svg) had 623 samples across seven suites. Within the shared flight driver, session advance accounted for 85.7% / 0.0%, whole-body validation 4.8% / 0.0% and the trace writer 1.1% / 0.0%.
- [Shared flights in Java](autonomy-shared-java.svg) had 1,497 samples across three suites. Within JNI stacks, session advance accounted for 70.3% / 0.0%, field lookup 21.5% / 2.7% and class lookup 7.7% / 0.4%. These shares overlap and exclude Java-only work. Any attempt to cache lookups must preserve class-loader lifetime and requires its own controlled comparison.

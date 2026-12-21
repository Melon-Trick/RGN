# Streamed journeys and exhausted searches

See the [C++ setup](../cpp/missions/streaming.md) and [Java setup](../java/missions/streaming.md).

## Decision

The regional owner discarded the final search reason when retiring its query. A disconnected guide and a fully blocked physical window both surfaced as a generic native failure in Java. The owner now classifies the final report at either boundary in O(1) time and space. Only a completed no-path report with full coverage qualifies. Missing coverage remains a data problem. Existing source errors, including detail quotas, keep their original reason. Unknown search failures retain their generic status.

This distinction follows three useful precedents. [Nav2](https://api.nav2.org/actions/rolling/computepathtopose.html) separates a timeout from failure to find a valid path. [Detour](https://recastnav.com/DetourStatus_8h.html) distinguishes node exhaustion and partial results. [Unity](https://docs.unity3d.com/ScriptReference/AI.NavMeshPathStatus.html) distinguishes partial and invalid paths. RGN scopes the result to the graph or window actually searched. A failed physical crossing says nothing about alternative corridors that were never selected.

The new native issue is appended. The C session generator retained issue values 0 through 13 and emitted `rgnSessionIssueNoPath` as 14. Regenerate the preliminary C package and its fingerprint together. Java reuses the public `NO_PATH` value. No JNI entry point was added. Keep bindings and native libraries together. An old recording expecting a generic failure on these searches can now report a real divergence.

## Eight scenarios

Windows x64 Release and Linux x64 Debug under WSL each passed 29 native cases covering regional movement, native regional Robot and Robot trace, plus eight Java regional categories under checked JNI. Both libraries expose 497 declared JNI exports. Seven negative-control and comparison tests include a false normal completion at row 326.

Each language runs an automatic target and an explicit command loop with recording, then replays the latter without a physical target. The two drivers agree on their effects and regional accounting within each language. Delayed publication is an input event. Offline replay restores it before the retry. The native recording limit is 262,144 bytes, reused across scenarios. Java uses the same limit. The languages compare ordered effects independently of the scenario encodings.

| Case | Native loads / demands | Effects | Native trace bytes | Terminal evidence |
|---|---:|---:|---:|---|
| 3 windows | 6 / 0 | 27 | 22,101 | Arrived on support 4 |
| 8, delayed successor | 18 / 1 | 72 | 57,145 | Arrived on support 9 |
| 24 windows | 48 / 0 | 216 | 168,661 | Arrived on support 25 |
| Absent before departure | 6 / 2 | 0 | 1,466 | Missing data |
| Disconnected guide | 0 / 0 | 0 | 1,022 | No path |
| Blocked crossing | 2 / 0 | 0 | 1,170 | No path after physical validation |
| 4, missing after transfer | 6 / 1 | 11 | 9,643 | Missing data, stopped on support 2 |
| One-byte detail cap | 1 / 0 | 0 | 1,165 | Memory limit |

Each platform matched all 326 C++ and Java rows in order. The comparison includes execution, sequence, window, permit, observation version, support and release, with time, x and velocity printed to six decimals. After the first transfer, the one-phase crossing leaves no safe intermediate commitment. The actuator brakes from unit speed at six units per second squared. Command 11 interrupts, x reaches 12.583333, time reaches 2.166667 and velocity reaches zero within the confirmed tile. The current and incoming windows share 128 KiB and peak at 544 bytes on the native synthetic route. All terminal states release their detail. Guide storage, scratch, recording and host allocations have separate lifetimes.

Previous fixtures still matched 54 regional rows, five flight replay captures, 357 drone rows and 938 shared-map rows per platform.

## Native cost

Windows Release. Ten alternating pairs at the same executable path, 310 rounds per process, discarding ten for elapsed timings. Each round runs the eight cases with both drivers and replay. Each cell below shows median / p95 in microseconds over 3,000 automatic journeys per build. The clock starts before profile resolution and ends at settlement. A dash means the journey never dispatched.

| Case | Command before | After | First motion before | After | End before | After |
|---|---:|---:|---:|---:|---:|---:|
| 3 | 20.4 / 27.0 | 20.2 / 27.2 | 21.8 / 28.8 | 21.6 / 28.8 | 54.6 / 68.4 | 54.4 / 67.8 |
| 8 | 26.4 / 34.1 | 26.2 / 34.4 | 27.7 / 35.8 | 27.5 / 36.3 | 139.9 / 157.7 | 140.1 / 162.7 |
| 24 | 27.3 / 35.4 | 27.0 / 35.2 | 28.6 / 36.9 | 28.3 / 36.7 | 387.3 / 439.8 | 387.5 / 437.5 |
| Missing | — | — | — | — | 20.8 / 28.8 | 20.6 / 29.1 |
| Closed | — | — | — | — | 5.9 / 6.7 | 5.8 / 6.9 |
| Collision | — | — | — | — | 11.9 / 17.1 | 11.8 / 16.4 |
| Brake | 20.2 / 26.2 | 20.0 / 25.9 | 21.7 / 27.8 | 21.5 / 27.6 | 36.9 / 46.4 | 36.7 / 46.1 |
| Quota | — | — | — | — | 11.6 / 14.9 | 11.6 / 16.2 |

Process CPU from Windows kernel and user times, including startup, recordings, replay and warmup, was 687.5 / 718.75 ms per batch in both builds. A shorter seven-pair pilot had a higher post-change tail on 24 windows (448.6 to 479.4 microseconds) and coarse process CPU medians of 250 and 265.625 ms for 110 rounds. That tail did not repeat in the longer run.

Tracked allocations, peak resource bytes and planning / execution credits were identical across builds for both drivers. These exclude external host containers, the caller's recording buffer and allocator overhead.

| Case | Allocations | Peak bytes | Credits |
|---|---:|---:|---:|
| 3 | 76 | 9,017 | 305 / 179 |
| 8 | 137 | 9,577 | 813 / 499 |
| 24 | 329 | 11,497 | 2,405 / 1,523 |
| Missing | 46 | 7,817 | 50 / 0 |
| Closed | 40 | 7,393 | 10 / 0 |
| Collision | 48 | 8,209 | 82 / 0 |
| Brake | 67 | 9,129 | 227 / 69 |
| Quota | 43 | 7,681 | 32 / 0 |

## Java boundary

The unchanged three-window regional benchmark exercises the normal path through JNI on declared, ground and volume detail. Windows Release, JDK 25, batch compilation at tier 1, seven alternating pairs using the same absolute DLL path. Each JVM warmed ten trips per kind and measured 30, giving 210 trips per kind per build. Elapsed times include profile creation and closure. Values are median / p95 in milliseconds. Failed stream variants are checked functionally in Java and timed in the native table above.

| Kind | Command before | After | Motion before | After | End before | After |
|---|---:|---:|---:|---:|---:|---:|
| Declared | 1.755 / 3.882 | 1.736 / 4.137 | 1.856 / 3.992 | 1.833 / 4.244 | 9.566 / 12.939 | 9.579 / 13.221 |
| Ground | 4.789 / 7.615 | 4.775 / 7.929 | 4.899 / 7.716 | 4.883 / 8.041 | 11.852 / 19.719 | 11.859 / 18.265 |
| Volume | 1.804 / 2.460 | 1.783 / 2.541 | 1.906 / 2.583 | 1.882 / 2.684 | 7.219 / 8.172 | 7.176 / 8.558 |

Mean thread CPU in milliseconds changed from 8.63 to 8.85, 11.83 to 12.72 and 7.66 to 7.51 respectively. The ground increase and command tails deserve monitoring. Thread allocation median / p95 stayed at 255,856, 262,240 and 182,008 bytes for the three kinds. Validation calls / effects / peak detail bytes stayed at 29 / 81 / 2,368, 104 / 54 / 3,552 and 23 / 54 / 480. Java thread allocation excludes native storage.

## Sampled stacks

Linux Debug, perf user CPU at 399 Hz with frame pointers. The [native before](autonomy-stream-before.svg) and [native after](autonomy-stream-after.svg) graphs use 150 rounds of the eight scenarios, rooted at the stream runner including explicit capture and replay. The [JNI before](autonomy-stream-java-before.svg) and [JNI after](autonomy-stream-java-after.svg) graphs use ten warmup and 80 measured rounds of the three Java kinds with preserved frame pointers, rooted at the first RGN JNI frame. Raw samples were 1,391 / 1,481 and 1,485 / 1,626. Shares below are period-weighted inclusive / leaf percentages within each retained stack set. Rows overlap.

| Stack family | Before | After |
|---|---:|---:|
| Native regional attempt | 68.2 / 1.2 | 67.4 / 1.6 |
| Native prepare frames | 46.0 / 0.6 | 44.9 / 0.9 |
| Native select frames | 5.3 / 0.1 | 6.0 / 0.2 |
| Movement graph expansion | 5.3 / 0.0 | 5.8 / 0.1 |
| JNI journey tick entry | 67.9 / 0.0 | 67.4 / 0.0 |
| JNI regional attempt | 54.8 / 0.2 | 56.6 / 0.5 |
| JNI field lookup | 18.7 / 1.9 | 18.6 / 2.1 |
| JNI class lookup | 11.6 / 0.6 | 12.5 / 0.9 |

The guide, local search and admission still run through the same owner. No smoothing or extra capture is enabled on the automatic path. Sampling cannot isolate a single status comparison or establish an exact admission duration. The fix adds no query, cache load or JNI round trip and claims no speedup. These simulated actuators cannot qualify a live Voyager run.

# RobotJourney across the Java boundary

The [Java preset](../java/missions/journey.md) uses the [same native controller](../cpp/missions/journey.md) as C++. Java supplies a host and optionally a synchronous command target. Both mission styles share one bridge for navigation reports, stop proofs, pending commands, sampling and receipts. JNI revision 129 pairs the new entry points with the matching library.

The design follows three constraints. [ROS 2 actions](https://design.ros2.org/articles/actions.html) distinguish a cancellation request from a terminal outcome. [SCXML final states](https://www.w3.org/TR/scxml/#final) carry completion data. [AWS on idempotent retries](https://aws.amazon.com/builders-library/making-retries-safe-with-idempotent-APIs/) explains the value of retaining identity across a lost response. Here the native controller keeps the terminal ticket and proof, while the host reconciles physical effects by execution revision and sequence. A separate Java poll loop would have duplicated that ownership protocol.

## Contract results

All ten Robot categories, the four-way trace comparison and the JNI export check passed on Windows x64 Release and Linux x64 Debug under WSL. Both JVMs ran the same Gradle-compiled classes with JDK 25 and `-Xcheck:jni`. The previous five categories cover manual journeys, interruption, following, resources and isolation.

| New category | What the fixture verified |
|---|---|
| standard | The manual and standard paths in both languages agreed on 18 rows of command kind, sequence, observed position and time at six decimals, and release flag. All reached the terminal marker. Java also compared every complete receipt and frame between explicit and automatic delivery. |
| standardStop | Cancellation before motion issued no command. Cancellation during motion retained a stop matching the actual released observation. |
| standardReceipts | The actuator threw after applying the first command. The original throwable survived. Close was refused, one reconciliation recovered the receipt without reapplication, a duplicate failed and the journey arrived. |
| standardResources | Zero setup credits, zero plan storage, missing input followed by recovery, and a resolution exception exercised refusal and cleanup. No effect followed the failed resolution. |
| standardIsolation | A followed journey completed while a second body cancelled without effects. |

## Cost on the synthetic Java fixture

Compare `measure-manual 30 80` and `measure-standard 30 80` in the Robot contract with the same absolute Windows Release DLL path. Alternate process order for 15 pairs with `-Xbatch -XX:TieredStopAtLevel=1`. All 3,300 journeys reached the observed goal and released the body, including warmup. Each measured cell contains 1,200 observations. Times in milliseconds include profile, context and mission setup after host creation. The first command is measured on return to the manual driver or entry to the automatic target. First motion is the first changed host position. Completion includes confirmation and close.

| Metric | Manual median / p95 | Standard median / p95 |
|---|---:|---:|
| First command | 1.937 / 3.371 | 1.671 / 2.944 |
| First observed displacement | 2.053 / 3.533 | 1.752 / 3.031 |
| Through settlement | 3.802 / 5.540 | 2.972 / 4.529 |
| JVM thread allocation, bytes | 110,064 / 110,064 | 83,648 / 83,648 |

The median of paired first-command differences was −0.255 ms. All 15 pairs improved on this fixture. Mean thread CPU was 3.96 versus 2.93 ms per measured journey. The clock advanced in 15.625 ms steps, so individual CPU percentiles are uninformative. Both paths performed eight host validations. The manual fixture builds a custom conditional mission and reads a navigation snapshot after every receipt. The preset uses one fixed mission and reads the full report on settlement. These timings measure that entire integration choice. They cannot isolate the cost of a single JNI call or predict Voyager latency.

On Windows x64 the original manual JNI owner occupied 152 bytes. Storing both possible controllers in a by-value variant would have required 1,424 bytes even for manual missions. Separate concrete owners use one allocation each and constant-time dispatch. The manual owner now occupies 160 bytes and the standard owner 1,424 bytes including retained state. These are compiler layout sizes. JVM thread allocations exclude native memory. See [native resource peaks, residence and credits](autonomy-journey.md) for the separate Ground and Volume runs. Process-wide peak memory and live application latency were not measured.

## Linux CPU profiles

Compare [manual before](autonomy-java-journey-manual.svg) and [standard after](autonomy-java-journey-standard.svg). Both use the same host and route with 40 warmups and 500 measured journeys. Sampling includes startup and warmup. Use the JVM flags above with frame pointers preserved, Linux perf user CPU clock at 399 Hz and frame-pointer stacks. Keep stacks containing an RGN JNI entry, root at the first such entry, normalize JIT map names and render with the pinned FlameGraph tools. The captures retained 895 and 806 distinct folded rows respectively. Percentages use sampled period weight, with inclusive and leaf shares shown separately.

| JVM operation | Manual inclusive / leaf | Standard inclusive / leaf |
|---|---:|---:|
| GetFieldID | 17.4% / 1.1% | 18.2% / 2.4% |
| FindClass | 14.3% / 0.4% | 11.4% / 0.4% |
| GetStaticMethodID | 2.4% / 0.0% | 0.7% / 0.0% |
| NewObjectV | 3.9% / 0.2% | 4.7% / 0.1% |
| CallStaticObjectMethodV | 14.2% / 0.7% | 18.8% / 0.6% |

The standard tick contains 86.4% of retained sample weight including planning, callbacks, conversions and receipt processing. Manual polling, proposal and receipt entry points accounted for 38.0%, 18.9% and 14.2% respectively. Inclusive shares overlap. Field lookup remains visible on both paths. The profile does not justify a process-wide class cache with unverified class-loader lifetimes.

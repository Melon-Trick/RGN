# Java Robot replay evidence

## Explicit journey baseline

The Java measurement driver reuses the explicit command loop from the standard journey contract. It receives each proposed command, samples advance references, applies the command through the test actuator and submits the receipt. The standard test still checks the pending identity and exact agreement with the synchronous actuator. The benchmark disables the extra diagnostic reads and retained evidence list. This isolates the path where native capture can observe the complete command.

The Gradle binding contract compilation succeeded. The standard case and the three measurement modes (manual mission, automatic journey and explicit journey) passed under JDK 25 with `-Xcheck:jni` on Windows x64 Release and Linux x64 Debug under WSL. Each measured setup performed eight validations and required observed arrival and release.

The [Linux Debug baseline](autonomy-trace-java-off.svg) predates the Java capture binding. Run `JniMissionRobotContract` with the JNI library path and `measure-explicit 30 600`. Use JDK 25 with `-Xbatch -XX:TieredStopAtLevel=1 -XX:+PreserveFramePointer`, perf user CPU sampling at 399 Hz with frame pointers and a 32 MiB capture ceiling. The recording includes startup, 30 warmup journeys and 600 measured journeys. Fold with the pinned FlameGraph tools, retain the first RGN JNI frame and descendants, and display period weights with minimum width 1. This run collected 2,759 samples with 2,203 distinct retained folded rows.

| Frame | Inclusive | Exclusive |
|---|---:|---:|
| Native journey tick entry | 61.7% | 0.0% |
| RobotJourney tick | 48.2% | 0.0% |
| Session advance | 34.4% | 0.0% |
| World revision | 24.5% | 0.1% |
| JNI field ID lookup | 17.6% | 0.3% |

JVM shared symbol lookup was the largest single leaf at 5.5%. Inclusive shares overlap and cover only the retained stacks. This profile is a reference for the enabled path. It provides no production latency estimate or cross-language replay qualification.

## Cross-language recording and first divergence

The Java binding uses native revision 132. Both Windows x64 Release and Linux x64 Debug under WSL matched all 488 JNI exports. JDK 25 with `-Xcheck:jni` passed the 17 existing Robot and regional contract groups plus four capture groups per platform. The tests use a fresh, isolated journey with no target.

| Check | Result on both platforms |
|---|---|
| Java capture, inspection and exact replay | 13,987 bytes, identical repeat capture, 43 records, 18 receipts, 71 replay credits |
| Capacity and format | A one-byte-short budget, zero credits, a truncated end record and an unsupported version all fail explicitly |
| Host or scenario drift | Missing event data and a thrown callback stop at record 1. The original throwable survives. A one-ULP unit change fails before record 1. A changed execution identity consumes no receipt. |
| Recording lifecycle | A refused header can be retried. An explicit gap or oversized event leaves settlement operational. A valid event preserves an open prefix. |
| C++ flight read in Java | 14,344 bytes, 44 records, 18 receipts, 73 replay credits and zero applied effects. Early cancellation diverges at record 1 and a changed execution identity diverges at record 7. Both stop before the first receipt. |

Run the existing mission parity runner with `--replay` to export the [native flight](autonomy-replay.md#offline-flight-witness), verify it natively and read the same file through Java. The temporary file is discarded. The Java fixture checks the supported host descriptor independently, uses the native witness's state and velocity, search and sequence ceilings, repair settings, tolerances and sampling limits, and restores the availability event. The adapters use their own internal graph identifiers and callback accounting. Work counts are local to the grant scope. The native reader compares decision and command fields exactly, including binary64 values. The flight is synthetic. The Voyager report has aggregate statistics only, so it cannot establish a real-world trajectory or reproduce the original application callbacks.

## Capture cost through JNI

Windows x64 Release with JDK 25, `-Xbatch -XX:TieredStopAtLevel=1`, one absolute library path. Nine alternating process pairs ran `measure-explicit 30 60` and `measure-recorded 30 60`. Each mode completed 540 measured journeys after 30 warmups per process. Every trip required eight validations, observed movement, arrival and release. The interval includes profile and journey setup, the manual command loop, one final export when enabled, and teardown. It excludes host construction, console output and disk I/O. Latencies are median / nearest-rank p95 in milliseconds. CPU is mean thread CPU in milliseconds. Allocation is median Java thread bytes.

| Mode | First command | First observed motion | Total | CPU | Allocation |
|---|---:|---:|---:|---:|---:|
| Disabled | 3.041 / 4.776 | 3.265 / 5.076 | 5.413 / 8.122 | 5.411 | 87,064 |
| Enabled | 2.919 / 4.892 | 3.184 / 5.216 | 5.427 / 8.175 | 5.208 | 101,176 |

The median paired change in total latency was +95.6 µs, positive in five of nine pairs. The first-command and first-motion differences were negative in six of nine pairs. The noise does not support a speedup claim. The export path allocated 14,112 additional Java bytes per trip. Recording also retained 32,768 native buffer bytes and eight event scratch bytes until close, plus owner metadata. Setup temporarily copies the two descriptor payloads. These are explicit capacities. The thread counter excludes native allocations, JVM overhead and process peak residence.

The [enabled Linux Debug FlameGraph](autonomy-trace-java-on.svg) uses the same sampling procedure as the [disabled baseline](autonomy-trace-java-off.svg) with `measure-recorded 30 600`. It collected 1,946 samples and 1,521 retained folded rows. The native writer appeared in 1.93% of retained weight, the JNI start entry in 0.19% and export in 0.12%. The writer also runs under tick and receipt calls. Inclusive costs overlap.

| Frame | Inclusive | Exclusive |
|---|---:|---:|
| Native journey tick entry | 60.5% | 0.0% |
| RobotJourney tick | 45.4% | 0.0% |
| Session advance | 34.5% | 0.1% |
| World revision | 22.5% | 0.0% |
| JNI field ID lookup | 19.9% | 0.3% |

JVM shared symbol lookup was the largest single leaf at 6.9%. Field lookup and repeated world reads warrant separate attribution before optimizing the binding. The capture benchmark does not measure replay latency or validate real host physics.

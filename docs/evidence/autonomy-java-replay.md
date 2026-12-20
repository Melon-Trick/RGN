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

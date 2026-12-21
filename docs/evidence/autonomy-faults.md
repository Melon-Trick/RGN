# SDK control-loss scenario

The [C++ driver](../cpp/missions/control-loss.md) and [Java driver](../java/missions/control-loss.md) use the existing Robot journey, public target interface and explicit receipt protocol. All injections are test inputs. Neither production runtime nor the JNI interface changed. These are isolated simulations.

## Observations

Windows x64 Release and Linux x64 Debug under WSL each passed ten native journey and recording categories and nine Java categories with checked JNI. The native suite includes the four injections in `robot-trace-faults`. The Java suite runs the equivalent `controlLoss` category plus ordinary journeys, cancellation, lost responses, limits and recording controls. The Java test uses the binding contract suite's existing setup fixtures. The application driver calls the public journey API.

For each failure the native harness opens two fresh journeys and compares command identity, kind and resolved observations, including revisions, ownership, movement state, time, disposition and failure cause. The Java harness compares the two drivers' command frames and receipts and replays its explicit run on an isolated host. The Java driver brakes synchronously. The C++ force actuator reports an uncertain interrupt until a later physical tick confirms the stop. Each language also replays the *same* native bytes using a fresh controller and no actuator. Different actuator models need separate closed-loop qualification.

| Native flight | Resolved commands | Receipt inputs | Records | Bytes | Outcome |
|---|---:|---:|---:|---:|---|
| Nominal | 18 | 18 | 44 | 14,344 | Observed arrival |
| Lost response | 18 | 19 | 46 | 14,550 | Observed arrival after one reconciliation |
| Stale world | 1 | 1 | 10 | 2,091 | Revision changed between proposal and effect, zero physical steps |
| Refused begin | 1 | 1 | 10 | 2,091 | Explicit refusal, zero physical steps |
| Manual takeover | 3 | 4 | 17 | 3,868 | Two applied drive commands, one interrupt, confirmed rest and release |

In both languages omitting the takeover during replay produces a decision mismatch after two receipts. Changing the execution identity fails on the first command before receipt consumption. Cancelling immediately instead of waiting for the recorded input fails at the first decision. A recorded failure is a correct replay when its outcome matches. It cannot certify arrival.

The parity runner's `--replay` option now exports the baseline and all four variants to a temporary file, validates each offline in C++ and passes the same bytes to Java. Reproduction uses the same kernel build, Java executable, JNI library, contract classes and main classes as the [original replay check](autonomy-java-replay.md). The temporary file is discarded.

## Profiling scope

Only the test drivers changed. The workload held constant for profiling is the existing recorded nominal journey. No speedup is claimed. The additional fault runs are correctness checks, with no transfer of nominal latency to a failing or waiting trip.

- Linux Debug, 399 Hz CPU clock, frame pointers, 1,300 native recordings. The [before](autonomy-faults-before.svg) and [after](autonomy-faults-after.svg) captures had 304 and 244 samples. Within the driver, writer ticks accounted for 10.6% and 9.9% inclusive, receipt writing 4.0% and 4.5% inclusive. Both rounded to 0% exclusive. The physical submit path accounted for 8.3% and 8.7% inclusive.
- Linux Debug JNI, the same event, 25 warm-ups and 320 measured Java recordings per build. The [before](autonomy-faults-java-before.svg) and [after](autonomy-faults-java-after.svg) captures had 708 and 702 samples. Within JNI stacks, the journey tick entry was 61.2% and 61.4% inclusive, 0% exclusive. Field lookup was 23.7% and 22.0% inclusive, 2.3% and 0.9% exclusive. Shares overlap. They do not measure an actual device delay.
- Windows x64 Release native diagnostic after the change, 1,200 journeys after 100 warm-ups. Median / p95 in microseconds was 21.4 / 29.8 to command, 23.8 / 32.8 to motion and 45.0 / 57.0 to completion. The fixture reported 53 allocations, 6,513 peak tracked bytes and 319 host credits per journey. This benchmark uses origin zero and 14,343 trace bytes. The separately exported parity recording uses origin 32. Native clock granularity limits CPU estimates.
- Windows x64 Release Java, seven alternating pairs of processes, 20 warm-ups and 60 measurements per process. Both versions use the exact same absolute library path. The earlier test classes were isolated via classpath order. Median / p95 in microseconds across 420 samples per condition follows below. Thread CPU averaged 3,125 microseconds in each group at the available resolution, with 101,208 median tracked Java bytes and eight validations per trip. Median paired elapsed change was −1.9 microseconds. The variation in tails is larger. Process RSS and separate fault-specific timing were not measured.

| Recorded Java journey | Before | After |
|---|---:|---:|
| First command | 1,686.6 / 2,814.5 | 1,658.2 / 2,818.4 |
| First motion | 1,815.1 / 2,947.1 | 1,783.4 / 2,942.8 |
| Completion | 3,203.0 / 4,524.5 | 3,177.0 / 4,631.8 |

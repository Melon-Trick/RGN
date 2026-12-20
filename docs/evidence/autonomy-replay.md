# Robot replay evidence

## First divergence in the existing fixtures

The Robot parity harness compares emitted records in order. It checks the reference fixture's shape, sequence or tick keys and completion before accepting equality. This catches two runs that stopped at the same incomplete prefix. It reports the first differing row (one-based), field and values. Extra or missing trailing records include the first unmatched record. It never searches ahead for a similar command.

For example, changing a continuation permit from 2 to 42 on the second regional row and dropping the third row gives `row 2, permit: expected '2', got '42'`. The earlier error takes priority over the later truncation.

Windows x64 and Linux x64 under WSL each passed five negative-control tests with `python -B tools/test/test_mission_parity.py`. The cases cover an earlier change followed by truncation, swapped records, both length directions, identical incomplete traces and a missing completion or release signal. The normal comparator also passed all three fixture families on each platform.

| Fixture | Compared records | Precision of recorded values |
|---|---:|---|
| Local Robot | 18 commands and receipts plus completion | Position and time scaled by one million |
| Regional Robot | 54 commands and observations | Six decimal places for position, time and speed, with the [sensor model](autonomy-regional.md#java-regional-journeys) |
| Planar drive | 2,520 decisions | Axes and turn rate scaled by one billion |

This checks the emitted columns of the current fixtures. A field difference identifies where the outputs first differ. It cannot determine the causal input or reconstruct an unrecorded world. The native engine, JNI and Java runtime are unchanged by this diagnostic.

## Portable native capture

The [C++ trace API](../cpp/missions/replay.md) observes the existing command and receipt operations. One writer uses one caller-owned span. Only complete records are published. A reader borrows the immutable input, checks the byte limit before decoding and compares outputs directly against the recording. It never constructs an executable command from recorded bytes. It refuses to release a receipt until the preceding command matches and the execution and sequence agree. A pending unknown outcome permits reconciliation under the same identity.

The alternatives were to align a text diff, copy live controller objects, or record the data at the host boundary. Text alignment can attach a later observation to a changed command. Live controllers contain process-local references. Recording at the boundary requires a host-specific schema and decoder, but keeps policy and physical authority in their original owners. The design uses ordered records and explicit gaps informed by [MCAP sequencing and timestamps](https://mcap.dev/spec), clock distinctions in [rosbag2](https://github.com/ros2/rosbag2) and the separate concept of advancing a model between [FMI co-simulation communication points](https://fmi-standard.org/docs/3.0.2/). RGN has no runtime dependency on these projects.

Version 1 uses the eight bytes `RGNTRACE`, a little-endian 64-bit version and a scenario descriptor. Counts, identifiers, times and integer quantities use 64-bit words. Doubles use their exact finite IEEE 754 binary64 representation. Tags and enumeration values use one byte. Changes to field order, widths or enumeration numbering require a format revision. The host independently versions its resolved configuration, geometry and external event payloads. Storage cost is linear in captured bytes. Verification uses constant auxiliary space per record. These properties exclude host-owned storage and the journey itself.

### Offline flight witness

The CMake navigation session target passed all 16 tests selected by `^rgn[.]robot-` on Windows x64 Release and Linux x64 Debug under WSL. The five trace categories cover round trips, divergences, unknown receipts, ordering and limits. A separate Linux build passed the same five trace categories with AddressSanitizer and UndefinedBehaviorSanitizer on the codec and test drivers. The existing kernel and Studio support archives in this additional check were uninstrumented.

The development provider describes a free-space body with a three-state directed chain, unit longitudinal velocity, two cubic movements, zero gravity and a contact plane below the route. The world, body dimensions, model limits and objective, controller settings, LPA* search limits, graph and destination are represented by the versioned scene and its fixed provider contract. The decoder restores the origin, duration and floor, then validates the complete resolved descriptor before running the provider. The route becomes available on a recorded host event. Each input includes its work grant. This synthetic witness has no external game, network or live observation source.

Run the navigation session contract executable from a temporary directory, choosing a new output file. The two negative experiments intentionally exit with a failure status.

```text
rgn.navigation-session-contracts robot-trace-export flight.rgn
rgn.navigation-session-contracts robot-trace-replay flight.rgn
rgn.navigation-session-contracts robot-trace-replay flight.rgn no-work
rgn.navigation-session-contracts robot-trace-replay flight.rgn changed-cost
rgn.navigation-session-contracts robot-trace-simulate flight.rgn
```

Windows x64 Release and Linux x64 Debug under WSL produced byte-identical 14,344-byte exports at origin 32. Each platform replayed the other platform's export. The 44 records include 25 ticks, 18 receipts and one verified terminal record. Replay submitted zero effects to the actuator.

| Experiment | Observation |
|---|---|
| Zero tick grant | Decision mismatch at record 1, zero receipts consumed |
| Changed model fixed cost | Command mismatch at record 7, zero receipts consumed |
| First acknowledgement lost after application | One extra unknown receipt, 19 total, same command reconciled |
| Short input or explicit gap | Missing data, never a successful terminal comparison |
| Extra byte, bad magic, unsupported version | Malformed or unsupported input rejected |
| Zero storage, short buffer, one byte short, exact size | The live journey arrived in every case. Only the exact size completed capture. |

In an additional Windows file-level check, prefixes of 1, 100, 1,000, 5,000 and 14,343 bytes all reported missing data. Altering the first execution identity in the command stopped the reader at record 7. Altering only the corresponding receipt identity stopped it at record 8 with a receipt mismatch. Neither case released a receipt to the isolated journey. The container version and host schema identity were also changed separately and rejected before driving.

### Closed-loop simulation

The independent force model uses the initial scene and its own control clock. The simulation changes the physical step from 0.125 s to 0.0625 s and reads zero recorded ticks or receipts. Each applied command produces a new observed state. For leg durations of 0.5, 1 and 2 s, it applied 18, 34 and 66 effects over 16, 32 and 64 physics steps. Recorded journeys at the original rate used 10, 18 and 34 effects. The maximum observed velocity error on both platforms was 2.22e-16 world units per second, with zero position and time error. The initial test required bit-identical simulated velocity and failed on this rounding difference. Physical arrival now checks the existing profile tolerances of 1e-6 and exact support, host state and release. Recorded outputs still compare bit for bit. No runtime tolerance changed.

### Native capture cost

Windows x64 Release, 21 alternating process pairs using `robot-trace-off 210` and `robot-trace-on 210`. Discard ten warmups per process. Each row covers 4,200 successful trips. The measurement starts before fixture setup and ends at terminal verification, excluding teardown, output and file I/O. First command is measured before submission, first motion after the first observed position change and acknowledgement. Times are median / nearest-rank p95 in microseconds. CPU is the mean from the coarse process clock.

| Mode | First command | First motion | Total | CPU | Allocations | Peak tracked bytes | Work |
|---|---:|---:|---:|---:|---:|---:|---:|
| Off | 56.7 / 89.7 | 61.2 / 97.8 | 95.5 / 156.2 | 104.3 | 53 | 6,345 | 319 |
| On | 64.5 / 99.2 | 69.6 / 107.7 | 115.15 / 173.6 | 118.6 | 53 | 6,345 | 319 |

The median of paired total-time differences was +16.4 µs, positive in 17 of 21 pairs. Timings varied between series. Capture includes preparing both host metadata blocks. The allocation counts and peak cover the fixture's tracked resource only. The caller separately provides a reusable 32 KiB span, of which 14,343 bytes were used at origin zero. The exported scene's origin needs one additional decimal digit. No file is written in the measurement loop.

The Linux Debug [before](autonomy-trace-off.svg) and [after](autonomy-trace-on.svg) FlameGraphs each cover 1,000 trips, with user CPU clock sampling at 999 Hz, frame pointers, a 24 MiB capture ceiling and the pinned FlameGraph tools. Retain the process stacks and compare period weights. Each trip includes 25 ticks, 18 submissions and 18 receipt operations. Inclusive shares overlap. The disabled path was recorded before adding the codec.

| Frame | Off inclusive / exclusive | On inclusive / exclusive |
|---|---:|---:|
| Journey tick | 62.7% / 1.1% | 52.4% / 0.3% |
| Next action | 43.7% / 0.2% | 36.5% / 0.0% |
| Session advance | 35.5% / 0.0% | 30.7% / 0.1% |

There were 620 and 971 samples. The trace writer appeared in 12.0% of the enabled profile. Recording adds work and changes the denominator. The lower relative share of planning provides no evidence of a faster planner. Neither series measures JNI, a changing production world or the original Voyager case. The [Java baseline](autonomy-java-replay.md) isolates the explicit command loop separately.

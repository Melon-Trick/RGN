# Discrete character qualification

The [C++ course](../cpp/missions/discrete.md) and [Java binding exercise](../java/missions/discrete.md) run one ordinary Robot journey per case. The host chooses how to face the next segment, exposes a small bidirectional search interface over six directed edges and observes the actuator. The built-in planar controller selects signed keys. There is no new runtime policy. The two measured paths are automatic dispatch and explicit dispatch with recording. Both use the same search, physical checks and actuator.

## Controls and outcomes

A bounded input vector is consistent with [Godot input handling](https://docs.godotengine.org/en/stable/classes/class_input.html#class-input-method-get-vector). [Unity's character controller](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/CharacterController.Move.html) separates movement and gravity, and [Godot's floor query](https://docs.godotengine.org/en/stable/classes/class_characterbody3d.html#class-characterbody3d-method-is-on-floor) reports contact after motion. We likewise integrate keys and gravity independently and require observed support. A [fixed simulation step](https://box2d.org/documentation/md_simulation.html) makes repeated inputs comparable. The 125 ms interval is a fixture choice for exact binary timing, with a deliberately coarse eight-heading camera. It is not a game tick recommendation.

The [complete ordered command table](autonomy-discrete.csv) includes every effect, the post-command view, position, velocity, contact and final release. Time and state components use millionths, rounded to nearest with ties away from zero. Kinds 0, 1 and 3 denote begin, advance and transition. A transition can apply a launch impulse without elapsed time. Only advances integrate horizontal keys and turn. Heading 0 is +X and each positive increment is 45° toward +Z. Positive axes mean forward and right. Zero support means airborne.

| Case | Start or change | First advance (forward, right, turn) | Commands | Result |
|---|---|---|---:|---|
| 1 | +X | (1, 0, 0) | 34 | Stopped on platform 2 |
| 2 | +Z | (0, −1, −1) | 34 | Same |
| 3 | −X | (−1, 0, 1) | 34 | Same |
| 4 | −Z | (0, 1, 1) | 34 | Same |
| 5 | Ceiling at 1.75 m | — | 0 | Collision during planning |
| 6 | Second platform removed | — | 0 | Absent support during planning |

The body brakes at the turn and faces +Z before taking off. Each successful flight has one launch at sequence 21, a 1 m apex at 25 and one observed landing at 29. At 34 the body has reached (2, 0, 3) in 3.5 simulated seconds, has zero velocity and releases control. The whole-interval bound covers the box. Both negative cases exhaust the only route and return no path before effects. The ceiling rejects even a body whose feet fit at either endpoint. The 1e-12 model control bound accounts for floating-point roundoff from cubic coefficients. Simulated flight applies no thrust.

On Windows x64 Release and Linux x64 Debug under WSL, all 18 targeted native categories passed per platform. The checked JNI comparator matched 136 rows per platform. Both native exports also matched each other. Independent runs compared automatic and explicit effects, planning work, validation counts and terminal outcomes. Each recorded journey replayed on a fresh pilot without actuator effects, using 26,707 bytes for arrivals and 999 bytes for refusals in both languages. These are isolated replay checks. The command table carries the host key and camera details that the generic journey recorder does not reproduce during offline playback.

The nine Python comparator tests include mutations of initial heading, key range, launch, apex, contact and final velocity. Regression checks matched 112 mixed-terrain effects, 2,520 planar decisions, 18 standard journey rows and five native replay files on each platform. The common dispatch and replay helpers are shared with mixed terrain. These tests cover the synthetic host only.

## Paired timing

Windows x64, seven alternating process pairs per language. The elapsed clock starts before opening the journey with an existing topology, profile and pilot. Command time includes first dispatch. Motion time ends at the first positive observation time. Settlement includes the final tick, excludes offline replay and excludes extracting Java trace bytes. No smoothing, mesh construction, sleep or rendering is included. Each row gives median / p95. Dashes denote preflight refusal. The modes compare total integration costs, including sampling and receipt transport. Their difference cannot be attributed solely to recording.

### Native C++ in microseconds

Each process ran 120 trips per case and dropped 20 warmups, giving 700 samples per cell. Process CPU including setup and warmup measured 46.875 / 62.500 ms for automatic and 62.500 / 62.500 ms with recording. The process counter is coarse.

| ID | Auto command | Auto motion | Auto end | Explicit command | Explicit motion | Explicit end |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 38.2 / 46.2 | 39.7 / 48.7 | 82.7 / 93.6 | 38.5 / 43.4 | 40.2 / 45.2 | 87.1 / 94.7 |
| 2 | 38.1 / 48.2 | 39.7 / 50.0 | 82.9 / 110.5 | 38.4 / 41.4 | 40.1 / 43.4 | 87.1 / 92.7 |
| 3 | 37.1 / 46.9 | 38.7 / 48.7 | 81.7 / 99.1 | 37.4 / 43.6 | 39.1 / 45.5 | 85.8 / 95.1 |
| 4 | 37.0 / 42.4 | 38.7 / 44.1 | 81.4 / 90.1 | 37.7 / 45.3 | 39.4 / 47.2 | 86.4 / 98.0 |
| 5 | — | — | 21.5 / 24.9 | — | — | 22.2 / 22.8 |
| 6 | — | — | 21.1 / 24.3 | — | — | 21.5 / 22.2 |

### Java in milliseconds

JDK 25 with batch compilation and tier 1. Each JVM ran 21 trips per case and dropped six warmups, giving 105 samples per cell. The first case has wider tails. The measurements include allocating Java callbacks and JNI conversions, with no deadline guarantee.

| ID | Auto command | Auto motion | Auto end | Explicit command | Explicit motion | Explicit end |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 2.136 / 4.630 | 2.250 / 4.740 | 5.408 / 10.447 | 2.308 / 4.472 | 2.435 / 4.636 | 5.916 / 12.831 |
| 2 | 1.901 / 2.290 | 2.007 / 2.401 | 4.934 / 5.721 | 1.952 / 2.459 | 2.068 / 2.615 | 5.344 / 6.125 |
| 3 | 1.892 / 2.376 | 2.007 / 2.546 | 4.887 / 5.612 | 1.922 / 2.462 | 2.037 / 2.574 | 5.303 / 5.989 |
| 4 | 1.872 / 2.384 | 1.975 / 2.495 | 4.818 / 5.620 | 1.932 / 2.621 | 2.052 / 2.748 | 5.323 / 6.157 |
| 5 | — | — | 1.133 / 1.428 | — | — | 1.152 / 1.449 |
| 6 | — | — | 1.094 / 1.550 | — | — | 1.112 / 1.543 |

### Resource counters

| ID | Native allocations / peak bytes | Checks | Native / Java work | Java mean CPU ms auto / recorded | Java median allocated bytes auto / recorded |
|---|---:|---:|---:|---:|---:|
| 1 | 64 / 8,137 | 24 | 612 / 756 | 5.357 / 4.018 | 249,880 / 259,024 |
| 2 | 64 / 8,137 | 24 | 612 / 756 | 4.613 / 5.060 | 250,208 / 259,352 |
| 3 | 64 / 8,137 | 24 | 612 / 756 | 4.762 / 5.060 | 250,656 / 259,800 |
| 4 | 64 / 8,137 | 24 | 612 / 756 | 5.060 / 5.208 | 250,248 / 259,392 |
| 5 | 55 / 6,089 | 10 | 348 / 436 | 1.042 / 1.190 | 69,080 / 69,384 |
| 6 | 54 / 6,089 | 10 | 334 / 420 | 1.339 / 1.190 | 66,368 / 66,672 |

Native counts cover the journey memory resource. Java counters cover the calling thread. The source is host-owned, so reported generated source residence is zero. Host state, the topology, native and JVM control blocks and recording storage are separate. Java charges callback work. Java allocated byte p95 equals the median except for case 2, where it is 48 bytes higher in each mode. Thread CPU readings have coarse resolution.

## Sampled CPU

Linux Debug, perf user CPU at 399 Hz with frame pointers. The [native automatic](autonomy-discrete-target.svg) and [native recorded](autonomy-discrete-recorded.svg) graphs start at main with 800 trips per case and 1,138 / 1,290 raw samples. The [Java automatic](autonomy-discrete-java-target.svg) and [Java recorded](autonomy-discrete-java-recorded.svg) graphs start at the first RGN JNI entry, with preserved JVM frame pointers, 100 trips per case and 1,261 / 1,500 raw samples. Shares are inclusive / leaf percentages of retained period weight. Families overlap and sample noise affects the smaller rows.

| Family | Native auto | Native recorded | Java auto | Java recorded |
|---|---:|---:|---:|---:|
| Advance | 46.1 / .2 | 42.2 / .2 | 43.1 / 0 | 41.7 / 0 |
| Step | 28.6 / .3 | 25.7 / .2 | 30.4 / 0 | 29.0 / .1 |
| Prepare | 24.7 / 1.0 | 21.8 / 1.0 | 17.5 / .1 | 15.1 / .2 |
| Validate | 1.3 / .1 | .8 / .2 | 8.9 / 0 | 9.2 / .1 |
| Admission | .6 / 0 | .2 / 0 | .1 / 0 | .2 / 0 |
| Capture | 0 / 0 | 0 / 0 | .9 / .1 | .9 / .1 |
| Planar drive | 6.9 / .9 | 6.4 / .9 | 1.4 / .3 | 1.2 / .2 |
| Trace writer | 0 / 0 | 13.5 / .3 | 0 / 0 | 2.8 / .2 |
| JNI field lookup | — | — | 13.4 / 1.6 | 14.4 / 1.6 |
| JNI method lookup | — | — | 6.4 / .3 | 5.9 / .2 |

Field and method lookup remain measurable on this small host-driven graph. The graphs do not establish which individual callback to change. Automatic dispatch enters the Java target from JNI. Explicit dispatch can run host code outside a JNI entry, so the two JNI graphs cover different fractions of total host CPU.

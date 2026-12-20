# Planar control stability

## Instantaneous reference

These are synthetic closed-loop measurements. The original Voyager report records 95 changes of axes and 11 isolated lateral inputs over 242 ticks. It does not contain a raw trace or separate actual reversals from changes between forward and diagonal motion.

The fixture integrates the applied velocity for three seconds. The first second follows the mean of the forward and diagonal unit vectors. The second follows the forward axis. A lateral perturbation of alternating sign and magnitude 0.015 affects the requested velocity on those two segments. The final second requires an immediate protected turn toward the right. The trajectory reference itself stays noise-free. The discrete baseline uses the existing eight-direction projector. The analog reference clamps the requested velocity to the unit disk. These are unit-speed controls on a flat plane with direct response. Both receive the same guide in three rotated frames.

An axis change counts a tick where either component changes sign category, including zero. A reversal requires a strict sign flip on a component. An isolated press has a nonzero lateral component surrounded by zero lateral components. Peak error is the largest Euclidean distance to the time-matched guide after integration. Arrival requires final error at most 0.005. No run stopped, delayed the protected turn or missed arrival.

| Rate | Control | Changes | Reversals | Isolated | Peak error | Final error |
|---|---|---:|---:|---:|---:|---:|
| 20 Hz | Discrete | 21 | 0 | 10 | 0.019134 | < 0.000001 |
| 40 Hz | Discrete | 41 | 0 | 20 | 0.009567 | < 0.000001 |
| 80 Hz | Discrete | 81 | 0 | 40 | 0.004784 | < 0.000001 |
| 20 Hz | Analog | 21 | 20 | 0 | 0.000757 | 0.000112 |
| 40 Hz | Analog | 41 | 40 | 0 | 0.000391 | 0.000112 |
| 80 Hz | Analog | 81 | 80 | 0 | 0.000218 | 0.000112 |

The same change count hides two different problems. A rule that penalizes sign reversal alone cannot remove the alternating forward and diagonal commands. Holding one direction indefinitely introduces lateral drift. Compare tracking error and the duration of a confirmed input alongside switching cost.

The baseline handoff, danger and stale-input checks exercise a host veto. The instantaneous projection has no clock, ownership or receipt input. It cannot verify freshness or manage control transfer on its own.

The [before FlameGraph](autonomy-controls-instant.svg) uses Linux x64 GCC with optimization level 2, debug symbols and frame pointers, user CPU at 799 Hz, and the pinned FlameGraph scripts. The `profile` run repeats all 18 routes 2,400 times. The projector accounts for 71.1% inclusive and 9.3% exclusive period weight. Vector length accounts for 44.9% inclusive and exclusive, including the fixture's error measurement. These are sample proportions for the full loop.

## Optional planar drive

[Planar drive](../cpp/control/planar-drive.md) explicitly consumes the applied input associated with the current observation. The alternative of a fixed hold interval could delay mandatory turns. [MathWorks on hysteresis](https://uk.mathworks.com/help/simulink/slref/relay.html) motivates distinct switch and hold decisions. [WPILib on rate limits](https://docs.wpilib.org/en/stable/docs/software/advanced-controls/filters/slew-rate-limiter.html) explains why input streams require separate histories. [Nav2 velocity smoothing](https://github.com/ros-navigation/navigation2/blob/main/nav2_velocity_smoother/src/velocity_smoother.cpp) illustrates measured feedback and command expiry. This implementation keeps the confirmation with the actuator and passes it by value. It never advances an internal clock or assumes delivery.

The fixture uses position and velocity weights 0.2 and 1, zero effort and exit weights, a reversal charge of 0.1 and a maximum preference duration of 0.25 seconds. The discrete switch charge is 0.09. Analog uses 0.00002 and a 0.02 component dead zone. That dead zone alone suppresses small straight-line corrections, so the analog result reflects the combined settings. The simulated plant derives velocity from the axes independently of the predicted values.

| Rate | Control | Changes | Reversals | Isolated | Peak error | Final error |
|---|---|---:|---:|---:|---:|---:|
| 20 Hz | Discrete | 11 | 0 | 0 | 0.019134 | < 0.000001 |
| 40 Hz | Discrete | 21 | 0 | 0 | 0.009567 | < 0.000001 |
| 80 Hz | Discrete | 41 | 0 | 0 | 0.004784 | < 0.000001 |
| 20 Hz | Analog | 2 | 0 | 0 | 0.000625 | 0.000341 |
| 40 Hz | Analog | 2 | 0 | 0 | 0.000313 | 0.000194 |
| 80 Hz | Analog | 2 | 0 | 0 | 0.000156 | 0.000116 |

All 18 runs arrived without stopping and took the protected exit on the first required tick. The analog endpoint moved slightly farther from the reference at every cadence while peak error decreased. The five reference categories and five policy categories passed on Windows Release and Linux Debug x64. They cover actual turns and reversals, manual and safety vetoes, stale and absent feedback, new authorities, discontinuity, constrained exit speed, turn and acceleration limits, and 359 rotated headings in both modes. Feedback tests supply missing or mismatched evidence directly. End-to-end lost receipt processing is covered separately by [RobotJourney](autonomy-java-journey.md).

## Cost

Thirteen alternating Windows Release process pairs ran `measure` and `drive-measure`. Each process discarded the first batch and timed 500 batches of 2,520 decisions including plant updates and checks. Per-decision batch means had a median / p95 of 93.9 / 106.0 ns for instantaneous control and 379.8 / 402.8 ns for the drive. The median paired increase was 285.3 ns. Across seven further launches per mode the median / maximum whole-process CPU times were 125.0 / 140.6 ms and 484.4 / 484.4 ms. This includes startup, output and warmup. There is no heap allocation, retained controller or work-credit charge in either selector. The optional policy uses one caller-owned feedback value per body and fixed-size stack values.

The [after FlameGraph](autonomy-controls-drive.svg) uses the same sampling configuration and `drive-profile` workload. Selection accounts for 76.1% inclusive and 49.0% exclusive period weight. Vector length accounts for 22.1% inclusive and exclusive. The implementation reuses identical view and facing projections and compares squared bounds where representable. The additional scoring work is opt-in. The original projection remains available.

## Java transport

[PlanarControls.drive](../java/control/planar-drive.md) delegates selection to C++ with JNI revision 130. The six binding categories and the JNI export check passed with the Windows Release and Linux Debug libraries on x64. With JDK 25 and `-Xcheck:jni`, the shared parity runner's `--controls` mode matched all 2,520 decisions on each platform. It checks cadence, actuation, tick, both axes, turn rate rounded to nine decimal places and the retention flag. The fixture also compares predictions with observed positions within 1e-12. Its three views are fixed per run. Separate checks cover nonzero yaw, acceleration limits, feedback identity, phase resets, vetoes and unreachable exits. The 18 Robot command and receipt rows still match on each platform.

For the JNI microbenchmark, repeat one discrete decision with the same fixed direction and view, no receipt history, and preconstructed records. The projection takes direction and view only. The drive additionally converts the observation, target, limits and weights, predicts a step and returns the command. This isolates the public call cost from the closed-loop route workload.

Run `measure` and `drive-measure` in the Java planar control contract on the same absolute Windows Release DLL path. Alternate nine fresh JVM pairs with `-Xbatch -XX:TieredStopAtLevel=1`. Each JVM warms up 20 batches and measures 100 batches of 1,000 calls. Timings are batch means per call. All checksums passed.

| Metric | Projection | Optional drive |
|---|---:|---:|
| Median / p95 wall time | 4.55 / 5.49 µs | 17.83 / 19.93 µs |
| Mean thread CPU | 4.58 µs | 18.02 µs |
| Median thread allocation | 136 bytes | 192 bytes |

Median paired overhead was 13.31 µs per decision. The thread allocation counter excludes JNI and VM native memory. No controller storage is retained across JNI calls. These figures do not represent total application memory or latency.

The [before JNI FlameGraph](autonomy-controls-java-measure.svg) and [after JNI FlameGraph](autonomy-controls-java-drive-measure.svg) cover the corresponding 120,000 calls with Linux Debug, frame pointers, user CPU at 799 Hz, and the same JVM compilation flags. Each graph starts at the JNI entry. `GetFieldID` grew from 20.4% inclusive / 2.3% exclusive to 34.1% / 3.2%. The native drive selector accounts for 15.8% / 1.9%. Field lookup is a candidate for the shared binding cost investigation. These captures do not establish that a cache would be safe or beneficial across loaders.

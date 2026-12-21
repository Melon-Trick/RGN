# Differential-drive qualification

The [C++](../cpp/missions/differential.md) and [Java](../java/missions/differential.md) journeys use the existing sampled model, one finite host source, LPA*, a physical validator and a command target. Each case offers all three trajectories to the planner. The host gives the straight path a lower length cost. It never picks a winner based on the scenario ID. The expected side is asserted after settlement.

## Model and limits

[WPILib](https://docs.wpilib.org/en/stable/docs/software/kinematics-and-odometry/differential-drive-kinematics.html) defines the wheel separation for converting chassis motion into wheel speeds. The [differential drive equations](https://www.roboticsbook.org/S52_diffdrive_actions.html) relate the average and difference of those speeds to body motion. [ROS 2 control](https://control.ros.org/rolling/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html) distinguishes encoder feedback from open-loop odometry. [OMPL motion validation](https://ompl.kavrakilab.org/classompl_1_1base_1_1MotionValidator.html) motivates checking travel between states. The fixture uses no external controller dependency.

The body starts and ends stationary, heading +X. The straight path is 4√3 m and the turns use radius 2 m. The mirrored programs each cover four 60° arcs in 32 ticks. Each tick lasts 0.25 s. The target integrates wheel travel under linear speed ramps and the sampled reference is generated independently from analytic segment distances. The simulated encoders track wheel commands exactly. They supply no evidence about physical slip, forecast errors, latency or real-world actuator response.

We use a 0.5 m track, a 0.6 m/tick wheel speed limit, 0.15 m/tick² acceleration limit and a 2 m minimum turn radius unless changed below. With left and right wheel distances l and r, require (l + r)/2 ≥ R × |l − r| / 0.5 within 1e-12 m. This checks constant-curvature intervals even at very low speed. In a straight interval the angular displacement vanishes. Between arcs both wheel speeds reach zero, without releasing ownership.

The robot and obstacle have radii of 0.35 m each. For every candidate and each applied advance the host checks the distance between the swept centre boxes over that same tick. The robot's axes are monotone within each tick. The obstacle travels linearly at x = 2√3. The lower bound must exceed 0.7 m. Overlap can conservatively reject a possible trajectory. The test only establishes feasibility among these three programs with a known synchronized forecast.

## Observed results

[Wheel outputs and observed states](autonomy-differential.csv) use millionths for wheel speeds, heading in radians, positions in metres and velocities in metres per tick. The side is zero for straight, +1 for positive Z and −1 for negative Z. Sequence 1 is begin, then sequences 2 through 33 are advances. The last column indicates release. Lower bounds below were recomputed from rounded coordinates.

| ID | Obstacle Z at tick t or changed constraint | Selected path | Wheel peak | Minimum centre separation bound | Effects |
|---|---|---|---:|---:|---:|
| 1 | 4 + 0.3t | Straight | 0.433013 | 5.283 m | 33 |
| 2 | 0.45 + 0.3(t − 16) | Negative | 0.589049 | 1.081 m | 33 |
| 3 | Reverse the sign of case 2 | Positive | 0.589049 | 1.081 m | 33 |
| 4 | 6(t − 15.5) | No path | — | — | 0 |
| 5 | Case 2, minimum radius 2.1 m | No path | — | — | 0 |
| 6 | Case 2, wheel cap 0.52 m/tick | No path | — | — | 0 |

All three arrivals have zero wheel speeds, zero body velocity, heading zero and released ownership at 8 simulated seconds. Case 4 rejects all three paths even though the obstacle is at least 3 m from the centreline at every integer tick. Cases 5 and 6 require the validator to report a collision on the direct path and the respective actuator refusal on a detour. The host cannot turn an infeasible route into a successful trip by clipping the wheel command.

Windows x64 Release and Linux x64 Debug under WSL each passed 16 selected native categories, including the sampled model, journey delivery and replay. Checked JNI matched 99 wheel and observation rows on each platform. Native exports matched across systems. Explicit and automatic effects, work and validation counts agreed within each language. All six recordings replayed without target effects in each language. The captures used 26,132 bytes per arrival and 1,011 bytes per refusal.

Ten comparator tests passed on each platform. Independent integration checks use the rounded wheel records to verify acceleration, turn radius, yaw, velocity, chord displacement, obstacle separation at observation times and final rest. Mutation tests corrupt wheel speed, acceleration, radius, turn, position, velocity and release. Regression comparisons also matched 136 character rows, 112 mixed-terrain rows, 2,520 planar decisions, 18 standard rows and five replay files. These checks cover separate offline replays and cross-language output parity. They do not imply that changing commands while reusing historical receipts is valid.

## Release measurements

Seven alternating process pairs per language on Windows x64. The automatic target and explicit dispatch with recording use the same programs and host. No production runtime was changed for this scenario. The comparison measures delivery modes. Timings start before opening a journey on a captured source and include planning, validation, execution, callbacks and settlement. Model construction, topology capture, offline replay, Java byte export and simulated time delays are excluded. Entries show median / p95. No command or observed movement occurred on the three refused routes.

### C++ in microseconds

Each process ran 120 trips per case and dropped 20 warmups, giving 700 observations per cell. Whole-process CPU, including warmup and fixture setup, was 31.250 / 46.875 ms for automatic and 46.875 / 78.125 ms for recorded delivery.

| ID | Auto command | Auto motion | Auto end | Explicit command | Explicit motion | Explicit end |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 55.8 / 60.6 | 56.95 / 62.1 | 83.9 / 90.7 | 57.05 / 60.9 | 58.3 / 62.2 | 89.45 / 95.6 |
| 2 | 28.7 / 32.2 | 29.9 / 34.1 | 58.7 / 64.6 | 28.9 / 31.3 | 30.2 / 33.0 | 63.3 / 68.0 |
| 3 | 28.7 / 34.9 | 29.8 / 36.0 | 58.5 / 67.5 | 29.35 / 47.9 | 30.6 / 49.7 | 63.3 / 98.6 |
| 4 | — | — | 14.7 / 21.7 | — | — | 15.3 / 25.9 |
| 5 | — | — | 9.9 / 10.4 | — | — | 10.3 / 14.5 |
| 6 | — | — | 10.9 / 11.5 | — | — | 11.2 / 12.0 |

### Java in milliseconds

JDK 25 batch compilation, tier 1. Each JVM ran 21 trips per case and dropped six warmups, giving 105 observations per cell. The first case has wider tails. It checks all feasible programs and has more full-interval validations than the crossing cases.

| ID | Auto command | Auto motion | Auto end | Explicit command | Explicit motion | Explicit end |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 7.005 / 9.018 | 7.076 / 9.099 | 8.954 / 18.529 | 7.219 / 9.501 | 7.296 / 9.659 | 9.584 / 23.059 |
| 2 | 3.178 / 3.899 | 3.243 / 3.965 | 5.125 / 6.074 | 3.322 / 4.167 | 3.401 / 4.260 | 5.659 / 6.703 |
| 3 | 3.195 / 4.075 | 3.260 / 4.140 | 5.192 / 6.026 | 3.231 / 4.540 | 3.306 / 4.621 | 5.555 / 6.829 |
| 4 | — | — | 1.442 / 2.135 | — | — | 1.437 / 1.685 |
| 5 | — | — | 0.793 / 1.088 | — | — | 0.806 / 1.053 |
| 6 | — | — | 0.907 / 1.269 | — | — | 0.928 / 1.403 |

### Counters

| ID | Native allocations / peak bytes | Checks | Native / Java work | Java mean CPU ms auto / recorded | Java median allocated bytes auto / recorded |
|---|---:|---:|---:|---:|---:|
| 1 | 59 / 4,497 | 16 | 3,008 / 3,105 | 9.226 / 9.524 | 542,304 / 551,304 |
| 2 | 47 / 4,497 | 10 | 1,356 / 1,407 | 5.357 / 5.952 | 308,208 / 317,208 |
| 3 | 47 / 4,497 | 10 | 1,356 / 1,407 | 5.060 / 5.952 | 308,208 / 317,208 |
| 4 | 40 / 4,169 | 6 | 580 / 606 | 1.637 / 1.042 | 84,328 / 84,664 |
| 5 | 40 / 4,169 | 6 | 270 / 296 | 0.893 / 0.893 | 42,664 / 43,000 |
| 6 | 40 / 4,169 | 6 | 330 / 356 | 1.339 / 1.190 | 50,728 / 51,064 |

The host owns the topology, so generated source residence is zero. Native counters cover the journey memory resource. The three sampled traces have separate 64 KiB limits per model. The reported peaks exclude their storage, host and JVM containers, fixed controls and recording buffers. Java counts calling-thread allocations and additional work at the binding. The p95 allocations match the medians except for case 2 with 48 extra bytes per mode. CPU counters have coarse resolution.

## Sampled cost

Linux Debug, perf user CPU at 399 Hz with frame pointers. The [native automatic](autonomy-differential-target.svg) and [native recorded](autonomy-differential-recorded.svg) graphs start at main and cover 1,600 journeys per case with 1,179 / 1,416 raw samples. The [Java automatic](autonomy-differential-java-target.svg) and [Java recorded](autonomy-differential-java-recorded.svg) graphs start at the first RGN JNI entry and cover 100 journeys per case with 1,174 / 1,265 raw samples. JVM frame pointers were preserved. Entries are inclusive / leaf percentages of period weight. Stack families overlap.

| Family | Native auto | Native recorded | Java auto | Java recorded |
|---|---:|---:|---:|---:|
| Advance | 51.7 / .4 | 41.2 / .4 | 67.5 / 0 | 64.1 / .1 |
| Step | 22.3 / 0 | 19.0 / .1 | 39.2 / 0 | 37.0 / 0 |
| Preparation | 28.7 / 4.6 | 22.3 / 3.1 | 52.7 / 0 | 51.8 / .1 |
| Validation | 1.0 / 0 | 1.6 / .1 | 50.4 / .2 | 49.2 / 0 |
| Capture | 0 / 0 | 0 / 0 | .6 / .1 | 1.1 / 0 |
| Admission | .5 / 0 | .4 / 0 | .2 / 0 | .1 / 0 |
| Sampling | 9.2 / 2.5 | 7.5 / 2.1 | 21.9 / .1 | 20.7 / .3 |
| Bounds | 5.5 / 1.7 | 4.0 / .8 | 11.0 / 0 | 11.9 / .5 |
| Trace writer | 0 / 0 | 16.0 / .1 | 0 / 0 | 1.9 / 0 |
| JNI field lookup | — | — | 7.2 / .9 | 8.6 / 1.0 |
| JNI method lookup | — | — | 8.8 / .2 | 9.6 / .1 |

The host asks for both bounds and end velocity at each tested interval, up to 32 pairs per validation. The JNI graphs include the cost of those calls. Smoothing is disabled. Delivery outside JNI and Java host work can fall outside the selected stacks. These are diagnostic samples on synthetic trajectories, without a speedup or real-time guarantee.

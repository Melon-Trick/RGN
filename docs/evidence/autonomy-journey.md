# Standard Robot journey, native validation

The [journey preset](../cpp/missions/journey.md) builds one action with one exclusive claim and distinct arrival, failure and cancellation states. The host resolves a typed destination key. The same Robot, session and movement authority serve manual and standard navigation. The preset retains the last ticket, reports and available observation or stop proof before a terminal poll can release the attempt.

## Checks

Eleven Robot categories passed on Windows x64 Release and Linux x64 Debug. The original five cover profile, arrival, stop, resources and isolation. The six additional categories cover the following.

| Category | Observed result |
|---|---|
| Journey arrival | Ground and Volume both reached the observed goal and released control. Denying publication credits preserved the arrival and ticket through a later successful retirement. |
| Receipts | A foreign sequence, an unknown result, repeated ticks and a duplicate could not resubmit the effect. A thrown callback after a successful begin was reconciled once. |
| Cancellation | Stop before any command, after begin and during motion. A zero-credit tick did not unlatch cancellation. Closing after a lost begin reconciled and interrupted the same owner. |
| Refusal | Plan, machine and action byte limits, incompatible custom mission, missing observation, unsupported session and failed attempt allocation. A late cancellation did not erase the rejection ticket. |
| Isolation | Shared geometry, two body identities. A foreign receipt failed. One body stopped while the other completed. |
| Parity | The manual and standard native traces matched on all 18 rows including command type, sequence, observed position and time at six decimal places and release flag. Both ended with a confirmed arrival. |

Use the navigation session contract executable and the CTest filter `^rgn\.robot-`. On Linux the last two categories were also run directly as `robot-journey-isolation` and `robot-journey-parity` because the local test inventory was configured before those entries were added. Compare the latter's `rgn-mission` rows against `robot-parity`. The [binding comparison](autonomy-java-journey.md) extends both traces to Java.

## Windows Release

Run 21 fresh process pairs alternating `robot-manual 6` and `robot-standard 6`. Each repetition executes Ground and then Volume. Discard the first two repetitions per process for timing, leaving 84 trials per cell. All 504 journeys including warmups reached their destination. Start just before building the mission, with geometry, context, profile and simulated body already available. First command is measured before target submission, first motion on changed position, release after confirmation. The manual path explicitly polls the mission. The standard path uses the target overload. Neither driver sleeps between observations.

| Domain | Path | First command median / p95 ms | First motion median / p95 ms | Release median / p95 ms |
|---|---|---:|---:|---:|
| Ground | Manual | 0.836 / 0.887 | 0.840 / 0.893 | 0.855 / 0.920 |
| Ground | Standard | 0.847 / 0.877 | 0.851 / 0.882 | 0.867 / 0.898 |
| Volume | Manual | 13.895 / 14.565 | 13.902 / 14.573 | 14.068 / 14.739 |
| Volume | Standard | 13.989 / 14.633 | 13.996 / 14.640 | 14.175 / 14.819 |

Median paired first-command differences were +0.012 ms on Ground and +0.066 ms on Volume. Process CPU measured by GetProcessTimes across all six repetitions, setup and shutdown was 93.75 ms median and 109.38 ms p95 on both paths. That counter is too coarse to resolve individual ticks. Percentiles use nearest rank.

| Domain | Path | Tracked allocations | Peak bytes | Live bytes after settlement | Planning / execution credits |
|---|---|---:|---:|---:|---:|
| Ground | Manual | 257 | 39,926 | 8,104 | 8,969 / 99 |
| Ground | Standard | 258 | 39,926 | 8,168 | 8,969 / 99 |
| Volume | Manual | 5,580 | 29,541 | 8,036 | 523,062 / 1,003 |
| Volume | Standard | 5,581 | 29,605 | 8,100 | 523,062 / 1,003 |

The standard definition has a fifth state for terminal cancellation. The manual fixture uses four states and supports resumption. The observed cost includes one extra allocation and 64 additional live bytes on the fixture resource. The counters exclude stack values, allocator metadata and memory outside that resource. The journey retains a fixed-size report by value. These tests establish equivalent outcomes and measure overhead. They do not predict Voyager frame time.

## Linux CPU profiles

[Manual before](autonomy-journey-robot-manual.svg) and [standard after](autonomy-journey-robot-standard.svg) include 24 repetitions of both domains using the corresponding command above with count 24. The baseline was captured before implementing the preset. Use Linux Debug, perf user CPU clock at 199 Hz, DWARF stacks of 32,768 bytes and a 48 MB capture ceiling. Collapse with the pinned FlameGraph tools, retain process names beginning with `rgn.` and use period weight with minimum width 2.5. The captures contained 390 and 399 samples respectively.

| Frame | Before inclusive / self | After inclusive / self |
|---|---:|---:|
| RobotJourney tick | Absent | 95.99% / 0.00% |
| Robot nextAction | 95.38% / 0.00% | 94.24% / 0.00% |
| MovementSearchSpace inspect | 67.69% / 0.00% | 70.68% / 0.00% |
| Tree visit | 33.59% / 2.56% | 37.09% / 3.26% |
| prepareMovement | 21.79% / 0.26% | 19.80% / 0.25% |

The wide tick includes the native planning it calls. Inclusive percentages overlap. No exclusive tick sample was captured, which does not establish zero cost. Candidate inspection and Volume traversal remain the largest measured contributors in these fixtures. No search work or callback reduction is claimed.

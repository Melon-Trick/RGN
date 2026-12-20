# Regional navigation before Robot integration

The Windows x64 Release baseline passed 21 targeted CTest cases after the planar controls change. Each row lists the exact suffixes used with its test family.

| Family | Cases | Scope |
|---|---|---|
| rgn.regional-movement | rolling, handoff, handoff-refusals, handoff-budget | Transfer a window under a bounded residence allowance and refuse invalid transfers. |
| rgn.native-regional | renew-ground, renew-volume, renew-refusals, renew-revoked | Renew frontier permissions and handle revocation. |
| rgn.native-regional | restart-ground, restart-volume, restart-refusals, restart-stationary | Restart from an observed stop or reject the departure. |
| rgn.native-regional | streaming-pressure, streaming-revision-barrier, streaming-revision-leases, streaming-recovery-ground, streaming-recovery-volume | Bound concurrent demand, preserve pinned detail and resume after data becomes available. |
| rgn.joined-movement | regional-relay, regional-revoked, regional-streamed, regional-streamed-profile | Relay across joined providers and check revocation and streamed composition. |

The [regional API](../cpp/coordination/README.md) already separates route selection, data acquisition, physical refinement and execution. A regional plan can stage one successor on the current execution. The streaming service accepts an awaited key and ordered corridor and retains the cache leases needed by active work.

The [standard Robot journey](../cpp/missions/journey.md) resolves an endpoint pair and records success when its session has arrival evidence, released authority and no pending command. Passing a local endpoint as the mission goal would make local completion indistinguishable from destination completion. The tests above exercise regional primitives. They do not prove that the standard Robot journey keeps one global destination or manages recovery across a sequence of windows.

## What the first endpoint proves

The four new native categories run on both Ground and Volume. In `probe-local` the host selects three legs, prepares only the first and lets the physical execution finish. The observed state matches the first port, the owner is released and no detail remains resident. The route still has two legs left. This is correct for the requested physical window. A mission needs independent evidence of the final route state before reporting success.

The other three categories cover the same length of route. Each prepares the first two windows before moving.

* **Ready** transfers twice without changing execution.
* **Late** removes a required region at the first frontier. The owner brakes, reconciles an unknown receipt and releases the windows. The host waits three simulated ticks and resumes from a confirmed stop.
* **Stale** changes the region revision. The host declines the old transfer without moving, then uses the same stop protocol and streams fresh detail. The declined transfer counts as a submitted command.

All six reach the expected full final state. The first frontier is at simulated time 6 on Ground and 12 in Volume. A unit-speed body braking at one unit per second squared needs one second and half a distance unit. Reserving one full braking tick gives reference times 5 and 11. These are comparison points for scheduling. This fixture actually checks space for braking beyond the frontier. It cannot certify a production deadline.

## Windows x64 Release baseline

Run `rgn.native-regional-contracts probe-profile` in a fresh process for each series, with three warmups followed by 21 samples. Rows give wall time in milliseconds as median / nearest-rank p95. Each clock starts before fixture setup. First command includes route selection, preparation and admission. First motion ends at the first observed position change. Preparation sums successful refinement calls over all legs, including replacement guides. Total includes checks, retries and diagnostic output. Process CPU over the six cases was 156.25 / 156.25 ms at the coarse resolution of GetProcessTimes. No JNI, external network or real-time waits are involved.

| Domain | Input | First command | First motion | Preparation | Total |
|---|---|---:|---:|---:|---:|
| Ground | Ready | 28.866 / 29.587 | 28.871 / 29.593 | 37.053 / 37.789 | 37.257 / 38.051 |
| Ground | Late | 28.540 / 29.488 | 28.543 / 29.491 | 51.142 / 52.412 | 53.194 / 54.498 |
| Ground | Stale | 27.078 / 28.064 | 27.080 / 28.066 | 38.991 / 39.220 | 46.449 / 47.340 |
| Volume | Ready | 2.003 / 2.101 | 2.004 / 2.103 | 2.899 / 2.971 | 2.987 / 3.064 |
| Volume | Late | 1.946 / 1.981 | 1.947 / 1.983 | 3.753 / 3.844 | 3.881 / 3.967 |
| Volume | Stale | 1.967 / 2.147 | 1.968 / 2.148 | 3.785 / 4.010 | 3.966 / 4.193 |

The following counters were identical across all measured runs. Allocation counts and peak live bytes cover the instrumented detail and summary memory resources, respectively. Joint bytes cover the simultaneous windows at handoff. The streamed cases separately consumed 120 streaming credits and four upstream allocations with a cache peak of 3,150,048 bytes each. Route credits exclude that stream budget. The cache and direct provider charge different work, so comparing their route counters alone would be misleading.

| Domain | Input | Commands | Stops | Transfers | Route credits | Allocations | Peak bytes | Joint bytes |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Ground | Ready | 24 | 0 | 2 | 1,692,840 | 728 / 9 | 93,896 / 688 | 48,800 |
| Ground | Late | 28 | 1 | 1 | 2,642,989 | 1,059 / 17 | 106,984 / 688 | 48,800 |
| Ground | Stale | 29 | 1 | 1 | 425,043 | 630 / 17 | 68,112 / 688 | 42,528 |
| Volume | Ready | 51 | 0 | 2 | 92,482 | 1,790 / 9 | 11,960 / 688 | 2,272 |
| Volume | Late | 55 | 1 | 1 | 124,726 | 2,414 / 17 | 11,960 / 688 | 2,272 |
| Volume | Stale | 56 | 1 | 1 | 120,587 | 2,353 / 17 | 10,280 / 688 | 544 |

## Linux x64 diagnostic

The four new categories passed under WSL Linux Debug. The [baseline FlameGraph](autonomy-regional-before.svg) covers one six-case run with frame pointers and user CPU sampling at 399 Hz (250 samples). The best-first advance path accounts for about 94% inclusive. Movement expansion accounts for 78% inclusive and the Ground source incident path for 71% inclusive, about 1% at the leaf. These nested costs overlap. The trace identifies search during refinement as the main contributor in this fixture. It cannot resolve the cost of a single streaming decision.

## Streaming priority

The [optional native forecast](../cpp/coordination/README.md#when-to-request-the-next-region) feeds the same stream as an explicit observation. The 13 targeted tests passed in Windows x64 Release and Linux x64 Debug. They cover the four probes above plus priority, pressure, withdrawal, worker, edits, both revision cases and both streaming recovery cases. Seven timing inputs cover late preparation, the exact threshold, changes to speed and braking, and rest at or away from the limit. Six invalid or unrepresentable inputs produce no prediction. The priority and pressure tests exercise actual submission order, duplicate keys, queue refusal, work exhaustion and borrowed detail with predicted demand.

For `profile-priority`, each process runs 10,000 pairs of the priority and pressure fixtures. The baseline uses the original explicit priorities. The comparison computes three predictions per pair and expects the same keys, queue order and outcomes. Both runs include construction and cache checks. Each prediction and conversion uses constant space, no allocation and no additional stream credits. The benchmark has no movement commands or arrivals. The six-route baseline above measures the separate physical workload.

Windows Release, three warmup pairs followed by 21 alternating pairs, in milliseconds per process (median / nearest-rank p95).

| Input | Timed loop | Process CPU |
|---|---:|---:|
| Explicit priority | 310.928 / 323.638 | 312.500 / 328.125 |
| Predicted priority | 306.811 / 318.264 | 312.500 / 328.125 |

Paired wall time changed by −1.38% at the median and +1.01% at p95. This gives no reliable speedup claim. The Linux Debug [before](autonomy-priority-before.svg) and [after](autonomy-priority-after.svg) profiles use frame pointers and 799 Hz user CPU sampling (1,573 and 1,673 samples). Sparse volume construction dominates both, at 78.4% and 77.5% inclusive, 9.2% and 7.9% exclusive. Stream advance accounts for 11.0% and 10.5% inclusive, 0.2% and 0.1% exclusive. Prediction appears in about 0.12% of the second profile, too few samples for an isolated latency estimate.

The forecast supplies a priority to a caller. The standard Robot journey still needs to connect observations, destination and recovery to this service.

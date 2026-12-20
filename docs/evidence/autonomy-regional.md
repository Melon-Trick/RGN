# Regional navigation with Robot

## Decisions and trade-offs

A separate mission per window would break the association between the final goal and physical receipts. RGN retains one action ticket, the abstract corridor, one current window and at most one incoming window. It requires the first successor before departing. This increases initial preparation time and avoids committing to an unprepared boundary. Later windows can load during movement. The design draws on the goal lifecycle of [ROS 2 Actions](https://design.ros2.org/articles/actions.html), the [Detour corridor](https://recastnav.com/classdtPathCorridor.html) and the stable destination in [D* Lite](https://idm-lab.org/bib/abstracts/papers/aaai02b.pdf). Regional search and approved restarts use the static strategy selected by the profile.

A fixed lookahead depth misses the deadline implied by speed and braking. Keep corridor order as in [Detour](https://recastnav.com/classdtPathCorridor.html), consider speed as in [Regulated Pure Pursuit](https://arxiv.org/pdf/2305.20026) and reserve braking distance as motivated by the [Dynamic Window Approach](https://publications.ri.cmu.edu/storage/publications/pub_files/pub1/fox_dieter_1997_1/fox_dieter_1997_1.pdf). RGN estimates useful time by subtracting reaction time and braking distance divided by speed from the time to the frontier. This assumes constant speed until braking. Reevaluate with each observation. The estimate promotes only the first pending region in the shared queue. It grants no physical permission.

Renew within the observed physical envelope or obtain a confirmed stop and explicit permission to restart. This preserves the same action, destination and cumulative limits through replanning. The host can reject a remesh without a trustworthy mapping. A new execution never takes over an unresolved command.

## Baseline contracts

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

## Native Robot handoffs

The [regional journey](../cpp/missions/regional.md) retains the typed action and terminal state while one physical execution accepts successive windows. Each accepted transfer advances the cursor exactly once. A missing dependency carries a priority and its original ticket to the host. A stopped body still requires a separate restart protocol.

Windows x64 Release and Linux x64 Debug each passed 44 targeted CTest categories. The selection covers the 11 local Robot categories and the native regional families named robot, probe, streaming, renew, restart, moving and repair. Only the five new regional Robot categories exercise this integration.

| Category | Evidence |
|---|---|
| Ground and Volume | One window, three windows, delayed geometry before departure and a four-window route with a missing region during motion. The manual and Robot runs compare all 24 Ground and 51 Volume commands including order, execution, model and regional revisions, permit, observed state, interval, endpoints and release flag. |
| Refusals | Two missing-data notifications before bounded failure, another ticket's permit, wrong terminal host state, topology edit inside the permit callback, throwing permit service. None publishes a movement. |
| Receipts | Foreign then unknown transfer receipt, cancellation, revoked permission, topology superseded before the final acknowledgement and topology edited after a confirmed arrival. |
| Resources | Insufficient planning work, zero execution work and zero window allowance fail independently. The upstream tracking resource returns to zero on teardown. |

### Cost of the ready route

Compare the manual three-window fixture at revision `705393264` with the regional Robot tick loop. Both use the same maps, clocks, profile settings, A* and physical host. The manual driver selects and stages its own windows. Robot adds a mission, a private route view and provider callbacks. Neither timed path records the optional command comparison vector. Run three warmup pairs and 21 measured pairs in alternating order on Windows x64 Release. Values are median / nearest-rank p95 in milliseconds. Each process runs Ground then Volume. Process CPU was 46.875 / 62.500 ms manual and 46.875 / 46.875 ms Robot, too coarse to distinguish small changes.

| Domain | Driver | First submission | First observed motion | Total |
|---|---|---:|---:|---:|
| Ground | Manual | 30.042 / 30.807 | 30.047 / 30.811 | 38.792 / 39.716 |
| Ground | Robot | 29.830 / 30.775 | 29.835 / 30.780 | 38.608 / 39.812 |
| Volume | Manual | 2.108 / 2.332 | 2.110 / 2.334 | 3.098 / 3.365 |
| Volume | Robot | 2.156 / 2.340 | 2.158 / 2.342 | 3.188 / 3.450 |

Both drivers perform two handoffs and reach the same final state. Navigation work is unchanged. Ground splits 1,692,840 credits into 1,692,602 planning and 238 execution. Volume splits 92,482 into 92,055 and 427. Robot setup, mission polling and receipt processing consume 259 and 313 additional outer credits respectively. Peak joint window bytes match at 48,800 and 2,272. Robot's instrumented upstream peaks at 101,209 and 19,273 bytes with 772 and 1,834 allocations. The manual driver tracks detail and summary separately, with 737 and 1,799 combined allocations. Host-owned objects and external memory remain outside these counters.

Linux Debug user CPU [manual](autonomy-handoff-before.svg) and [Robot](autonomy-handoff-after.svg) profiles used frame pointers and 999 Hz sampling. In these short runs (164 and 179 samples), static plan advance accounts for 93.9% and 92.2% inclusive, with no samples directly at its leaf. Movement expansion accounts for 72.0% and 72.6% inclusive. The samples locate the dominant stage but cannot resolve a small orchestration overhead.

### Existing local Robot path

The same paired procedure on the local standard journey produced the following results. This fixture uses different worlds and an incremental search session. Times end at observed physical release.

| Domain | Version | First submission | First motion | Release |
|---|---|---:|---:|---:|
| Ground | Before | 1.044 / 1.086 | 1.060 / 1.104 | 1.078 / 1.131 |
| Ground | After | 1.062 / 1.109 | 1.081 / 1.135 | 1.102 / 1.162 |
| Volume | Before | 14.970 / 15.984 | 14.978 / 15.992 | 15.162 / 16.197 |
| Volume | After | 14.554 / 15.690 | 14.562 / 15.701 | 14.744 / 15.906 |

Process CPU was 15.625 / 31.250 ms for both. Ground allocations remain 258 with a 39,926-byte peak. Volume allocations remain 5,581 with peak bytes rising from 29,605 to 29,637. Live bytes at settlement increased by 16 on both fixtures. Planning / execution work remains 8,969 / 99 and 523,062 / 1,003 credits. Linux Debug [before](autonomy-regional-robot-before.svg) and [after](autonomy-regional-robot-after.svg) profiles at 399 Hz cover 600 repetitions of each domain (19,780 and 21,068 samples). Session advance accounts for 97.0% and 96.9% inclusive, with no direct leaf samples. The incremental repair session accounts for 96.6% and 96.4% inclusive, 1.0% and 1.2% exclusive.

These are synthetic integrations. No Java parity, automatic resumption after an interruption or production latency guarantee follows from these runs.

## Native regional recovery

Windows x64 Release and Linux x64 Debug each passed 65 targeted CTest categories. The selection covers Robot, following recovery, retargeting, policy and profile consumers, native regional windows, streaming, repair and joined regional movements. The new cases exercise the public C++ journey.

- Both Ground and Volume cover 13 variants each. An offset of 0.125 at the inclusive limit arrives by receipt or by a later observation. Reusing the old permit fails. A 0.25 offset requires a confirmed stop. Tests cover a new world observation with a connector, closure of the preferred future port, an unknown stop receipt followed by reconciliation, refusal, a reused owner, a foreign ticket, cancellation after release, allocation refusal after release and restart exhaustion. The closure test checks the actual duration of the alternate crossing.
- In the mixed fixture a single ticket covers Ground, takeoff, Volume, landing and Ground. Direct and Robot drivers share the same integrator and check every command against the expected phase, owner, revision and permit. Both resident and streamed geometry reach the supported goal at time 8. Revocation of the landing permit results in an observed unowned hover at time 6 in both variants. No leases remain after either outcome. The streamed cases build each geometry once.
- A local renewal screens the deviation in constant time and space. It requests one new permit, then invokes the existing phase validation. A stopped restart discards the obsolete search and performs a new bounded graph search and physical refinement. Planning and execution credits stay cumulative. A refused restart leaves the body stopped. These tests cover known anchor mappings. An unrecognized destination after remeshing must be rejected by the host.

### Recovery measurements

Each process ran the same three-window Ground and Volume routes with small and large offsets. Windows x64 Release used three warm-up pairs then 21 alternating process pairs. Each cell gives median / nearest-rank p95 in milliseconds. The baseline uses the same disturbances with recovery disabled. All baseline runs stopped at the first frontier. All recovered runs reached the physical goal. The different amount of completed work prevents an equal-distance throughput comparison.

| Route | Policy | First command | First observed motion | Settlement |
|---|---|---:|---:|---:|
| Ground small | Before | 37.370 / 55.778 | 37.376 / 55.784 | 37.453 / 55.856 |
| Ground small | Rejoin | 41.892 / 57.749 | 41.904 / 57.756 | 52.799 / 71.332 |
| Ground large | Before | 38.134 / 58.619 | 38.140 / 58.626 | 38.200 / 58.727 |
| Ground large | Restart | 38.301 / 53.214 | 38.311 / 53.221 | 67.207 / 96.365 |
| Volume small | Before | 2.474 / 4.107 | 2.477 / 4.115 | 2.529 / 4.196 |
| Volume small | Rejoin | 2.602 / 3.228 | 2.605 / 3.233 | 3.920 / 4.927 |
| Volume large | Before | 2.748 / 4.974 | 2.752 / 4.981 | 2.791 / 5.051 |
| Volume large | Restart | 2.436 / 3.998 | 2.438 / 4.004 | 5.076 / 7.775 |

Process CPU across all four scenarios rose from 78.125 / 140.625 to 125.000 / 203.125 ms. Windows process accounting is coarse and the first-command measurements vary substantially before any deviation occurs. No speedup is inferred. Counts below were stable across the recorded pairs. Peaks cover the tracked memory resource. The two windows share a single residence cap.

| Domain | Policy | Commands / transfers / stops | Planning / execution credits | Allocations | Peak bytes | Peak window bytes |
|---|---|---:|---:|---:|---:|---:|
| Ground | Before, either offset | 10 / 0 / 1 | 1,344,566 / 73 | 574 | 101,209 | 48,800 |
| Ground | Rejoin | 24 / 2 / 0 | 1,692,602 / 238 | 772 | 101,441 | 48,800 |
| Ground | Restart | 28 / 1 / 1 | 2,364,920 / 257 | 1,045 | 101,441 | 48,800 |
| Volume | Before, either offset | 19 / 0 / 1 | 63,302 / 151 | 1,270 | 19,273 | 2,272 |
| Volume | Rejoin | 51 / 2 / 0 | 92,055 / 427 | 1,834 | 19,505 | 2,272 |
| Volume | Restart | 55 / 1 / 1 | 123,741 / 449 | 2,455 | 19,505 | 2,272 |

Linux Debug [before](autonomy-recovery-before.svg) and [after](autonomy-recovery-after.svg) FlameGraphs use frame pointers and 999 Hz user CPU sampling on the four scenarios (267 and 627 samples). Inclusive shares were 92.5% and 94.3% for plan advance, 92.1% and 94.1% for best-first advance and 77.2% and 73.8% for movement expansion. Each had zero direct leaf samples. The hottest individual leaf after recovery was the finite-number check at 8.9%. These short profiles locate physical search work. They cannot isolate callback latency or justify weakening numerical checks. The benchmark excludes JNI and production host I/O.

### Terminal residence after a refused handoff

The Java permission fixture exposed 1,184 bytes in the last report after denying the first transfer. Native refusal and resource cases reproduced the stale count. An unstarted interruption deliberately defers lease destruction until the next outer operation. The journey copied its last report before the terminal mission receipt released the attempt. It now clears current residence on that successful retirement and preserves transfer and credit counters. No lease lifetime or interruption rule changed.

The targeted selection passed 70 native categories on Windows x64 Release and Linux x64 Debug, including deferred teardown and bounded refusal. Linux Debug [before](autonomy-refusal-before.svg) and [after](autonomy-refusal-after.svg) profiles cover the same five rejected routes at 999 Hz (116 and 74 samples). Plan advance accounted for 93.1% and 89.2% inclusive, both with zero direct samples. This is a reporting fix. These samples cannot measure the cost of the final field update.

## Java regional journeys

The [Java guide](../java/missions/regional.md) uses the [same native owner](../cpp/missions/regional.md). JNI revision 131 reuses the topology and refinement adapters for declared movements, geometry and host sources. A displaced restart exposed a reentrant profile read. The reply now borrows an open profile synchronously on the owner thread. Native code retains the selected movement.

On Windows x64 Release and Linux x64 Debug under WSL, JDK 25 with `-Xcheck:jni` passed the following 17 checks per platform. Both libraries matched all 483 declared JNI exports.

| Selection | Observed result |
|---|---|
| Regional Robot, windows | The low-level and Robot Java drivers produced identical command and observed state pairs for declared (81), Ground (54) and Volume (54) trips. Validation counts and peak window bytes agreed. |
| Permissions and resources | A declined permit, a foreign body and a stale topology blocked departure. Planning, transport and combined window refusals produced no motion. Delayed geometry recovered and persistent misses exhausted the notification allowance. |
| Recovery | A renewed permit covered the observed frontier. Reusing the prior identity failed. A topology edit allowed a remapped restart. A displaced body needed a connector. Missing mapping or connector preserved the observed stop. |
| Registry and source | Each registered search opened and released one guide and three detail queries. Host sources covered available, missing and stale detail. |
| Shared contracts | Ten local Robot cases and the existing regional route suite passed. |

The separate cross-language comparator (`mission_parity.py --regional`) compared 54 commands and observations over one, two and three windows. Rows contain the command kind, sequence, execution identity, window, permit, observation version, time, longitudinal position and velocity, support and release. The constant-speed fixture checks raw Java integration error against 1e-12 before reporting velocity at 1e-12 sensor resolution. Time, position and velocity are printed to six decimal places on both sides. This is a synthetic sensor model. Production tolerances are unchanged. The local comparator also matched 18 commands and receipts and the planar comparator matched 2,520 decisions on each platform.

### Java cost of three ready windows

Windows x64 Release with JDK 25, `-Xbatch -XX:TieredStopAtLevel=1`. Nine alternating process pairs used the same absolute DLL path. Each process ran `JniRegionalRobotContract` with the library path, `manual` or `robot`, 10 warmup rounds and 20 measured rounds in declared, Ground and Volume order. Each row covers 180 successful journeys. Timings start after scene construction, before profile resolution. First command is entry into the common effect handler after reference sampling. First motion is the first measured position change. Total includes settlement and closure. Rows show median / nearest-rank p95 in milliseconds, mean current-thread CPU in milliseconds and Java thread allocated bytes (median and p95 equal).

| Detail and driver | First command | First motion | Total | CPU | Java bytes |
|---|---:|---:|---:|---:|---:|
| Declared manual | 3.910 / 8.881 | 4.125 / 9.058 | 18.388 / 27.401 | 18.056 | 272,776 |
| Declared Robot | 3.697 / 8.285 | 3.934 / 8.540 | 19.152 / 29.774 | 18.750 | 255,808 |
| Ground manual | 9.299 / 18.212 | 9.472 / 18.523 | 22.006 / 35.276 | 21.962 | 283,384 |
| Ground Robot | 9.835 / 16.921 | 10.140 / 17.160 | 23.459 / 37.538 | 21.962 | 262,208 |
| Volume manual | 3.551 / 5.535 | 3.752 / 5.899 | 13.158 / 19.408 | 13.108 | 197,200 |
| Volume Robot | 3.427 / 5.758 | 3.639 / 6.022 | 14.141 / 22.823 | 14.583 | 181,976 |

Both drivers used 29, 104 and 23 validation calls per trip, respectively. Their peaks for combined window residence were 2,368, 3,552 and 480 bytes. Java allocations fell by 6.2–7.7%. Median total time increased by 0.76–1.45 ms with mission ownership and checks. Windows CPU accounting is coarse. Across runs the absolute latencies fluctuated considerably. No general speedup is established. These figures exclude world capture, external I/O and process-wide native memory. Native allocation measurements appear in the earlier sections.

### JNI CPU profiles

Linux x64 Debug, JDK 25 with the same compiler flags and preserved frame pointers, 399 Hz user CPU, frame-pointer unwinding, 10 warmups and 80 measured rounds per domain. The [manual baseline](autonomy-regional-java-manual.svg) and [Robot profile](autonomy-regional-java-robot.svg) include startup and warmup. Keep stacks from the first RGN JNI frame onward (2,748 and 2,624 distinct folded rows). Shares below are inclusive / exclusive percentages of retained period weight. Nested frames overlap.

| Frame | Manual | Robot |
|---|---:|---:|
| Plan advance | 25.6 / 0.0 | 22.7 / 0.0 |
| World revision | 22.6 / 0.1 | 23.4 / 0.1 |
| Best-first advance | 21.9 / 0.0 | 21.3 / 0.0 |

The native journey tick entry accounted for 67.0% inclusive and 0.0% exclusive. JVM shared symbol lookup accounted for 6.6% and 5.9% exclusive. Repeated world metadata checks and field lookup warrant separate measurement in the binding budget work. These stacks cannot isolate real host latency or establish the cause of the original Voyager delay.

# Autonomy handoff

The December 2026 Autonomy work closed six of eight lots before the DSL redesign. Its two field checks remain unverified. The change of workstream does not count as passing them.

| Lot | Evidence |
|---|---|
| A0 | [Ownership review](autonomy-ownership.md) and [repository scan](autonomy-duplication.md) |
| P0.1 | [Native journey](autonomy-journey.md) and [Java journey](autonomy-java-journey.md) |
| P0.2 | [Optional planar controls](autonomy-controls.md) |
| P0.3 | [Regional journeys](autonomy-regional.md) |
| P0.4 | [Replay and simulation](autonomy-replay.md), [Java replay](autonomy-java-replay.md) and [automatic recording](autonomy-auto-trace.md). Real host qualification remains open. |
| P1.1 | [Candidate reach](autonomy-reach.md) and [profiles](autonomy-profiles.md) |
| P1.2 | [Budgets and batched checks](autonomy-budgets.md) |
| P2 | [Calibration](autonomy-calibration.md) and [Studio](autonomy-studio.md). Two independent application migrations remain unmeasured. |

The seven simulated SDK cases cover [discrete controls](autonomy-discrete.md), [wheels](autonomy-differential.md), [flight](autonomy-drone.md), [mixed terrain](autonomy-mixed.md), [streaming](autonomy-stream.md), [shared geometry](autonomy-shared.md) and [loss of control](autonomy-faults.md).

Voyager's initial report contains aggregates. To qualify the real loop, identify the actuator and collect the scenario, model revisions, original observations, events and receipts. Changed commands need new observations. To quantify removed orchestration, compare equivalent guarantees and terminal evidence on two distinct host integrations. Normalize formatting, exclude comments and empty lines, separate adapters, configuration, policy and tests, and account for extracted helpers.

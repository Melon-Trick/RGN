# Coordination, avoidance and streaming

| Situation | Java entry points |
| --- | --- |
| Open space with moving bodies | `NeighborSnapshot`, `NeighborIndex`, `AvoidanceSnapshot` and `proposeAvoiding` |
| Queue, passing side or formation | [Collective steering services](../control/modes.md#guided-and-collective-services) plus physical validation |
| Bodies sharing a movement phase | `GroupStart`, `GroupStop`, `PhaseCoordination`, `SeparationProof` and `PermitProtection` |
| Shared narrow passage | `CoordinationSchedule` and `CoordinationReplay` |
| Large world with partial detail | `RegionalRoute`, `RegionalRefinement` and `RegionalStreaming` |

## Avoid nearby bodies

Give each agent its own authority. Share read-only geometry, guides and population observations. Supply conservative body envelopes, velocities, participation, execution commitments and a bounded horizon. A custom neighbor index must cover the requested region or report incomplete data.

ORCA-style avoidance builds relative-velocity constraints and selects a feasible velocity close to the preference. Its result depends on neighbor coverage and the motion assumptions over the horizon. Treat non-cooperating bodies according to the commitments they can actually make. Validate the resulting phase with the real body and kinematics. Apply avoidance at phase preparation rather than rewriting the active phase's authorized motion.

**Example.** Two agents approach the same doorway. They can steer around one another in an open hall. At a narrow door, provide a validated waiting spot and schedule passage. Release the next agent after you observe that the door has cleared.

## Protect coordinated phases

A coordinated phase depends on its bodies, time interval, neighbor proofs and current world. For a simultaneous start or group brake, validate the member proposals together. A phase permit must still match the observations, world revision, commitments and authorized trajectory when the host applies the command. If one participant changes its movement unexpectedly, check the permit again and reconcile any already applied commands.

## Schedule declared routes and replay them

The scheduler searches over progress along routes provided by the application. Each slot can hold, advance one member or advance a supported group. Prepare holding motions for every member that might wait. The world must validate the entire slot, including holds, moving bodies and external commitments. Bound the horizon, work, search states and simultaneous subgroup options.

1. Open a schedule, advance it in bounded slices and select a result.
2. Read the slots and check starting states against observations.
3. Use the existing authorities to apply the selected commands.
4. Advance replay after the required receipts are settled.
5. If the assigned routes cannot be scheduled, revisit waiting locations, route choices or horizon. An exhausted grant does not establish a global no-path result.

## Plan a regional route and stream details

Keep the regional anchor graph separate from Ground and Volume detail. Declare stable region and port IDs, directed transitions, placements and geometry revisions.

1. Search the anchor graph under its own work grant. A route on this graph is a guide to which windows to refine.
2. Load or reuse geometry for the starting window. Refine the route to a physical proposal and validate its boundaries.
3. Prefetch detail as the agent approaches the next port. Open `RegionalStreaming` with a revision view and geometry builder, then pass observations and frame limits to `advance`.
4. Stage one successor when the aggregate residence cap permits both windows. `execution.stageRegional(...)` transfers an accepted successor to execution. Check the port and required permits at the observed frontier.
5. For missing or stale detail, preserve valid commitments and stop safely when needed. Use a confirmed regional stop to resume toward the original destination. For a deviated frontier, provide an eligible renewed permit or interrupt.

**Example.** For a world with 128 regions, search the compact anchor graph and keep physical detail around the current and upcoming handoffs. Measure route search, resident geometry, construction work per frame and physical preparation separately.

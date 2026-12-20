# Coordination, avoidance and streaming

| Situation | Native components |
| --- | --- |
| Open space with moving bodies | `AvoidancePopulation`, bounded neighbors and `AvoidancePhaseInput` |
| Queue, passing side or formation | [Collective steering services](../control/modes.md#guided-and-collective-services) plus physical validation |
| Bodies sharing a movement phase | Group admission, phase separation proofs and `MovementPhasePermit` |
| Shared narrow passage | Coordination schedule and replay over declared routes |
| Large world with partial detail | `RegionalRouteSearch`, `RegionalRouteRefinement` and `RegionalGeometryStreaming` |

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
3. Prefetch detail as the agent approaches the next port. Give `RegionalGeometryStreaming` an explicit executor and per-frame work, task and residence limits.
4. Stage one successor when the aggregate residence cap permits both windows. The current execution keeps its physical settings and grant through the handoff. Check the port and required permits at the observed frontier.
5. For missing or stale detail, preserve valid commitments and stop safely when needed. Use a confirmed regional stop to resume toward the original destination. For a deviated frontier, provide an eligible renewed permit or interrupt.

**Example.** For a world with 128 regions, search the compact anchor graph and keep physical detail around the current and upcoming handoffs. Measure route search, resident geometry, construction work per frame and physical preparation separately.

### When to request the next region

Use `RegionalStreamingHorizon` when you have a validated local path, the observed speed and a guaranteed braking rate. Measure the distance **along** the path to the limit of usable motion. Include the next observation interval and the actuator delay in the response time. Measure preparation from the request through usable geometry and physical refinement. Use seconds throughout.

```cpp
const rgn::RegionalStreamingHorizon horizon{
    .remainingDistance = 4.0,
    .speed = 2.0,
    .guaranteedDeceleration = 2.0,
    .responseTime = 0.5,
    .preparationTime = 1.0,
};
if (const auto demand = horizon.predict()) {
    // Keep orderedKeys alive through advance. Supply every body's demand
    // together when several bodies share the stream.
    const std::array observations{demand->observe(orderedKeys)};
    const auto frame = stream.advance(observations, frameLimits, work);
    inspect(frame, demand->reason, demand->usefulTime);
}
```

In this example the body travels one unit during the response and one while braking. The remaining two units allow one second of preparation. Since preparation takes that long, the first key becomes urgent. The stream still coalesces shared requests and enforces the cache and worker limits. Keep an already blocking key explicitly awaited until you acquire its detail.

| Reason | Meaning |
|---|---|
| `prefetch` | Leave the corridor speculative. At rest away from the limit, `usefulTime` is empty. |
| `preparationDue` | Promote the first key when the available time is at most the preparation estimate. |
| `brakingReserve` | No time remains to wait before the braking reserve. Promote the first key and check the existing stop or transfer protocol immediately. |

Recompute on every observation. The estimate assumes constant speed until braking. If acceleration is possible, supply an upper bound on speed over that interval. Invalid measurements, a nonpositive braking rate or a nonfinite result yield an empty prediction. Obtain fresh data and preserve any existing stop requirement. A predicted deadline never authorizes motion, proves a collision-free stop or extends a permit.

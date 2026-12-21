# One destination across streamed regions

Use a regional journey when the host knows how distant areas connect and can load detailed movement data near the body. The [native Robot](../../cpp/missions/regional.md) keeps the action ticket and destination across windows. Reaching a local boundary only completes one part of the trip.

## Select the guide

Start with the owner, body, resolved profile, budgets and observation loop from [RobotJourney](journey.md). Select exactly one navigation backend. Use `.in(context)` for a local plan or `.regional()` for a regional guide with the built-in search registry.

```java
var opened = Robot.builder(owner, body)
    .usingProfile(profile)
    .regional()
    .host(host)
    .navigateTo(MissionValue.integer(destinationId), limits, work, startNanos,
                Optional.of(physical));
```

Check the open result before driving. For a registered search, pass `.regional(searches)`. The profile selects a static search strategy for the guide and each detail query. Allow concurrent live queries for both. Keep the registry and providers available on the owning thread until settlement. You can also use the regional selection with a custom Robot mission.

## Limit planning time per poll

Use the last argument to opt into a positive duration in nanoseconds.
The shorter constructor keeps timing disabled. This also applies to local
sessions created by Robot.

```java
var robotLimits = new Robot.Limits(mission, robotBytes, actionCount, scratchBytes,
    planningCredits, executionCredits, steps, inputBytes, transportBytes,
    OptionalLong.of(planningAllowance.toNanos()));
var limits = new RobotJourney.Limits(robotLimits, planBytes, machineBytes, actionBytes);
```

After a tick, inspect the latest planning poll on demand.

```java
journey.navigation().flatMap(Robot.Navigation::frame).ifPresent(frame ->
    recordPlanning(frame.steps(), frame.workUsed(), frame.elapsedNanos(), frame.overran()));
```

The native owner shares the allowance between acquiring detail and planning
inside that window. A late successful load stays live for the next poll. The
clock cannot interrupt a provider or validation already running. A time
limit is distinct from a missing region or a refused path. Keep supplying
observations and handling commands through the same journey. Its last frame
remains visible during execution and work used is cumulative. Admission and
actuation fall outside planning time. For a manually acquired regional plan,
`advanceFrame` measures only the work after acquisition.

## Describe the route once

In `RobotHost.resolveNavigation`, resolve the order input to an abstract goal anchor and a complete physical goal state. This example uses a `RegionalRoute.Host` named `topology` and a `RegionalGeometry.Provider` named `geometry`. The application supplies the current observation, limits and a live revision supplier.

```java
var graph = epochs.currentTopology();
var caps = new RobotRegional.Limits(maxEdges, callbackBytes, transferBytes,
    lookupBytes, combinedWindowBytes, missingRetries, maximumRestarts);
var route = new RobotRegional.Route(topology, epochs::currentTopology, complete,
    new RobotRegional.Geometry(geometry), startAnchor, goalAnchor, caps,
    guaranteedDeceleration, responseTime, preparationTime);
var revisions = new RobotHost.Revisions(firstWindow, graph, request);
return RobotHost.NavigationInput.ready(RobotHost.Route.regional(
    world, observation, goalState, revisions, executionIdentity, route));
```

- Publish a fresh graph revision when the topology changes. The supplier must read the live value on each call. Set `complete` only when the graph covers the requested search. Reserve consecutive revisions from `firstWindow` and a separate query identity for `request`.
- Use `Geometry` for Ground or Volume detail, `Declared` for a `RegionalRefinement.Provider` of explicit nodes and links, or `Source` for a `RegionalRefinement.SourceProvider` offering movement candidates. The profile and provider determine the domains. Match position, velocity, support and host state at the route endpoints.
- Use the live world for refinement. Independent planning snapshots, initial stopped departures and profiles requiring followed transfer are unsupported in this mode.
- Budget both active and incoming detail together. Account separately for the host cache, topology and application objects. Credits remain cumulative through restarts. A zero retry limit fails on the first missing detail.

## Schedule loads and authorize transfers

In `requestRegion`, enqueue the exact region revision for the ticket, body, world and topology. Deduplicate requests and check freshness again before publishing a result. Return missing data while loading. Never hold the callback's `QueryContext` across ticks.

| Demand | Host response |
|---|---|
| `PREFETCH` | Queue ahead while the current segment is usable. |
| `PREPARATION_DUE` | Raise priority because preparation can consume the useful time left. |
| `BRAKING_RESERVE` | Treat the missing detail as urgent, including a blocked departure. |

Supply elapsed times in seconds and a positive guaranteed deceleration in world units per second squared. The forecast uses observed speed, reaction delay and braking distance. An absent `usefulTime` conveys no finite deadline. The forecast only sets priority. A multi-window journey waits for the first successor before departing.

The default host declines handoffs. Implement `permitRegional` to validate the entire frontier, reserve a physical fallback and issue a fresh revision. Here `reserveIfSafe` belongs to the application and returns an optional revision.

```java
@Override
public Optional<RobotRegional.Permit> permitRegional(
        RobotRegional.Handoff handoff, QueryContext context) {
    return reserveIfSafe(handoff, context)
        .map(identity -> new RobotRegional.Permit(handoff, identity));
}
```

Recheck the permit, window revision and manual priority at the effect. Echo the actual continuation and regional revision in the receipt. Expire unused reservations. Reconcile an unknown outcome before issuing another command.

## Recover without changing the goal

Configure recovery on the execution section before resolving the profile. For example, a host capable of confirming stops and remapping anchors can select the following policy.

```java
execution.recovery(new NavigationRecovery(
    Optional.of(new NavigationRecovery.DeviationLimits(positionError, velocityError)),
    NavigationRecovery.Continuation.REPLAN,
    NavigationRecovery.Continuation.REPLAN, false));
```

For a small deviation, inspect `handoff.renewal()`. Validate the old permit, observation version and timestamp. Reserve at the observed frontier and return a **new** permit. RGN rechecks the incoming movement. Zero velocity tolerance requires an exact match.

For larger deviations or stale input, enable a bounded number of restarts in `caps`. After a confirmed stop, the host may approve a new start through `restartRegional`. This example handles a displaced body. Resolve the connector profile before entering the callback and keep it open.

```java
@Override
public Optional<RobotRegional.Restart> restartRegional(
        RobotRegional.RestartKey key, Observation stopped, QueryContext context) {
    var anchor = locateForSameGoal(key, stopped, context);
    if (anchor.isEmpty())
        return Optional.empty();
    var connector = new NavigationStop.Connector(connectorProfile, movementKey, duration);
    return Optional.of(new RobotRegional.Restart(key, anchor.getAsLong(),
        Optional.of(connector), maximumKeyBytes, freshExecutionIdentity()));
}
```

Refuse a remesh without a trustworthy mapping. A displaced stop requires a connector. A newer world also requires a fresh observation and a connector even at the anchor. For an exact match in the same world, the connector can be empty. Preserve the observed stop while planning. Cancellation takes precedence over replanning.

Read `journey.navigation().flatMap(Robot.Navigation::regional)` for status, confirmed transfers, current resident window bytes, cumulative planning and execution work, restart count and pending restart state. Keep ticking through an intermediate stop. Retire the journey only when `finished()` is true and inspect the terminal phase and proof.

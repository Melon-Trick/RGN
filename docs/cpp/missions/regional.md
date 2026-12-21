# One Robot journey across regional windows

Choose this mode when a compact graph describes long-distance travel and a provider can load precise geometry near the body. The caller supplies one final destination. Robot searches the graph and refines each selected edge using the static strategy in the resolved profile. The same action ticket and movement execution survive each accepted transfer.

The [Java binding](../../java/missions/regional.md) exposes the same native journey.

## Open the journey

Include `<rgn/mission/robot.h>` and `<rgn/mission/robot_regional.h>`. The host implements the callbacks described below. Keep the owner, registry, shared world and upstream memory alive through settlement.

```cpp
auto searches = std::make_shared<rgn::SearchRegistry>();
auto opened = rgn::RobotBuilder(ownerId, body)
    .usingProfile(profile)
    .regional(searches)
    .host(host)
    .navigateTo(std::int64_t(destinationId), limits, setup, startTime);
if (!opened.journey) {
    reportOpenFailure(opened.status);
    return;
}
auto journey = std::move(*opened.journey);
```

Choose exactly one of `.regional(searches)` and `.in(context)`. Use the usual [tick, cancellation and receipt protocol](journey.md). A successful open establishes the mission. Route selection, geometry acquisition and physical admission take place on later ticks.

## Limit planning time per poll

Before opening a journey, set a positive cooperative allowance if your host
needs to spread planning across ticks. The same field applies to local sessions.

```cpp
limits.robot.maximumPlanningTimePerPoll = planningAllowance;
```

Keep calling the normal tick loop with current observations. Inspect the most
recent planning poll separately from the outcome of the journey.

```cpp
if (auto state = journey.navigation(); state && state->frame) {
    const auto& slice = *state->frame;
    recordPlanning(slice.steps, slice.workUsed, slice.elapsed, slice.overran());
}
```

The optional duration defaults to disabled. A fixed zero or negative duration
would prevent progress and is rejected at open. The step cap still applies.
Opening, guide selection and local planning use separate polls. A stopped
restart obtains its new anchor before starting a new timed guide search.
The local slice includes acquiring detail. Only the time left after acquisition
is available for physical search. A late successful load stays resident and
resumes on the next poll. Missing detail still follows the retry and braking
policy. The last report remains readable while moving, so do not sum it on
every movement tick. Work used is cumulative. Memory is a snapshot of the
shared quota at measurement time.

A callback, solver step or final validation may run past its allowance.
Time limits apply to planning, excluding admission, movement, acknowledgement
and the host's own tick loop. A running body retains its safety obligations
while a successor is pending. A planning timeout alone does not clear a stop
request or authorize an intermediate release. When managing a refinement
directly, call `advanceFrame` after acquisition. A zero duration on this
individual call pauses the search. Check `report()` for the actual outcome.

## Resolve the global endpoints

In `RobotHost::resolveNavigation`, sample the unowned body and map the destination key to a goal-specific topology and its full terminal state. The following fragment assumes the host has resolved these values for the same body, movement selection and revision.

```cpp
auto route = std::make_shared<rgn::RobotRegionalRoute>(
    rgn::RobotRegionalRoute{
        .topology = topology,
        .provider = provider,
        .initial = startAnchor,
        .destination = goalAnchor,
        .limits = {lookupBytes, combinedWindowBytes},
        .maximumMissingRetries = retryLimit,
        .guaranteedDeceleration = guaranteedBraking,
        .responseTime = responseSeconds,
        .preparationTime = measuredPreparationSeconds,
    });
return rgn::RobotNavigationInput{
    rgn::DecisionStatus::ready,
    rgn::RobotNavigationRequest{
        .world = world,
        .snapshot = {},
        .observation = sample,
        .initial = {sample.state, {}},
        .goal = {goalState, {}},
        .revisions = {firstWindow, topology->revision(), query},
        .executionIdentity = executionId,
        .stopped = {},
        .regional = std::move(route),
    }};
```

- `firstWindow` starts a fresh sequence of consecutive window revisions. Reserve enough revision numbers for the path. Give the private route query an identity distinct from the topology. Never recycle live identities.
- `startAnchor` and `goalAnchor` are complete graph state IDs. The first and last physical plans must match the complete requested movement states, including support, velocity and host state. The execution verifies the actual arrival observation under the configured physical tolerances.
- The provider resolves domains through its regions and the selected profile. Leave endpoint domain overrides empty. Physical refinement uses the live world. A separate snapshot, a stopped departure or a profile requiring followed transfer is unsupported in this mode.
- `combinedWindowBytes` applies to the current and incoming window together. The profile also caps graph search and path storage. The Robot byte cap covers its retained control objects and the allocations routed through its memory resource. Account for host-owned cache, registry and world memory separately.

## Supply missing detail and permits

Implement `requestRegion` to collect demand on the owner thread. Check the ticket, body, world and topology. Map the exact region revision to a cache key and apply `demand.priority.observe(orderedKeys)` with that key first. Submit all bodies' observations together to the [existing streaming service](../coordination/README.md#when-to-request-the-next-region). A provider can return missing data until publication. Refusing stale work and validating the key at publication remain essential.

Robot attempts the next refinement as soon as the slot is available. A blocked departure is urgent. During movement the forecast uses observed speed and straight-line distance to the current frontier as a conservative lower bound on remaining path length. Supply measured preparation and response delays in seconds, and a positive guaranteed braking rate. The estimate schedules work. Enforce physical safety separately. Missing-detail notifications are bounded per pending window, including repeated identical observations. A zero retry limit fails on the first miss.

Implement `permitRegional` to reserve a real physical fallback. The host must recognize the complete handoff, including the frontier state, execution, ticket and both revisions. This example uses a host service that returns an optional permit identity.

```cpp
bool permitRegional(const rgn::RobotRegionalHandoff& handoff,
                    rgn::RobotRegionalPermit& reply,
                    rgn::WorkContext& work) override {
    auto permit = reserveValidatedHandoff(handoff, work);
    if (!permit)
        return false;
    reply = {handoff, *permit};
    return true;
}
```

The callback runs before staging. Keep the permit revocable and expire unused reservations. Recheck the regional revision and continuation token at the physical effect. Echo them in applied receipts. A revoked transfer can require an interruption under the original owner. An unknown receipt freezes the pending command until reconciliation.

## Observe results

Read `journey.navigation()->regional` when both optionals are present. It reports confirmed transfers, current window bytes, planning and execution credits and any regional problem. A transfer counts only after its applied receipt. No new search runs for each accepted port. The final arrival proof survives a later topology publication. A revision already stale at the final receipt cannot prove mission success.

Robot requires the first successor before motion on a multi-window route. Subsequent refinement advances during motion. If the next transfer cannot be secured in time, Robot requests interruption before a local release. Keep ticking until physical authority is resolved.

## Recover at a moving frontier

Set the recovery policy on the navigation settings before resolving the profile. Supply error bounds in world distance and speed units. A zero speed error requires an exact velocity match.

```cpp
settings.execution.recovery = rgn::NavigationRecoverySettings{
    rgn::RecoveryDeviationLimits{positionError, velocityError},
    rgn::RecoveryContinuation::replan,
    rgn::RecoveryContinuation::replan};
```

For a small deviation at a staged frontier, check `handoff.renewal` inside `permitRegional`. Verify its previous permit, observation version and timestamp. Reserve a safe fallback at the **observed** state and return a fresh permit with the complete handoff. RGN checks the incoming movement again. The ticket, current execution and staged route stay in place until the transfer receipt. This path requires matching support and host state. It is unavailable when passing an avoidance phase to that tick.

## Restart after a confirmed stop

Set `RobotRegionalRoute::maximumRestarts` explicitly to allow a bounded number of restarts per action. The default is zero. The recovery settings independently select the response to a deviation and stale input. An unknown stop receipt keeps the command pending. A cancellation takes precedence over replanning.

Implement the following callback to approve an anchor in the current topology. The functions that locate the anchor and allocate a fresh identity belong to the host.

```cpp
bool restartRegional(const rgn::RobotRegionalRestartKey& key,
                     const rgn::MovementObservation& stopped,
                     rgn::RobotRegionalRestart& reply,
                     rgn::WorkContext& work) override {
    if (!sameDestination(key.ticket, key.destination, key.topology))
        return false;
    auto departure = locateDeparture(stopped, key.world, key.topology, work);
    if (!departure)
        return false;
    reply = {key, departure->anchor, departure->connector, freshExecutionId()};
    return true;
}
```

Refuse a remesh without a trustworthy mapping. A displaced stop needs a connector to the new anchor. A newer world revision also requires a fresh observation of the same released body and an explicit connector, even at the anchor. RGN checks the connector against the live world. Keep the stopped state stable during planning. Publish the new execution only through the usual command protocol.

The route retains its original goal and ticket. Search starts again from the approved anchor using the remaining budgets. Window numbering skips the old successor. Read `restarting` for pending work and `restarts` for accepted restart requests, including those whose new plan subsequently fails. A confirmed stop can therefore be intermediate. Use `journey.finished()` to decide when to retire the action.

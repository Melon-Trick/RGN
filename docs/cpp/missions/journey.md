# A standard Robot journey

Use `RobotBuilder::navigateTo` for one destination. The host resolves the typed destination key to the goal, starting observation, current world and revisions. A local context requires a planning snapshot and a profile supporting navigation sessions. For multiple physical windows see [regional journeys](regional.md). The fixture below assumes you already have the [navigation context and profile](../navigation/README.md), a Robot host and a movement target.

For reproducible diagnostics, the [trace writer](replay.md) observes the command-returning tick and receipt operations.

## Open once

```cpp
rgn::RobotJourneyLimits limits{robotLimits, planBytes, machineBytes, actionBytes};
auto opened = rgn::RobotBuilder(ownerId, body)
    .usingProfile(profile)
    .in(navigation)
    .host(host)
    .navigateTo(rgn::MissionValue{destinationId}, limits, setup, startTime);
if (!opened.journey) {
    reportOpenFailure(opened.status);
    return;
}
auto journey = std::move(*opened.journey);
```

In this example `destinationId` is a signed 64-bit key. Resolve it from `order.input` in `RobotHost::resolveNavigation`. The ID is meaningful to the host. A goal can include a velocity, contacts or a domain. Use the existing [mission builder](README.md) for a custom action plan. Combining a custom mission or nonempty action registration with this preset is rejected.

Use a unique owner lifetime. Keep the upstream memory resources, execution inputs and callback data alive through settlement. The three byte ceilings cover the action definition, state machine definition and live action respectively. The normal Robot limits still bound the instance, its host scratch, planning and execution. Opening consumes the supplied work grant and starts the logical action. It submits no movement.

## Advance on the host's observation thread

Keep the journey in the owning controller across calls. The following is the body of an event handler. `now` is monotonic mission time in nanoseconds. The observation and movement step use the movement model's time units.

```cpp
if (manualOverride)
    journey.cancel();

auto result = journey.tick(now, observation, step, operation, target, physical);
inspect(result.status, result.phase, result.event);
if (journey.finished()) {
    publish(journey.phase(), journey.navigation(), journey.arrival(),
            journey.stopped(), journey.problem(), journey.failure());
}
```

`target` implements `MovementCommandTarget`. Supply a separate physical work context. A tick performs one bounded planning poll or one movement operation. The target receives at most one submit or one reconciliation. Its callbacks must return promptly. The supplied observation is authoritative for movement proposals. The host still supplies the initial observation when resolving the destination. Align both with the same body, world and clock.

The target must check the current manual priority, observation, grant and sequence **at the effect** and deduplicate by execution revision and sequence. A target that cannot yet confirm the outcome returns an unknown receipt. A thrown callback can also occur after an effect. The next tick reconciles the original identity. With the target overload, `result.command` is empty because the target handles dispatch.

## Asynchronous delivery

For an external command bus use the overload without a target. Forward a returned `command` only once. Submit the host's correlated receipt to `receiveMovement`. In the reconciling phase use `pendingMovement()` to query the outcome by execution revision and sequence. Never submit that pointer as a fresh command. An invalid or duplicate receipt cannot release another command. The returned pointer is borrowed until the next mutation.

## Completion and cancellation

- **Planning** can span many observations. Supply the missing observation or renew an exhausted per-call work grant. Check the planning report for a failed search or unsupported session.
- **Moving** uses the admitted sequence. An interruption may be required by the physical owner even without a manual cancellation.
- **Reconciling** means the host must establish what happened to the pending command. Unknown outcomes can persist indefinitely.
- **Stopping** can involve an interrupt and a physical braking interval. The target must continue its own safety work. A cancellation before the first effect needs no physical stop proof.
- **Settling** means a terminal action is being retired. Keep ticking with sufficient work to complete the mission transition.
- **Arrived**, **cancelled** and **failed** are terminal. Only an observed arrival can yield arrived. The last ticket, reports and available proof remain inspectable after retirement. A cancelled journey has no automatic resume.

On an exceptional exit, retain the journey, request cancellation and continue handling observations and receipts until `finished()`. If the host cannot establish the outcome, surface the unresolved identity and keep the physical safety policy active. Destruction does not stop a body. Starting another journey requires a new authorization and owner lifetime.

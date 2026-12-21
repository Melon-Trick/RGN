# One destination with RobotJourney

Use `Robot.builder(...).navigateTo(...)` when the application knows the destination and wants one native mission to plan, drive and settle it. Use [a custom mission](README.md) for branching behavior or several actions. The Java binding delegates both paths to the same native Robot and execution authority.

When the provider loads the route one region at a time, choose [regional navigation](regional.md). Both modes use the same tick and receipt protocol.

To diagnose differences offline, enable [recording and replay](replay.md) before the first tick with either delivery mode.

## Open on the observation thread

Give each live body a distinct owner lifetime and each physical execution a unique revision. Supply a resolved profile, a navigation context and a `RobotHost`. In `resolveNavigation`, read the destination from the order input and return the live world, planning snapshot, initial observation, endpoints and revisions. The key below is an application identifier. Its meaning belongs to the host.

This example uses the small contract fixture's ceilings. Choose limits for your world and callback costs. A credit bounds work, independently of wall time. The three extra byte limits cover the plan definition, machine definition and live action.

```java
long bytes = 1L << 20;
long work = 1_000_000L;
var instance = new MissionInstance.Limits(2, bytes, bytes, 0, 0);
var robot = new Robot.Limits(instance, 16 * bytes, 2, bytes, work, work, 64, bytes, bytes);
var limits = new RobotJourney.Limits(robot, bytes, bytes, bytes);
var sampling = new RobotJourney.Sampling(work, bytes);
var physical = new RobotJourney.Actuation(target, work, bytes, Optional.of(sampling));

var opened = Robot.builder(owner, body)
    .usingProfile(profile)
    .in(context)
    .host(host)
    .navigateTo(MissionValue.integer(destinationId), limits, work, startNanos,
                Optional.of(physical));
if (opened.journey().isEmpty()) {
    reportOpenFailure(opened.status(), opened.cause());
    return;
}
var journey = opened.journey().orElseThrow();
```

Keep the journey in the owning controller. Opening submits no movement. The preset supplies its own mission and actions. Combining it with a custom mission or a nonempty action registration fails at construction. Keep the matching Java archive and native library together.

## Drive once per observation

Use monotonically increasing mission time in nanoseconds. The movement step uses the physical model's time units. The host resolves the initial observation and keeps subsequent observations consistent with that body, world and clock. The following code runs in an observation handler. The reporting and publication methods belong to the application.

```java
if (manualOverride)
    journey.cancel();
var result = journey.tick(nowNanos, observation, step, work);
inspect(result.status(), result.phase(), result.event(), result.navigation(), result.cause());
if (journey.finished()) {
    publish(journey.phase(), journey.failure(), journey.navigation());
    journey.close();
}
```

One tick polls planning once or processes one movement operation. The optional target receives at most one synchronous call. Return promptly and keep the borrowed `QueryContext` inside the callback. Charge physical work against that context. The separate sampling grant requests native references on advances only. Check sample status and references before use. Omitting sampling leaves the target responsible for its own references.

- **Submit** checks authority, manual priority, observation freshness and sequence at the actual effect. Deduplicate by execution revision and sequence. Record the outcome so it can be retrieved even if the reply is lost.
- **Reconcile** retrieves the outcome of that exact command. An exception can occur after application. Inspect the cause on that step and keep the owner alive. A pending command must never trigger a second application. The automatic path leaves the step's command empty.
- **Wait** for a fresh observation when input is missing. Inspect the mission status and navigation diagnostic separately. A quota refusal, stale input and an unreachable destination require different responses.
- **Cancel** latches the request. Continue observing and driving until settlement. Movement may require an interrupt and a braking interval. The host must enforce manual priority immediately. A new journey requires fresh authorization.
- **Finish** by inspecting the terminal phase. For `ARRIVED`, read the observed arrival from the retained navigation execution report. For a physical stop, retrieve and close the optional proof from `stopped(limits)` before closing the journey. Cancellation before motion can have no stop proof. Premature close throws and preserves the owner.

## Use an asynchronous command bus

Omit the last argument to `navigateTo` for explicit delivery. Forward each newly returned command once. For advances, `samplePending(sequence, source, work, scratchBytes)` checks the pending identity and live revision. Pass the correlated physical receipt to `receiveMovement`. In `RECONCILING`, use `pendingMovement()` to query the bus. A mission ticket identifies the logical action and cannot substitute for the physical execution and sequence.

See the [C++ equivalent](../../cpp/missions/journey.md) for the corresponding native overloads.

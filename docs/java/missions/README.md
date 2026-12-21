# Missions, actions and Robot

For a single destination, start with [RobotJourney](journey.md). The host supplies observations and applies authorized effects.
For a first divergence or a missing input, use [bounded recording and replay](replay.md).
For long trips with a compact graph and streamed detail, use [one regional journey](regional.md).

A mission selects what to do. Navigation opens and follows a physical plan. The host resolves predicates, applies effects and returns receipts. Use the mission system alone for general tasks or connect it to navigation with `Robot`.

Practice [lost receipts, refusals and manual takeover](control-loss.md) with one short flight. Then [fly under a ceiling and climb](drone.md) with a full body check. For per-body capabilities, [share a map between two pilots](shared-flight.md).

[Cross a streamed world under a detail budget](streaming.md) and handle a missing successor, an impasse or a confirmed stop.

[Walk, turn, jump and stop with discrete input](discrete.md) from four starting views.

[Drive two wheels around a moving obstacle](differential.md) and check the measured stop.

[Land on a second platform](mixed-terrain.md) from a supported start or a body already in flight.

## Build a condition and select a branch

`MissionCondition.builder(limits, work)` accepts predicates and bounded logic trees. A result can be true, false or unknown. A callback can separately refuse when it cannot complete an operation.

| Operator | Meaning |
| --- | --- |
| `all` | All inputs must be true. One false input settles the result. |
| `any` | One true input settles the result. |
| `negate` | Swap true and false. Preserve unknown. |
| `exclusiveOr` | Apply binary XOR. Propagate uncertainty when it prevents a decision. |
| `exactlyOne` | Require exactly one true result. Two known true values rule it out. |
| `test` | Read a host predicate under the current observation and grant. |

`MissionDecision` orders branches through `ifThen`, `elseIf`, `otherwise` and `onUnknown`. An unresolved higher-priority guard can prevent selection of a lower-priority branch. For example, choose a charging journey when the battery is low and the dock is available. Ask for a new observation when its availability is unknown.

## Declare a state machine

A `StateMachine` is a shareable definition. Each `MissionInstance` has its own facts, events, timers, history and action state. Declare typed facts and payloads using unit, boolean, integer or real values.

```java
var idle = new StateMachine.StateId(1);
var done = new StateMachine.StateId(2);
var finish = new MissionEvent.Id(1);
try (var builder = StateMachine.builder(revision, definitionLimits, work, maximumInputBytes)) {
    var built = builder.state(idle, false)
        .state(done, true)
        .initial(idle)
        .event(finish, MissionValue.Kind.UNIT)
        .transition(new StateMachine.Transition(idle, finish, done))
        .build();
    try (var definition = built.definition().orElseThrow()) {
        // Ouvrir une MissionInstance ou utiliser la définition pour un Robot.
    }
}
```

Resolve the build before opening an instance. Publish declared events and advance on a monotonic mission clock in nanoseconds.

- **Transition.** Specify the source, event, destination, optional priority, match or guard, and fact writes.
- **Hierarchy.** An enclosing state can supply a default child. History can be disabled, shallow for the active immediate child or deep for the descendant chain. Request entry through history explicitly.
- **Timer.** Use `after(state, event, delay)` for state-owned deadlines.
- **Submachine.** Connect typed input and output ports. A delivery mission can mount a reusable charging sequence and wait for its result.

## Define actions and settle their receipts

`MissionActionPlan.builder(...)` declares action inputs, outputs and exclusive resources. Compose `sequence`, `parallel` and `invoke`. Attach a plan to a transition with `act`. A navigation action and a manual drive action should use the same exclusive movement resource when they act on the same body.

The mission issues start or stop orders with tickets. Report acceptance or rejection at admission, then success, failure or cancellation as appropriate. Resource and concurrency waits have their own outcomes. Cancellation requests a stop and awaits its receipt. Keep the owner alive until the operation settles.

**Example.** A delivery robot approaches a table and holds while it operates a gripper. The later departure uses the same movement resource as the approach. A camera action can run in parallel when it uses independent resources.

## Connect a Robot to navigation

```java
var opened = Robot.builder(owner, body)
    .mission(machine)
    .usingProfile(profile)
    .in(navigationContext)
    .host(robotHost)
    .navigationActions(movementResource, moveToAction)
    .open(robotLimits, setupWork, startNanos);
try (var robot = opened.robot().orElseThrow()) {
    // Alimenter la boucle avec les faits, observations et reçus de l'hôte.
}
```

Give the Robot a mission, a navigation context, an eligible profile, its host and the IDs of actions that use the movement resource. `RobotHost` translates a motion order into a navigation request and supplies the associated observations.

In the host loop, advance the mission and poll actions. Apply robot movement commands returned by `proposeMovement` and settle them with `receiveMovement`. Other effects use `nextAction` and `receiveAction`. Keep action tickets separate from movement command IDs. Read the planning and execution reports when waiting. Confirm the body's arrival or stop before considering that movement action settled.

Set separate quotas for the definition, events, actions, planning, execution and host callback work. Close the Java owner after settling its outstanding commands and receipts.

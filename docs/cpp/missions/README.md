# Missions, actions and Robot

A mission selects what to do. Navigation opens and follows a physical plan. The host resolves predicates, applies effects and returns receipts. Use the mission system alone for general tasks or connect it to navigation with `Robot`.

For a single destination, start with [RobotJourney](journey.md). To diagnose a run offline, see [recording and replay](replay.md).

Practice [lost receipts, refusals and manual takeover](control-loss.md) with one short flight. Then [fly under a ceiling and climb](drone.md) with a full body check. For per-body capabilities, [share a map between two pilots](shared-flight.md).

[Cross a streamed world under a detail budget](streaming.md) and handle a missing successor, an impasse or a confirmed stop.

[Walk, turn, jump and stop with discrete input](discrete.md) from four starting views.

[Drive two wheels around a moving obstacle](differential.md) and check the measured stop.

[Land on a second platform](mixed-terrain.md) from a supported start or a body already in flight.

## Build a condition and select a branch

`ConditionBuilder` accepts predicates and bounded logic trees. A result can be true, false or unknown. A callback can separately refuse when it cannot complete an operation.

| Operator | Meaning |
| --- | --- |
| `all` | All inputs must be true. One false input settles the result. |
| `any` | One true input settles the result. |
| `negate` | Swap true and false. Preserve unknown. |
| `exclusiveOr` | Apply binary XOR. Propagate uncertainty when it prevents a decision. |
| `exactlyOne` | Require exactly one true result. Two known true values rule it out. |
| `test` | Read a host predicate under the current observation and grant. |

`DecisionBuilder` orders branches through `ifThen`, `elseIf`, `otherwise` and `onUnknown`. An unresolved higher-priority guard can prevent selection of a lower-priority branch. For example, choose a charging journey when the battery is low and the dock is available. Ask for a new observation when its availability is unknown.

## Declare a state machine

A `StateMachine` is a shareable definition. Each `MissionInstance` has its own facts, events, timers, history and action state. Declare typed facts and payloads using unit, boolean, integer or real values.

```cpp
rgn::StateMachineBuilder builder(missionRevision, definitionLimits, context);
const rgn::MissionStateId idle{1}, done{2};
const rgn::MissionEventId finish{1};
auto built = builder
    .state(idle)
    .state(done, true)
    .initial(idle)
    .event(finish, rgn::MissionValueKind::unit)
    .transition({idle, finish, done})
    .build();
```

Resolve the build before opening an instance. Publish declared events and advance on a monotonic mission clock in nanoseconds.

- **Transition.** Specify the source, event, destination, optional priority, match or guard, and fact writes.
- **Hierarchy.** An enclosing state can supply a default child. History can be disabled, shallow for the active immediate child or deep for the descendant chain. Request entry through history explicitly.
- **Timer.** Use `after(state, event, delay)` for state-owned deadlines.
- **Submachine.** Connect typed input and output ports. A delivery mission can mount a reusable charging sequence and wait for its result.

## Define actions and settle their receipts

`MissionActionBuilder` declares action inputs, outputs and exclusive resources. Compose `sequence`, `parallel` and `invoke`. Attach a plan to a transition with `act`. A navigation action and a manual drive action should use the same exclusive movement resource when they act on the same body.

The mission issues start or stop orders with tickets. Report acceptance or rejection at admission, then success, failure or cancellation as appropriate. Resource and concurrency waits have their own outcomes. Cancellation requests a stop and awaits its receipt. Keep the owner alive until the operation settles.

**Example.** A delivery robot approaches a table and holds while it operates a gripper. The later departure uses the same movement resource as the approach. A camera action can run in parallel when it uses independent resources.

## Send one body to a destination

Use the [standard journey](journey.md) when the only mission is to reach one destination. The builder provides the action, its exclusive resource and the terminal transitions. Use the explicit mission API below when you need other actions, guards, timers or branches.

## Connect a Robot to navigation

```cpp
auto result = rgn::RobotBuilder(owner, body)
    .mission(mission)
    .usingProfile(profile)
    .in(navigation)
    .host(robotHost)
    .navigationActions(navigationActionIds, movementResource)
    .open(robotLimits, openContext);
```

Give the Robot a mission, a navigation context, an eligible profile, its host and the IDs of actions that use the movement resource. `RobotHost::resolveNavigation` maps a mission order to a physical request, and `resolveFollowing` can supply guide-following inputs.

In the host loop, advance the mission and poll actions. Apply robot movement commands returned by `proposeMovement` and settle them with `receiveMovement`. Other effects use `nextAction` and `receiveAction`. Keep action tickets separate from movement command IDs. Read the planning and execution reports when waiting. Confirm the body's arrival or stop before considering that movement action settled.

Set separate quotas for the definition, events, actions, planning, execution and host callback work. Retain the host and upstream resources for the documented lifetime of the owner.

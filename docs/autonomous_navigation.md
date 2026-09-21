# Autonomous navigation

ABI 1.65 exposes the existing `NavigationNavigator` through C and Java. It combines
`VolumeRegistry`, `NavigationScheduler`, optional live modifiers and the shared
movement controller. The Engine remains the multi-domain orchestrator; this
service retains the autonomous Volume semantics instead of implementing another planner.

Java:

```java
try (var navigator = world.navigator(scheduler)) {
    long request = navigator.moveTo(start, goal, settings -> settings
        .arrivalDistance(0.3f)
        .maximumReplans(8)
        .maximumQueryRuntimeMs(100));
    // Each simulation tick: observe the body, then apply the returned command.
    var output = navigator.update(observedState, deltaTime);
    var events = navigator.drainEvents();
}
```

C++ uses
`navigationMoveSettings(callback)` and the same nine configuration fields.
C uses `BtsNavigationMoveSettings`; Java uses `NavigationMoveConfig`/`NavigationMoveSetup`.
Neither builder needs a terminal `build()` operation.

`moveTo`, `moveThrough` and `track` submit asynchronous requests. An itinerary can
receive appended destinations. A tracked target enters Holding at arrival and
resumes when moved. Independent look steering can be set or cleared. `stop`
completes movement; `cancel` cancels it; `reset` clears state, destinations and events.
Requested, PathReady, Replanning, DestinationReached, Completed, Failed and
Cancelled events retain their request identity, path status, destination and message.
Draining returns independent values, readable after navigator destruction.

Settings cover query policies, usage policy, maximum inter-volume gap, arrival
radius, target repath distance, replan interval (seconds), maximum replans,
priority and maximum query runtime (milliseconds). Request start/goals replace
endpoints in the supplied PathQuery. The move-level inter-volume gap is authoritative.
`maximumReplans` counts the native moving-state replans; target resumption while
holding and replacement while awaiting a result have their existing distinct
semantics. It is not a global limit on all requests. Event and destination queues
are not bounded by the query budgets.

The navigator follows discrete paths through `MovementController::setPath`.
MotionPlan fitting/action settings belong to the Engine MotionPlan workflow;
they do not turn this service into a physical executor. The host supplies observed
position/velocity and applies the desired command to its own body/input system.

World, scheduler and modifier implementations are shared owners: closing their
C/Java handles does not invalidate an existing navigator. Worker shutdown may
therefore wait until the last navigator releases the scheduler. Keep a single
serialized gameplay owner for requests, updates and mutations. Search callbacks
can run on native workers and must be thread-safe. Their failures produce native
failed query results/events, not a synchronous Java admission exception. Retained
query policies remain alive until the worker is finished. Do not mutate or close
an owner reentrantly from a callback.

[Validation](../test/benchmarks/reports/navigator-api-20260921/README.md).

# Follow a timed differential-drive route

Use the [course and wheel equations](../../cpp/missions/differential.md#build-the-three-alternatives) with the public Java bindings. The host supplies three wheel programs and observes actual travel. Native navigation decides which program meets the declared constraints. The example uses ticks of 0.25 seconds and two disks of radius 0.35 m.

## Automatic delivery

Load the native library first. Keep the world, profile, context and pilot alive until settlement. The pilot implements both `RobotHost` and `RobotJourney.Target`.

```java
var target = new RobotJourney.Actuation(pilot, work, bytes,
    Optional.of(new RobotJourney.Sampling(work, bytes)));
var opened = Robot.builder(51, body)
    .usingProfile(profile)
    .in(context)
    .host(pilot)
    .navigateTo(MissionValue.integer(2), limits, work, 0, Optional.of(target));
var journey = opened.journey().orElseThrow();
// One integer model tick
var step = journey.tick(now, observation, 1, work);
```

For explicit delivery, omit the last argument to `navigateTo`. Sample pending advances with `journey.samplePending(command.sequence(), worldRevision, work, bytes)`. Apply each command once, observe the physical effect and call `journey.receiveMovement(receipt, work)`. Reconcile missing receipts before continuing. Use the same tick size and start time for both paths.

## Declare a sampled alternative

The movement starts at rest on support 1. Each of the 32 steps supplies an end state, including host heading, and an enclosure for the **whole tick**. A sampled movement accepts integer advances. Specify velocities in metres per tick, wheel acceleration in metres per tick squared and a trace scale of 0.25 seconds per tick.

```java
var trace = new SampledMovement(modelRevision, start, steps,
    Contact.CONTINUOUS_SUPPORT, pathLength, 0, 1 << 16);
var built = MovementModel.sampled(worldRevision, body, trace,
    new MovementModel.Limits(bytes, bytes, work, bytes));
var model = built.model().orElseThrow();
var entry = new MovementCatalogue.Entry(key,
    new MovementCatalogue.Hosted(modelRevision, model),
    new MovementCatalogue.Generation(4 * Math.sqrt(3), List.of(32.0)));
```

Build one entry for each alternative. In sorted key order the fixture uses `a.straight`, `b.positive` and `c.negative`. The two detours each consist of four 60° arcs of radius 2 m. The range in the entry is the endpoint displacement. Cost uses the actual path length. Keep the three model owners open until the context and catalogue have closed.

## Expand the source and profile

Return all three edges from state 0, with matching descriptions and predecessors at state 1. Use distinct action IDs and the corresponding sorted model indices. Each request uses the same canonical start and goal with duration 32. The source supplies its own model catalogue.

```java
var context = NavigationContext.source(
    new NavigationContext.Source(topology, catalogue, 0, 1,
        new MovementSource.Limits(callbackBytes)),
    contextLimits);
var profile = builder.routing(SearchStrategy.A_STAR)
    .repair(new NavigationProfile.RepairSettings(
        repairRevision, IncrementalStrategy.LPA_STAR, 1 << 18, 32))
    .execution(new PreparationSettings(1e-7, 1e-7, 1e-7, 1))
    .limits(profileLimits)
    .resolveForSource();
```

In `MovementWorld.validate`, query `path.bounds(i, i + 1)` and `path.sample(i + 1)` for each tick under the work grant. Check the [wheel limits and continuous crossing](../../cpp/missions/differential.md#check-the-wheel-envelope-and-crossing). A velocity cap applies to each wheel individually. Use the full interval even when the obstacle is far away at both ends. Report only proven coverage. Keep the live forecast synchronized with the planned time origin.

## Check the receipts

Use the end reference and program curvature to request wheel speeds. Measure left and right wheel travel, integrate the resulting translation and yaw, then submit that observation under the original execution and sequence. A stationary sample between arcs keeps the owner. Only the last advance releases it.

With no conflict the direct path wins. Reversing the obstacle motion switches the chosen detour. In all three successful cases, check the final execution report for the supported, stationary arrival at tick 32. A fast crossing, a minimum radius of 2.1 m or a wheel cap of 0.52 m/tick on the crossing must each give `NO_PATH` before dispatch. [Replay](replay.md) verifies recorded commands without turning the wheels again. A new control program requires new observations.

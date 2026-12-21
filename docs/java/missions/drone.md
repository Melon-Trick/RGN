# SDK scenario — fly under a low ceiling and climb

Give the [journey](journey.md) one destination. The route must take the drone under a panel before climbing to the goal. The host supplies geometry and an actuator. The sparse volume, search and movement validator decide which phases can execute. No waypoint list is supplied.

## Reproduce the scene

Use metres with positive Y up and zero gravity. Start at (0.5, 1, 1), finish at (7, 5.5, 1) and require rest at both ends. Destination key 17 resolves to the finish. Neither endpoint has support.

| Input | Value |
|---|---|
| Sparse volume | Cube from (0, 0, 0) to (8, 8, 8), minimum cell side 2 |
| Structural ceiling | Solid box from (2.5, 2.1, 0) to (5.2, 8, 8) |
| Hanging panel | Extends the ceiling down to Y = 1.35 in both planning and live validation |
| Body | Fixed orientation, half-extents (0.2, h, 0.2) |
| Movement | Spatial cubic, no support, zero velocity at cell centres, two seconds per selected phase |
| Actuator | Mass 2, maximum thrust 1,000, no impulses, step 0.125 seconds |

Classify each volume cell as blocked when fully inside the structural ceiling, mixed on overlap and free elsewhere. Use one stationary variant per cell. Select the flight model explicitly and enable LPA* repair in the profile. A free cell alone says nothing about the hanging panel.

## Open once and tick the automatic target

Use the [profile and context](../navigation/README.md) with speed, acceleration and range limited to 100, duration limited to 10 and a two-second cubic at unit cost per second. Supply a planning snapshot and a live world at the same revision.

```java
var sample = new RobotJourney.Sampling(work, bytes);
var target = new RobotJourney.Actuation(pilot, work, bytes, Optional.of(sample));
var builder = Robot.builder(800, 1).usingProfile(profile).in(context).host(pilot);
var opened = builder.navigateTo(MissionValue.integer(17), limits, work, 0,
                                Optional.of(target));
var journey = opened.journey().orElseThrow();
```

On the observation thread run `journey.tick(nowNanos, current, .125, work)` once per input. The pilot checks sequence and observation, integrates the forces and returns the measured state. Acceleration varies linearly over each cubic phase here. Check the thrust at both ends of each advance before applying it.

## Check the full phase and drive explicitly

Inside `MovementWorld.validate`, check body and revision and charge the validation work. Query `path.bounds(0, path.duration())`. Propagate a failed query before reading its value. Given the resulting reference bounds, the panel spans the full Z range. For this fixed box, test the swept extent along X and Y and check the volume walls separately.

```java
var lo = bounds.minimum();
var hi = bounds.maximum();
boolean clear = hi.x() + .2 < 2.5 || lo.x() - .2 > 5.2 || hi.y() + h < 1.35;
```

The example refuses an overlapping envelope. A more complex curved flight may need subintervals to prove clearance. An uncertain result cannot authorize motion.

For explicit delivery use a fresh pilot and builder. Pass `Optional.empty()` as the last argument to `navigateTo`. In the [recorded driver](control-loss.md#explicit-driver-with-recording) use no events and obtain references for advances only.

```java
var result = journey.tick(nowNanos, current, .125, work);
if (result.command().isPresent()) {
    var command = result.command().orElseThrow();
    var samples = command.kind() == CommandKind.ADVANCE
        ? Optional.of(journey.samplePending(command.sequence(), current.source(), work, bytes))
        : Optional.<SampleResult>empty();
    var receipt = pilot.apply(command, samples);
    var update = journey.receiveMovement(receipt, work);
}
```

The example has immediate receipts. Reconcile any uncertain receipt by its original identity before accepting another command.

## Expected observations and replay

For h = 0.1, 0.2 and 0.3 the drone crosses under the panel at Y = 1, reaches X = 7 and climbs to Y = 5.5. Expect seven phases, 112 physical advances, one begin and six transitions over 14 seconds of simulated time. Confirm the final observation, arrival proof and release. A terminal flag alone cannot certify arrival.

With h = 0.4 the centre still fits at Y = 1, but the body reaches Y = 1.4. Expect a planning collision, zero commands and no change to the starting state. This is a refusal on the configured graph. A finer graph might find a lower passage.

Use a 128 KiB [recording](replay.md) for each explicit run. Capture the selected height through the world revision, the model and both ceiling heights. Restore those inputs in a fresh journey and feed recorded observations and receipts. Check the terminal result for all four variants with zero physical effects during replay.

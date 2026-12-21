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

Use the [profile and context](../navigation/README.md) with a spatial movement limited to speed 100, acceleration 100, range 100 and duration 10. Offer durations 2 and 3 with unit cost per second. The host returns a separate planning snapshot and live world at the same revision.

```cpp
auto opened = rgn::RobotBuilder(800, {1})
    .usingProfile(profile).in(navigation).host(host)
    .navigateTo(rgn::MissionValue{std::int64_t{17}}, limits, operation);
auto journey = std::move(opened.journey).value();
```

On each observation, call the target overload once. Keep the physical and mission grants separate.

```cpp
auto result = journey.tick(now, current, .125, operation, target, physical);
```

## Check the full phase and drive explicitly

In each world's validation callback query `path.bounds(0, path.duration())`. Propagate missing coverage or an exhausted grant. For this fixed box and axis-aligned flight, expand the reference bounds by the body half-extents. The panel spans the full Z range. The following condition proves separation when the swept box stays inside the world.

```cpp
const auto lo = bounds.minimum(), hi = bounds.maximum();
const bool clear = hi.x + .2 < 2.5 || lo.x - .2 > 5.2 || hi.y + h < 1.35;
```

Overlapping bounds can require subdivision on a curved path. The reference actuator checks its integrated sweep as well. If a valid sweep cannot be established, withhold movement.

For explicit delivery, open a fresh journey with identical inputs. Use the command-returning overload inside the [recorded driver](control-loss.md#explicit-driver-with-recording) with no events.

```cpp
auto result = journey.tick(now, current, .125, operation);
if (const auto* pending = journey.pendingMovement()) {
    auto receipt = result.command
        ? target.submit(*result.command, physical)
        : target.reconcile(pending->execution(), pending->sequence(), physical);
    auto update = journey.receiveMovement(receipt, operation.work);
}
```

## Expected observations and replay

For h = 0.1, 0.2 and 0.3 the drone crosses under the panel at Y = 1, reaches X = 7 and climbs to Y = 5.5. Expect seven phases, 112 physical advances, one begin and six transitions over 14 seconds of simulated time. Confirm the final observation, arrival proof and release. A terminal flag alone cannot certify arrival.

With h = 0.4 the centre still fits at Y = 1, but the body reaches Y = 1.4. Expect a planning collision, zero commands and no change to the starting state. This is a refusal on the configured graph. A finer graph might find a lower passage.

Use a 128 KiB [recording](replay.md) for each explicit run. Capture the selected height through the world revision, the model and both ceiling heights. Restore those inputs in a fresh journey and feed recorded observations and receipts. Check the terminal result for all four variants with zero physical effects during replay.

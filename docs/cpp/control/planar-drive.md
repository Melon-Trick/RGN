# Stabilize planar inputs

Use `selectPlanarControls` for direct four-way or eight-way projection. Choose `selectPlanarDrive` when you need a bounded comparison of attainable velocities, confirmed input history, heading limits or a minimum speed for the next junction. This optional step belongs inside the host actuator. It issues no movement authority.

## Configure a response

The following is a synthetic unit-speed example. Choose physical units, limits and relative costs for your actuator. The caller supplies the observation and a time-matched reference. The step uses the observation clock's units.

```cpp
rgn::PlanarDriveSettings settings{
    .layout = {up, 0.001, 1e-12, true},
    .actuation = rgn::PlanarActuation::discrete,
    .response = {1.0, 160.0, 4.0, 10.0, 0.0},
    .weights = {0.2, 1.0, 0.0, 0.0, 0.09, 0.1, 0.25}
};
rgn::PlanarDriveTarget target{
    .position = nextPosition,
    .velocity = nextVelocity,
    .facing = lookDirection,
    .exitVelocity = junctionVelocity,
    .maximumPositionError = allowedError,
    .minimumExitSpeed = requiredSpeed,
    .alignmentTolerance = std::nullopt
};
auto result = rgn::selectPlanarDrive(settings, {
    observation, measuredView, measuredTurnRate, step, target, gate, confirmedInput
});
if (result.command)
    validateAndApply(*result.command);
else
    handleRefusal(result.status);
```

The response fields are full planar speed, maximum linear acceleration, angular speed and angular acceleration, then an analog component dead zone. Positive yaw turns toward the frame's right. Discrete outputs are signed keys with normalized diagonal speed. Analog outputs use a unit disk. The host can map those signed axes to its devices. The predicted state uses the new velocity over the step and leaves vertical velocity unchanged. Contact dynamics, collisions, traction and jumps still require the host's movement model and safety checks.

## Choose when to change inputs

The first four weights penalize squared position, velocity, exit velocity and change from observed velocity. Position errors are measured in full-speed steps and the other errors in full-speed units. Enter zero exit weight when the exit vector is irrelevant. The remaining fields charge a switch, charge each reversed component and bound the duration of that preference. A full turn away from the held direction releases the preference immediately. Analog selection compares the requested input, a weighted fit, the previous input if applicable, neutral and a required exit direction. The finite set can miss another feasible analog input. Discrete selection considers neutral and the allowed keys pointing into the requested half-plane.

The controller solves heading independently of translation. It chooses the turn rate nearest to closing the current heading error within the rate and acceleration limits. Set an alignment tolerance in radians to require both measured and projected alignment before moving. If the body cannot brake to rest when alignment is mandatory, the step can be unreachable. Use minimum exit speed to require a velocity component along the next junction direction. A hard constraint can reject every candidate. Treat that outcome as a request to reassess the step.

## Keep feedback honest

1. Use the actual observation under the active execution owner. Set the gate to `manual`, `stale` or `danger` to veto the proposal. A veto carries no command. The actuator still owns emergency stopping and manual priority at the effect.
2. Set `protectedPhase` at a protected transition or `discontinuity` after a change of state. These gates remove the input preference. A phase with mandatory device commands must use its validated command protocol.
3. Keep one optional `AppliedPlanarControl` per body. Only a confirmed effect can supply its axes. Stamp it with the resulting observation's body, source, owner and version. Keep the original `heldSince` while the same axes stay active. Discard history after a break in control. A mismatch or expired preference is ignored.
4. On uncertain delivery, reconcile the original execution and sequence through [RobotJourney](../missions/journey.md) before applying another effect. Predicted position and velocity never count as observations. The `retained` flag means the selected axes match eligible feedback.

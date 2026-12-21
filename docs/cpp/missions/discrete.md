# Walk, turn, jump and stop with discrete input

The host describes the route, knows which buttons it can press and observes contact. Robot owns the journey. The [planar drive](../control/planar-drive.md) selects keys relative to the measured view. These examples use a synthetic fixed-step actuator. Replace the timings, contact test and input mapping with measurements from your host.

## Start with one target

Keep the profile, context and host alive until the journey settles. In this example the pilot implements both `RobotHost` and `MovementCommandTarget`. The two work contexts have separate grants.

```cpp
auto result = rgn::RobotBuilder(51, body)
    .usingProfile(profile)
    .in(context)
    .host(pilot)
    .navigateTo(std::int64_t{2}, limits, logic);
if (!result.journey) {
    reportFailure(result.status);
    return;
}
auto& journey = *result.journey;
// Run once per fresh observation
auto next = journey.tick(now, observation, 0.125, logic, *pilot, physical);
```

For explicit dispatch use `journey.tick(now, observation, 0.125, logic)`. If a command is returned, apply it once and call `journey.receiveMovement(receipt, logic.work)`. Never dispatch twice when a receipt is missing. Follow the [reconciliation rules](control-loss.md). Keep the same route, inputs and actuator in both versions.

## Reproduce the course

Use metres, seconds, +Y up, gravity (0, −8, 0) and a foot position at y = 0. The body is a 0.25 by 0.25 box, 1 metre tall. The first horizontal platform extends to z = 0.75. The second begins at z = 2.25. Require the whole footprint for support. Positions below use (x, z) and horizontal velocities use (vx, vz).

| End state | Position | Velocity | Support | Seconds since previous state |
|---|---|---|---:|---:|
| Start | (0, 0) | (0, 0) | 1 | — |
| Accelerate | (0.5, 0) | (2, 0) | 1 | 0.5 |
| Cruise | (1.5, 0) | (2, 0) | 1 | 0.5 |
| Brake and face +Z | (2, 0) | (0, 0) | 1 | 0.5 |
| Run up | (2, 0.5) | (0, 2) | 1 | 0.5 |
| Land | (2, 2.5) | (0, 2) | 2 | 1 |
| Stop | (2, 3) | (0, 0) | 2 | 0.5 |

Expose the seven canonical states as IDs 0 through 6 in a host `MovementSource`. Describe each consecutive pair with its duration and model. Return the same edge from predecessor and successor enumeration for LPA*. Use the captured source with the profile resolved for that source. The host supplies matching live and planning worlds. Source revision, body and observed initial state must agree.

Use continuous support on both platforms. For the gap alone build the transfer from data.

```cpp
auto transfer = rgn::MovementBuilder()
    .kinematics({3, 6, 3, 1}, rgn::MovementMetric::gravityPlane)
    .contacts(rgn::MovementContact::takeoffAndLanding, rgn::EndpointSupport::required)
    .objective({1, 0, 0})
    .controlAcceleration(1e-12)
    .velocityTransfer(rgn::GravityTransfer{{4, 4}, {-4, -4}, {4, 4}, {4, 4}})
    .build({51, 2});
```

The four intervals constrain departure, arrival before contact, launch impulse and landing impulse. The tiny control allowance covers numerical roundoff in the derivative bound. The simulated vertical actuator applies only gravity between those impulses. The arc is y = 4t(1 − t) for t between 0 and 1. Its apex is one metre above the platforms. Check trajectory bounds plus full body height against the ceiling. For continuous support, require the entire horizontal enclosure to lie inside one platform after accounting for the half-width.

## Apply one physical tick

Read the end reference from the pending movement model. Use +X as facing for acceleration and cruise, then +Z from the first braking step. A view can start along +X, +Z, −X or −Z. Give the actuator a maximum speed of 2 m/s, acceleration of 4 m/s² and turn limit of 45° per 0.125 s. Map the selected longitudinal and lateral signs to forward/back and right/left. Normalize diagonal input. Apply movement using the view at the start of the tick, then update the view.

```cpp
const double quarter = std::numbers::pi / 2;
const rgn::PlanarDriveSettings controls{
    {{0, 1, 0}, 1e-8, 1e-12, true},
    rgn::PlanarActuation::discrete,
    {2, 4, 4 * quarter, 8 * quarter / 0.125, 0},
    {1, 4, 0, 0, 0.01, 0.05, 0.25}};
auto keys = rgn::selectPlanarDrive(controls, {
    observation, measuredView, turnRate, 0.125,
    {end.position, end.velocity, facing, exitVelocity, 0.032,
     airborne ? 2.0 : 0.0, airborne ? std::optional<double>{1e-8} : std::nullopt},
    airborne ? rgn::PlanarControlGate::protectedPhase : rgn::PlanarControlGate::active,
    std::nullopt});
```

If no command is feasible, withhold the input and report the failure. Check support, speed and facing **before** applying the launch impulse. On the jump transition press once. During advances the fixture integrates constant acceleration using average velocity. The drive selector estimates displacement from end velocity, so the one-step selection tolerance covers the 0.03125 m difference under acceleration. The observed trajectory is checked separately at 1e-7.

Expect launch on command 21, the apex on 25, contact on 29 and released controls on 34. Only confirm completion from the supported, stationary observation with the owner released. A ceiling at 1.75 m or a missing second platform must reject this route with zero effects. For a diagnostic run, [record the explicit journey](replay.md) and verify it against a fresh host with physical dispatch disabled.

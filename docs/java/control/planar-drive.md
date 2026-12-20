# Drive planar controls from Java

`PlanarControls.select` projects a direction onto signed keys. For a time-matched velocity and position reference, call `drive` on the same service. The [native policy](../../cpp/control/planar-drive.md) evaluates response limits, predicted motion and eligible feedback. No native handle is retained by the service.

## Set up the actuator

The following example uses the discrete test fixture's unit-speed configuration. Reuse the immutable settings. Select limits in the host's units and clock.

```java
var controls = PlanarControls.load(library);
var layout = new PlanarControls.Settings(up, .001, 1e-12, true);
var response = new PlanarDrive.Response(1, 160, 4, 10, 0);
var weights = new PlanarDrive.Weights(.2, 1, 0, 0, .09, .1, .25);
var policy = new PlanarDrive.Settings(
    layout, PlanarDrive.Actuation.DISCRETE, response, weights);
if (!policy.valid())
    throw new IllegalArgumentException("Invalid drive configuration");
```

The response describes speed, acceleration, angular speed and angular acceleration, followed by an analog dead zone. Angular units are radians. The first four weights penalize position, velocity, exit velocity and effort. The remaining fields charge each command change and component reversal and cap the preference duration. Use `ANALOG` for signed input within the unit disk. The analog fixture uses a dead zone of 0.02 and switch cost of 0.00002.

## Propose one step

Take the measured observation from the active physical owner and the reference at the **end** of the proposed step. Facing can be independent of travel. Supply an optional alignment tolerance in radians for a phase that must face its destination before moving. Set the minimum exit speed to zero when the next junction has no momentum requirement.

```java
var target = new PlanarDrive.Target(
    nextPosition, nextVelocity, lookDirection, exitVelocity,
    allowedPositionError, minimumExitSpeed, OptionalDouble.empty());
var input = new PlanarDrive.Input(
    observation, measuredView, measuredTurnRate, step, target, gate, applied);
var result = controls.drive(policy, input);
if (result.command().isPresent())
    validateAndApply(result.command().orElseThrow());
else
    handleRefusal(result.status());
```

`validateAndApply` and `handleRefusal` belong to the host. A proposal grants no authority. Recheck manual priority and the actual contacts, limits, collision bounds and protected transition before the effect. The planar model leaves vertical velocity unchanged. A missing command on `MANUAL`, `DANGER` or `STALE` requires host handling. `UNREACHABLE` means the evaluated alternatives failed the current constraints.

## Pass confirmed input forward

Start with `Optional<PlanarDrive.Applied> applied = Optional.empty()`. After a confirmed effect, save the **actual** axes and the resulting observation. Keep the start time of the uninterrupted hold while the same axes remain applied.

```java
applied = Optional.of(new PlanarDrive.Applied(
    after.body(), after.source(), after.owner().orElseThrow(),
    after.version(), actualAxes, heldSince));
```

Clear feedback after release, rejected input, authority change or discontinuity. A mismatch in source, body, owner or observation version disables the preference. The `PROTECTED_PHASE` and `DISCONTINUITY` gates explicitly bypass it. Use [RobotJourney reconciliation](../missions/journey.md) for a missing receipt. A predicted state cannot substitute for confirmation.

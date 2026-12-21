# Control a character with signed keys

Use the [seven-state course](../../cpp/missions/discrete.md#reproduce-the-course) with four starting views. The host supplies the platforms, collision checks, keys and observations. Java delegates planning, authorization and [key selection](../control/planar-drive.md) to RGN. The examples below show portions of one integration.

## Automatic delivery

Open the journey once after loading the native library. Here the pilot implements `RobotHost` and `RobotJourney.Target`. Enable sampling so the actuator gets the motion reference for each advance.

```java
var controls = PlanarControls.load(library);
var target = new RobotJourney.Actuation(pilot, work, bytes,
    Optional.of(new RobotJourney.Sampling(work, bytes)));
var opened = Robot.builder(51, body)
    .usingProfile(profile)
    .in(context)
    .host(pilot)
    .navigateTo(MissionValue.integer(2), limits, work, 0, Optional.of(target));
var journey = opened.journey().orElseThrow();
// Run once per fresh observation
var step = journey.tick(now, observation, 0.125, work);
```

With explicit delivery omit the target argument. For each returned advance, use `journey.samplePending(command.sequence(), worldRevision, work, bytes)` and inspect the references. For either delivery style, apply every effect at most once. In explicit mode pass the matching receipt to `journey.receiveMovement(receipt, work)`. Follow the [journey lifecycle](journey.md) for missing receipts and shutdown.

## Supply the route and models

In a custom `MovementSource`, expose IDs 0 through 6, one directed edge per consecutive pair, its duration, and predecessor enumeration. The states include velocity and platform identity. Use the same graph revision during the request. With the two names `jump` and `walk`, sorted catalogue indices are 0 and 1. Only the edge from 4 to 5 uses index 0.

```java
var impulse = new GravityTransfer.Interval(4, 4);
var transfer = new GravityTransfer(impulse,
    new GravityTransfer.Interval(-4, -4), impulse, impulse);
var jump = new MovementDescription(
    3, 6, 3, 1, 1, 0, 0, MovementMetric.GRAVITY_PLANE,
    Contact.TAKEOFF_AND_LANDING, EndpointSupport.REQUIRED,
    OptionalDouble.of(1e-12), false, Optional.of(transfer));
var walk = new MovementDescription(
    3, 6, 3, 1, 1, 0, 0, MovementMetric.GRAVITY_PLANE,
    Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED,
    OptionalDouble.of(10), false, Optional.empty());
```

Create a `MovementCatalogue` with these declarations, range 3 and durations 1 s for the jump and 0.5 s for walking. Give the catalogue to the source context. Use `resolveForSource()` with the composed profile builder. Staging a second movement selection on the profile is unsupported for this source.

```java
var source = new NavigationContext.Source(topology, catalogue, 0, 6,
    new MovementSource.Limits(callbackBytes));
var context = NavigationContext.source(source, contextLimits);
var profile = builder.routing(SearchStrategy.A_STAR)
    .repair(new NavigationProfile.RepairSettings(
        repairRevision, IncrementalStrategy.LPA_STAR, 1 << 18, 32))
    .execution(new PreparationSettings(1e-7, 1e-7, 1e-7, 0.125))
    .limits(profileLimits)
    .resolveForSource();
```

Use separate live and planning worlds. Check both endpoints for full footprint support and the entire trajectory for clearance. In the air the only vertical acceleration is gravity. Apply +4 m/s at launch and remove the measured −4 m/s on successful contact. The 1e-12 allowance in the descriptor accounts for roundoff in the cubic derivative bound.

## Choose keys and verify the stop

Use +Y up, allow diagonal keys, and set the horizontal speed to 2 m/s and acceleration to 4 m/s². The camera turns at most 45° per step. Aim along +X, then face +Z while braking before the corner. Use the pre-turn view for the current keys. In this example `end` is the sampled end reference.

```java
double quarter = Math.PI / 2;
var policy = new PlanarDrive.Settings(
    new PlanarControls.Settings(up, 1e-8, 1e-12, true),
    PlanarDrive.Actuation.DISCRETE,
    new PlanarDrive.Response(2, 4, 4 * quarter, 8 * quarter / 0.125, 0),
    new PlanarDrive.Weights(1, 4, 0, 0, .01, .05, .25));
var goal = new PlanarDrive.Target(end.position(), end.velocity(),
    facing, command.phase().terminal().velocity(), .032, airborne ? 2 : 0,
    airborne ? OptionalDouble.of(1e-8) : OptionalDouble.empty());
var choice = controls.drive(policy, new PlanarDrive.Input(
    observation, measuredView, turnRate, .125, goal,
    airborne ? PlanarDrive.Gate.PROTECTED_PHASE : PlanarDrive.Gate.ACTIVE,
    Optional.empty()));
```

Check the result before pressing a key. At the launch transition require support 1, speed 2 and alignment with +Z. Apply the impulse once. Normalize diagonals, integrate the actual applied motion and observe the resulting support. Use the observation for the receipt. The host checks a landing on platform 2 at command 29, then neutral keys, zero velocity and released ownership at command 34. A low ceiling and missing platform must each prevent dispatch. Verify the [recorded journey](replay.md) in isolation before changing the controller.

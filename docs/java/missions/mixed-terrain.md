# Land from a volume and continue on a surface

Use a [single Robot journey](journey.md) when one body can walk and fly. The command owner stays with that journey while the applicable movement changes. A port names a state in a domain. A transfer proposes a directed movement between two ports. The world still needs to certify the entire movement.

## Try the short path

Start with a captured context, a resolved [profile](../navigation/README.md) and a host that can observe contact. Open once and tick from the latest observation. The snippets show fragments of the same host integration.

```java
var target = new RobotJourney.Actuation(pilot, work, bytes,
    Optional.of(new RobotJourney.Sampling(work, bytes)));
var opened = Robot.builder(51, body)
    .usingProfile(profile)
    .in(context)
    .host(pilot)
    .navigateTo(MissionValue.integer(2), limits, work, 0, Optional.of(target));
var journey = opened.journey().orElseThrow();
```

On each observation, call `journey.tick(nowNanos, observation, .125, work)`. Keep the journey alive through settlement and then close it.

If the body is already in flight, select Volume at the start of the composition **and** in the starting endpoint. Keep the actual upward velocity. Never synthesize ground contact just to start a request. For the supported start, keep the platform identifier until the body leaves the platform.

## Reproduce the two starts

Use metres and seconds. Positive Y points up. Both providers use the same origin and axes. The platforms cover x from 0 to 6 and 10 to 16, z from 0 to 8, at y = 0. Give them support IDs 1 and 2. Build each rectangle from two upward-facing triangles. The sparse volume spans (0, 0, 0) to (16, 8, 8) at depth 3. Treat the coarse volume as free and check the barrier in the host. It fills the gap up to y = 2. Sweep a box with half-extents (0.25, 0.25, 0.25). Gravity is (0, -8, 0).

| State | Position | Velocity | Support |
|---|---|---|---|
| Supported start | (2, 0.25, 4) | Zero | 1 |
| Ground port 0 | (4, 0.25, 4) | Zero | 1 |
| Volume port 1, also airborne start | (4, 4, 4) | (0, 1, 0) | None |
| Volume port 2 | (12, 4, 4) | (0, -1, 0) | None |
| Ground port 3 | (12, 0.25, 4) | Zero | 2 |
| Goal | (14, 0.25, 4) | Zero | 2 |

## Expand the configuration

Select three cubic models from the same catalogue. Use maximum speed 24, acceleration 64, range 16, control acceleration 72 and a cost of one per second. The surface and space models allow at most two seconds. The transfer model allows four.

| Key | Contact rule | Generated distance | Durations |
|---|---|---:|---|
| surface | Continuous, required at both ends | 3 | 1 |
| space | Endpoints, support forbidden | 12 | 2 |
| transfer | Endpoints, one supported end checked by the host | 0 | 2 and 4 |

Zero generated distance leaves transfers to explicit links. Give the ground provider only the surface key and the volume provider only the space key. Register both directions if the body can travel both ways. Choose A* and LPA* in the profile. Set the maximum physical step to 0.125 seconds.

Use the composed profile factory for the routing subchain. Keep the revision supplied to `MovementCatalogue.create` and pass that exact revision to `resolve`. A different revision causes a stale result.

```java
try (var selected = catalogue.select(selectionLimits, "surface", "space", "transfer");
     var builder = NavigationProfile.profile(compositionSettings)) {
    return builder.movements(selected)
        .commonRoutingDomains(Domain.GROUND, Domain.VOLUME)
        .routing(SearchStrategy.A_STAR)
        .repair(new NavigationProfile.RepairSettings(
            new Revision(73, 2), IncrementalStrategy.LPA_STAR, 1 << 18, 32))
        .execution(new PreparationSettings(1e-7, 1e-7, 1e-7, .125))
        .limits(profileLimits)
        .resolve(catalogueRevision);
}
```

The port states come from the table. Use `NavigationSourceComposition.Domain` and two provider descriptions with geometry and trajectory sampling limits.

```java
var initial = airborne ? Domain.VOLUME : Domain.GROUND;
var ports = List.of(
    new NavigationSourceComposition.Port(Domain.GROUND, leftPort),
    new NavigationSourceComposition.Port(Domain.VOLUME, rising),
    new NavigationSourceComposition.Port(Domain.VOLUME, falling),
    new NavigationSourceComposition.Port(Domain.GROUND, rightPort));
var links = List.of(
    new NavigationSourceComposition.Transfer(0, 1, "transfer", 2),
    new NavigationSourceComposition.Transfer(1, 0, "transfer", 2),
    new NavigationSourceComposition.Transfer(2, 3, "transfer", 2),
    new NavigationSourceComposition.Transfer(3, 2, "transfer", 2));
var input = new NavigationSourceComposition(
    Optional.of(ground), Optional.of(volume), ports, links, initial, Domain.GROUND,
    new NavigationSourceComposition.Limits(16, 16, 16, 1024, 2 << 20, 1 << 20));
var context = NavigationContext.composition(input, contextLimits);
```

In `RobotHost.resolveNavigation`, supply separate planning and live worlds with matching revisions. Tag the starting state with `Optional.of(initial)` and the destination with `Optional.of(Domain.GROUND)`. For manual delivery omit the target argument of `navigateTo` and call `journey.receiveMovement(receipt, work)` for the returned command.

For explicit dispatch, use the same context and [receipt lifecycle](journey.md). Sample every advance, apply it once, read the new state and submit the receipt with its original execution and sequence. A transition retains ownership. At landing the host must observe support 2 before the last walk. Release control only on the confirmed final advance or a confirmed stop.

## Check the landing

For every candidate check body identity, source revision, supports and velocity. On a transfer require aligned x and z, with exactly one supported endpoint. Check the trajectory enclosure enlarged by the body's half-extents against the floor and barrier. A surface segment with zero endpoint velocities stays on a straight line inside its convex platform. Different geometry needs its own continuous contact proof. Report only the coverage you actually checked.

A successful `MovementWorld.validate` reports `MovementCoverage.WHOLE_MOVEMENT` only after a full check. Return `MovementCoverage.ENDPOINTS` to simulate incomplete evidence. Inspect `journey.navigation().flatMap(Robot.Navigation::planning)`. In this scenario, incomplete coverage yields `Status.UNSUPPORTED` and a missing connection yields `Status.NO_PATH`.

Run the following checks for each start.

1. With full validation, reach the goal with zero velocity. From the platform expect 69 effects over eight seconds. From the air expect 43 over five seconds. The first receipt with support 2 is number 60 or 34 respectively.
2. Keep the exit link and provide only endpoint coverage for the descent to the second platform. Planning must fail before any launch or advance.
3. Remove both directions between ports 2 and 3. The graph has no route to the goal. The validator should receive no proposed descent onto the second platform.

[Record the explicit run](replay.md) with its initial domain, movement configuration, port table and proof policy. Replay with a fresh host and no physical target. The test assumes a stable world. If support changes in flight, use a fresh observation and the host's approved recovery protocol. The preflight refusal test does not demonstrate an emergency landing.

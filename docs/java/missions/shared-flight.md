# SDK scenario — two bodies on one map

Build the [drone volume](drone.md) once. A light courier and a cargo carrier use the same sparse volume and catalogue. Their body checks, selected movement, work grants, execution identities, observations and receipts belong to separate journeys. Poll both on one host thread. They can hold control of their respective bodies at the same time.

## Supply the geometry and physics

Keep the structural roof in the volume. Replace the hanging panel in both physical views with two panels spanning X = 2.5 through 5.2. The lower edge is Y = 1.35 for Z from 0 to 4, and Y = 1.55 from 4 to 8. Separate the lanes with a solid wall spanning Z = 3.9 through 4.1. All three solids belong to the same scene. A body cannot change lanes. This tests map sharing and isolation. Crossing traffic requires a separate coordination policy.

| Setting | Light courier | Cargo carrier |
|---|---:|---:|
| Body / owner ID | 1 / 800 | 2 / 801 |
| Initial Z coordinate | 1 | 7 |
| Half-extents in metres | (0.2, 0.2, 0.2) | (0.2, 0.4, 0.2) |
| Permitted key | `light` | `cargo` |
| Mass in kg | 2 | 2 |
| Maximum force in N | 16 | 2 |
| Maximum acceleration in m/s² | 8 | 1 |
| Phase duration in seconds | 2 | 4 |

For each body, start at X = 0.5 and Y = 1 and resolve destination 17 to X = 7 and Y = 5.5 in its lane. Use the same fixed orientation and zero gravity as the drone. Select a spatial cubic with both acceleration limits set to the table value, no impulses, no support, speed and range capped at 100 and duration capped at 10. Set cost per second to 1 with no fixed cost. Offer just the selected phase duration. Keep the 0.125 s movement step.

## Start two journeys

Use two [standard journey](journey.md) setups with distinct hosts and physical targets. The same context is passed to both. The work amount is a per-call grant.

```java
var courier = Robot.builder(800, 1).usingProfile(light).in(context).host(lightHost)
    .navigateTo(MissionValue.integer(17), limits, work, 0, Optional.of(lightActuation));
var carrier = Robot.builder(801, 2).usingProfile(cargo).in(context).host(cargoHost)
    .navigateTo(MissionValue.integer(17), limits, work, 0, Optional.of(cargoActuation));
```

Check each open result independently. On the owner thread, call `tick(now, current, .125, work)` once per active journey with that body's observation. Inspect each returned status and phase. A pilot that finishes early releases its own body. Continue polling the other. Close each journey after settlement.

## Expand each profile and take over delivery

Create one `MovementCatalogue` with the two declarations and a third entry `limited` for the negative test. Resolve each [profile](../navigation/README.md) separately. Give each selection and resulting snapshot distinct revisions. The example uses 128 states and a MiB for repair.

```java
try (var selection = catalogue.select(selectionLimits, key);
     var builder = NavigationProfile.profile(settings)) {
    return builder.movements(selection)
        .routing(SearchStrategy.A_STAR)
        .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .125))
        .limits(profileLimits)
        .repair(new RepairSettings(repairRevision, IncrementalStrategy.LPA_STAR,
                                   1 << 20, 128))
        .resolve(catalogueRevision);
}
```

Keep the context and profiles open through settlement. For explicit delivery, open fresh journeys with `Optional.empty()` for actuation and run the [command and receipt loop](control-loss.md#explicit-driver-with-recording) separately for each. Sample advances on the journey that issued them. Route receipts by execution and sequence. A sequence number alone is ambiguous because both executions begin at 1.

## Test isolation and replay

1. Poll the light courier first. Both arrive. Expect 119 commands in 14 simulated seconds for the courier and 231 in 28 seconds for the carrier.
2. Exchange the lanes. The carrier now reaches Y = 1.4 under a panel at 1.35. Require a completed search with no path, zero commands and an unchanged starting observation. The courier still arrives.
3. Restore the lanes. Select only `limited` for the carrier. Keep its acceleration limit of 1 but offer only two-second phases. A two-metre rest-to-rest cubic requires a peak acceleration of 3 m/s² in two seconds and 0.75 m/s² in four. The fast offer cannot cross this graph. The courier must repeat its original flight exactly.
4. Restore the cargo profile and poll the carrier first. Compare each body's ordered observations with the first run. Poll order must leave both flights unchanged.

Record the explicit runs including the two refusals. Use separate [replay](replay.md) inputs with the original profile, geometry, lane, revisions and body. The example reserves 128 KiB per two-second profile and 256 KiB for four-second phases. Verify each replay with a fresh pilot and no physical dispatch. The absence of commands alone cannot distinguish a refusal from an incomplete search.

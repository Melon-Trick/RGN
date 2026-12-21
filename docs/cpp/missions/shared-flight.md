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

The following example assumes resolved profiles, a shared context and two hosts that resolve the destination against the correct body. Each host keeps its own planning snapshot and checks the live revision before dispatch. The physical grants are separate from planning.

```cpp
auto open = [&](std::uint64_t owner, rgn::MovementBody body,
                const auto& profile, const auto& host, auto& work) {
    return rgn::RobotBuilder(owner, body)
        .usingProfile(profile).in(navigation).host(host)
        .navigateTo(rgn::MissionValue{std::int64_t{17}}, limits, work);
};
auto courier = open(800, {1}, light, lightHost, lightWork);
auto carrier = open(801, {2}, cargo, cargoHost, cargoWork);
```

Check each open result independently. In the observation handler, tick each active journey once. The second pilot stays active after the first arrives.

```cpp
if (courier.journey && !courier.journey->finished()) {
    auto step = courier.journey->tick(now, lightObservation, .125,
                                     lightWork, lightTarget, lightPhysics);
    inspect(1, step.status, step.phase);
}
if (carrier.journey && !carrier.journey->finished()) {
    auto step = carrier.journey->tick(now, cargoObservation, .125,
                                     cargoWork, cargoTarget, cargoPhysics);
    inspect(2, step.status, step.phase);
}
```

Here `inspect` is the application's status handler. A failed open or missing input for one body never authorizes acting on behalf of the other.

## Expand each profile and take over delivery

Create one [catalogue](../getting-started/README.md) with the two descriptions and a third entry `limited` for the negative test. Use the following setup per key with distinct revisions. The common settings use A* and a 128-state search ceiling. The example grants a MiB to repair. Use setup grants appropriate for your own scene.

```cpp
const std::array<std::string_view, 1> keys{key};
auto resolved = rgn::NavigationConfigurationBuilder()
    .common(common, {60, 1})
    .requestPolicy({.strategy = true, .incremental = true})
    .movements(catalogue, keys, {71, version})
    .movementRequestPolicy({})
    .resolve({61, version}, captureLimits, setup, memory);
if (!resolved.configuration)
    return;
auto result = rgn::NavigationProfileBuilder()
    .configuration(*resolved.configuration)
    .repair({std::string(rgn::searchAlgorithms::lpaStar), {1 << 20, 128}, {62, version}})
    .build(captureLimits, setup, memory);
```

Use the profile only after checking `result.profile`. For explicit delivery, keep one [command and receipt loop](control-loss.md#explicit-driver-with-recording) per body. Switch to the tick overload without the target, submit only a new command, then deliver its receipt to that same journey. Give each trace writer its own buffer.

## Test isolation and replay

1. Poll the light courier first. Both arrive. Expect 119 commands in 14 simulated seconds for the courier and 231 in 28 seconds for the carrier.
2. Exchange the lanes. The carrier now reaches Y = 1.4 under a panel at 1.35. Require a completed search with no path, zero commands and an unchanged starting observation. The courier still arrives.
3. Restore the lanes. Select only `limited` for the carrier. Keep its acceleration limit of 1 but offer only two-second phases. A two-metre rest-to-rest cubic requires a peak acceleration of 3 m/s² in two seconds and 0.75 m/s² in four. The fast offer cannot cross this graph. The courier must repeat its original flight exactly.
4. Restore the cargo profile and poll the carrier first. Compare each body's ordered observations with the first run. Poll order must leave both flights unchanged.

Record the explicit runs including the two refusals. Use separate [replay](replay.md) inputs with the original profile, geometry, lane, revisions and body. The example reserves 128 KiB per two-second profile and 256 KiB for four-second phases. Verify each replay with a fresh pilot and no physical dispatch. The absence of commands alone cannot distinguish a refusal from an incomplete search.

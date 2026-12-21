# Drive two wheels around a moving obstacle

Use a [Robot journey](journey.md) when the host can supply several feasible wheel programs for the same destination. Here the host proposes a straight path and two mirrored detours. RGN uses LPA* and physical validation to choose a route. The host checks both wheel limits and the moving obstacle again when applying the command.

## Start one trip

This example uses sampled movements. One unit of model time is **one host tick**, or 0.25 seconds here. The maximum advance and the requested step are both 1. Configure the trace with one metre per distance unit and 0.25 seconds per time unit. Keep the pilot, context and profile alive until settlement.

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
// Once per fresh observation
auto next = journey.tick(now, observation, 1, logic, *pilot, physical);
```

For explicit delivery, omit the last two tick arguments. Apply each returned command once through the same actuator and report its observed receipt using `journey.receiveMovement(receipt, logic.work)`. Use [bounded replay](replay.md) to check a recording with a fresh pilot and no physical dispatch.

## Build the three alternatives

Use X and Z as the floor plane. Start at (0, 0) facing +X and finish at (4√3, 0) with the same heading. Both endpoints are stationary with support 1. The source has two nodes, three outgoing actions at node 0 and the same three incoming actions at node 1. Give each program a distinct model revision. The host state records yaw in microradians with an offset of 2,000,000.

| Program | Tick count | Curvature in inverse metres | Cost in metres |
|---|---:|---|---:|
| Straight | 32 | 0 | 4√3 |
| Positive detour | 4 × 8 | +0.5, −0.5, −0.5, +0.5 | 8π/3 |
| Negative detour | 4 × 8 | Opposite signs | 8π/3 |

Each arc spans 60°. For a segment of length L and duration T, set u to elapsed ticks divided by T. Use distance L × 2u² up to the midpoint and L × (1 − 2(1 − u)²) afterwards. Speed is 4L × min(u, 1 − u) / T. For a curve, add curvature times distance to the initial heading. Integrate along the circle. This brings both wheels to rest at each arc boundary. Keep control of the body through those intermediate stops.

Build 32 `SampledMovementStep` values containing the terminal state and reference-point enclosure for each tick. Here neither axis reverses within a tick, so endpoint minima and maxima padded by 1e-10 m suffice. A general arc may require additional interior extrema. Check the full body separately.

```cpp
auto made = rgn::makeSampledMovement(
    {worldRevision, modelRevision, body, start, samples,
     rgn::MovementContact::continuousSupport, length, 0},
    1 << 16, work, memory);
if (!made.model) {
    reportFailure(made.status);
    return;
}
```

Keep the allocator alive for all retained models. Have the source return the selected immutable model from each edge description along with the exact canonical endpoints and duration 32. Supply source and graph revisions in the navigation request. The snapshot and live validator must agree on obstacle trajectory and time origin.

## Check the wheel envelope and crossing

In this frame a positive yaw turns +X toward +Z. Positive left wheel travel relative to the right increases yaw. With track width b = 0.5 m, linear speed v and signed curvature k, command left and right speeds v × (1 + kb/2) and v × (1 − kb/2). Cap each speed at 0.6 m/tick and each change at 0.15 m/tick². Require a minimum radius of 2 m. During this fixture's linear speed ramps the curvature is constant on each tick.

Both bodies are disks of radius 0.35 m. Place the obstacle at x = 2√3. For a crossing use z(t) = 0.45 + 0.3(t − 16), then repeat with the sign reversed. For each tick query the candidate's bounds and compute the minimum distance between that box in XZ and the obstacle's segment over the same interval. Require more than 0.7 m separation. This is conservative and may reject a path whose occupants reach the overlap at different times.

For a control run use z(t) = 4 + 0.3t. For a negative case use z(t) = 6(t − 15.5). All paths must be rejected even though the fast obstacle clears the robot at both integer instants. Raising the minimum radius to 2.1 m or reducing the wheel speed cap to 0.52 m/tick also removes both detours on the original crossing.

## Confirm the stop

For measured wheel travel l and r compute distance (l + r)/2 and yaw change (l − r)/b. With constant curvature, the chord is distance × sin(half turn) / (half turn), with the straight-line limit at zero. Advance along the midpoint heading. Compare the resulting state against the sampled reference. Send the actual observation, including heading, velocity and support.

Expect a begin followed by 32 advances, one release at 8 simulated seconds and zero speed on both wheels. Missing feedback, a stale forecast or a late start needs a fresh assessment. The example assumes a known synchronized crossing and ideal encoder feedback. Unknown actors, slip and timing jitter require additional host evidence.

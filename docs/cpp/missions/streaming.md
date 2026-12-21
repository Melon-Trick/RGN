# Cross a streamed world under a detail budget

A long trip needs a stable destination and a small set of loaded regions. Start with the [regional host](regional.md). In this example, a linear guide has one supported anchor per tile. The guide stores connections. The detail provider loads endpoints, and the world checks the swept body between them. Each crossing covers two units in two seconds at unit speed. Every advance lasts at most 0.25 seconds.

## Configure the trip

The profile selects Dijkstra. The host can hold the current and incoming windows together under a 128 KiB detail limit. It allows two missing-data retries, no restart and a guaranteed deceleration of one unit per second squared. These are fixture values. Set the guarantee from your actuator and include reaction and preparation time.

Inside the host's navigation resolver, attach the route to the request. The provider owns its cache and keeps each borrowed region alive until the release callback.

```cpp
auto route = std::make_shared<rgn::RobotRegionalRoute>(rgn::RobotRegionalRoute{
    topology, provider, {0}, {destination},
    {4096, 128 * 1024}, 2, 1.0, 0.25, 0.25
});
request.regional = route;
```

Open the journey in the caller.

```cpp
auto opened = rgn::RobotBuilder(owner, body)
    .usingProfile(profile)
    .regional(searches)
    .host(host)
    .navigateTo(std::int64_t(destination), limits, setup);
```

Keep the same ticket, world and topology revisions through the trip. A permit names the exact successor and must still be valid when the host applies the transition. A request to load a region grants no permission to enter it. Return missing data while loading. Publish a complete region at a tick boundary and retry with the next observation.

## Run one controller

After checking the open result, retain the journey. Run this once per host tick. The target owns submission and reconciliation.

```cpp
auto& journey = opened.journey.value();
auto result = journey.tick(now, observation, 0.25, work, target, physical);
if (auto state = journey.navigation(); state && state->regional) {
    auto& progress = *state->regional;
    recordWindow(progress.confirmedTransfers, progress.residentBytes);
}
```

Use the [explicit command loop](journey.md) to record the same trip. Omit the target, sample each advance, apply the returned command once, then return its receipt. Preserve manual priority and deduplicate by execution and sequence. A pending receipt can require reconciliation. Keep ticking until the journey settles, including after cancellation.

For a synchronous host that always returns a receipt, replace the automatic tick with this explicit version. The host supplies the actuator and receipt inspection. When recording, use the [recorded tick protocol](replay.md) in this loop.

```cpp
auto next = journey.tick(now, observation, 0.25, work);
if (next.command) {
    auto receipt = target.submit(*next.command, physical);
    auto update = journey.receiveMovement(receipt, work.work);
    inspectReceipt(update);
}
```

## Interpret the result

On failure, inspect `journey.problem()`. A complete exhausted search reports `NavigationIssue::noPath`. For `NavigationIssue::source`, inspect `source` for `SearchSourceStatus::missingData` or `memoryLimit`. A search may also report its own `NavigationIssue::memoryLimit` or `workLimit`. Inspect `journey.stopped()` for an observed stop.

| Situation | What to expect |
|---|---|
| All tiles available | A three-window trip has two confirmed transfers and 27 effects. Check the observed final support and the released owner. |
| First successor arrives late | One urgent demand. Publish before the next tick. No movement until the successor is ready. |
| First destination tile stays absent | Two requests, then missing data. No command. |
| Complete guide ends early | No path before any detail load. Check connectivity. |
| Only local crossing collides | No path after a swept-body check. Reconsider the selected corridor or the movement profile. |
| Next tile stays unavailable after a transfer | The next crossing cannot be committed safely. Brake, confirm the stopped body and release ownership before a new attempt. |
| Detail budget is one byte | Memory limit. Repeating the same load with the same cap cannot help. |

An exhausted search describes the graph or window it explored. It does not prove that every route in the world is blocked. A missing tile warrants a data request. A complete impasse requires a change in conditions or route. Verify that detail residence returns to zero on settlement. Account for the guide, search state, host cache and optional recording separately.

## Reproduce a delayed arrival

Start a [bounded recording](replay.md) before the first explicit tick. Include the profile, region versions and availability schedule in the scenario. Here the host writes a single byte with value 1 on the tick that publishes the missing successor. Other ticks carry no event. During replay, apply that byte only after the matching demand, restore the observation and return the recorded receipts to a fresh journey. Never connect the replay to an actuator. A changed input needs a new simulation or a new live observation.

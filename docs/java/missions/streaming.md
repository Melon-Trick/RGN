# Cross a streamed world under a detail budget

A long trip needs a stable destination and a small set of loaded regions. Start with the [regional host](regional.md). In this example, a linear guide has one supported anchor per tile. The guide stores connections. The detail provider loads endpoints, and the world checks the swept body between them. Each crossing covers two units in two seconds at unit speed. Every advance lasts at most 0.25 seconds.

## Configure the trip

The profile selects Dijkstra. The host can hold the current and incoming windows together under a 128 KiB detail limit. It allows two missing-data retries, no restart and a guaranteed deceleration of one unit per second squared. These are fixture values. Set the guarantee from your actuator and include reaction and preparation time.

Build the route inside the host's navigation resolver. Attach it through `Route.regional` as shown in the regional guide. Use the same destination in the journey.

```java
var caps = new RobotRegional.Limits(2, 4096, 4096, 4096, 128 * 1024, 2, 0);
var route = new RobotRegional.Route(topology, epochs::currentTopology, true,
    new RobotRegional.Declared(provider), 0, destination, caps, 1, .25, .25);
```

Open the journey in the caller.

```java
var physical = new RobotJourney.Actuation(target, work, scratchBytes,
    Optional.of(new RobotJourney.Sampling(work, scratchBytes)));
var opened = Robot.builder(owner, body)
    .usingProfile(profile)
    .regional()
    .host(host)
    .navigateTo(MissionValue.integer(destination), limits, work, 0,
                Optional.of(physical));
```

Keep the same ticket, world and topology revisions through the trip. A permit names the exact successor and must still be valid when the host applies the transition. A request to load a region grants no permission to enter it. Return missing data while loading. Publish a complete region at a tick boundary and retry with the next observation.

## Run one controller

After checking the open result, retain the journey until settlement. Run this once per host tick. The target owns submission and reconciliation.

```java
var step = journey.tick(nowNanos, observation, .25, work);
journey.navigation().flatMap(Robot.Navigation::regional).ifPresent(progress ->
    recordWindow(progress.confirmedTransfers(), progress.residentBytes()));
```

Use the [explicit command loop](journey.md) to record the same trip. Omit the target, sample each advance, apply the returned command once, then return its receipt. Preserve manual priority and deduplicate by execution and sequence. A pending receipt can require reconciliation. Keep ticking until the journey settles, including after cancellation.

For a synchronous host that always returns a receipt, replace the automatic tick with this explicit version. The host supplies the actuator and receipt inspection. When recording, use the [recorded tick protocol](replay.md) in this loop.

```java
var next = journey.tick(nowNanos, observation, .25, work);
if (next.command().isPresent()) {
    var command = next.command().orElseThrow();
    Optional<SampleResult> samples = command.kind() == CommandKind.ADVANCE
        ? Optional.of(journey.samplePending(command.sequence(),
              command.before().source(), work, scratchBytes))
        : Optional.empty();
    var receipt = actuator.applyOnce(command, samples);
    inspectReceipt(journey.receiveMovement(receipt, work));
}
```

## Interpret the result

Inspect `RobotRegional.Progress.status()` on failure. The native search reports `Status.NO_PATH` when it exhausted the available choices with full coverage. Handle `Status.MISSING_DATA`, `Status.MEMORY_LIMIT` and `Status.WORK_LIMIT` separately. Inspect the observed stop through `journey.stopped(stopLimits)` and close its handle.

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

# Record a Robot journey and locate the first divergence

Include `<rgn/mission/robot_trace.h>`. Use this diagnostic with the [Robot journey](journey.md). The host supplies the backing storage and decides whether to export the captured bytes. There is no background recorder or implicit file access.

## Define a reproducible scenario

Give your host format a stable identity and version. Include enough data to rebuild a fresh isolated journey without access to the original application. Version the decoder as well as the data. A revision alone cannot reconstruct a mesh or a custom movement callback.

| Input | What the host must supply |
|---|---|
| Configuration | Resolved profile and limits, model parameters and revisions, selected strategies, destination, initial clock, execution identity, coordinate frame and body shape |
| Geometry | World snapshot, relevant topology, anchors, contacts and any required collision data |
| Tick events | Changes since the previous observation in their original order, including topology edits, missing regions, host decisions, cancellations and any avoidance input |
| Timing | Mission time in nanoseconds, physical step, scale of one world unit in metres and one physical time unit in seconds |
| Work | The grant actually available immediately before each tick or receipt |

Use plain portable data. Avoid pointers, object dumps, process-local registries and native handles. A custom model needs its versioned implementation or a reproducible record of its answers. For a known empty world, encode an explicit empty-scene descriptor. Empty configuration or geometry indicates missing data.

```cpp
rgn::RobotTraceScenario scene{
    schemaRevision, resolvedProfileRevision, worldRevision, body,
    metresPerUnit, secondsPerTimeUnit, configBytes, geometryBytes};
rgn::RobotTraceWriter trace(storage, scene);
```

The writer borrows a writable `std::span<std::byte>` exclusively and copies the scenario bytes at construction. Keep storage alive and separate from the input buffers. Check the initial status. A failed recorder must leave the live journey free to settle.

## Keep automatic delivery

Pass the same writer on every tick, starting with the first observation. Supply the event payload for this tick and an optional avoidance input. Keep the inputs stable while the call runs.

```cpp
auto result = journey.tick(now, observation, dt, operation,
                           target, physical, trace, eventBytes, avoidance);
```

The journey records the decision before invoking the target and the receipt after submission or reconciliation, using the remaining decision credits at each boundary. Never submit the command again. Continue polling through uncertainty and cancellation. The replay verifies decisions and receipts without driving the physical target. It cannot reproduce a device exception or verify the device's internal state. If the physical or decision grant blocks the call before a decision, the writer marks a gap.

Check the live result even after the writer exceeds its capacity. Finish the writer only once the journey has settled. Use the ordinary target overload when diagnostics are disabled.

## Observe the existing command loop

Capture the input before calling the journey. Record the decision immediately afterwards. The application still handles manual priority, effect deduplication and receipt reconciliation. In the example, `submitOnceOrReportUnknown` is the application's physical boundary. It checks authorization at the actual effect and returns an unknown outcome if application is uncertain.

```cpp
const auto remaining = [&] {
    return operation.work.limit() - operation.work.used();
};
rgn::RobotTraceTick input{now, observation, dt, remaining(), eventBytes};
auto result = journey.tick(input.now, input.observation, input.step, operation);
trace.tick(input, result, journey.problem());

if (result.command) {
    auto receipt = submitOnceOrReportUnknown(*result.command);
    auto grant = remaining();
    auto update = journey.receiveMovement(receipt, operation.work);
    trace.receipt({receipt, grant}, update);
}
```

Record every returned receipt, including unknown outcomes and their later reconciliation. Keep the same execution and sequence. A pending command must never be resubmitted. Record ticks without commands too, including waits and settlement. This example assumes explicit delivery.

If a required input is unavailable to the recorder, call `trace.missing()`. Keep driving the real body. After `journey.finished()`, call `trace.finish(journey)`. Only `complete` indicates a terminal record was written. A byte limit leaves a prefix of whole records, which cannot establish complete replay. Pass exactly `trace.bytes()` to your chosen storage adapter. Its span is valid only while the original buffer is intact.

## Replay without actuators

Keep the recorded bytes immutable. Reject an unsupported host schema, incompatible world or profile and requests beyond the diagnostic budget. Resolve the scenario in a fresh host with no connection to real actuators. The helper operations below are application code. They rebuild the scenario, restore observations, consume events and enforce the host's limits.

```cpp
rgn::RobotReplay replay(bytes, maximumBytes);
if (replay.status() != rgn::RobotTraceStatus::ready)
    return report(replay.status(), replay.record());
auto simulation = openIsolatedHost(replay.scenario());
auto& journey = simulation.journey();

while (auto input = replay.next()) {
    if (auto* tick = std::get_if<rgn::RobotTraceTick>(&*input)) {
        simulation.restore(tick->events, tick->observation);
        simulation.requireAllowed(tick->availableWork);
        rgn::WorkBudget budget(tick->availableWork);
        rgn::WorkContext operation{budget, simulation.scratch()};
        auto result = journey.tick(tick->now, tick->observation, tick->step, operation);
        replay.verify(result, journey.problem());
    } else if (auto* ack = std::get_if<rgn::RobotTraceReceipt>(&*input)) {
        simulation.requireAllowed(ack->availableWork);
        rgn::WorkBudget budget(ack->availableWork);
        replay.verify(journey.receiveMovement(ack->receipt, budget));
    } else {
        replay.verify(journey);
    }
}
return report(replay.status(), replay.record());
```

For avoidance, reconstruct and pass the same avoidance input on the corresponding tick. Abort if any host event cannot be restored. Apply a cumulative diagnostic work ceiling in addition to the per-call grants. Data supplied by a file cannot authorize more resources or a real movement.

## Interpret the result

Record numbers start at one after the header. Each tick, receipt and terminal marker occupies one record. Verify exactly once before requesting another input. Failure is sticky. A changed command stops the reader before the old receipt becomes available.

| Status | Meaning |
|---|---|
| `complete` | All comparisons and the terminal result matched, with no trailing bytes |
| `decisionMismatch` | Decision status, journey phase, execution event or navigation problem changed |
| `commandMismatch` | Command presence, identity, timing, program, state, model, source or permission changed |
| `receiptMismatch` | The receipt has no matching pending command or the resulting update changed |
| `terminalMismatch` | Final phase, problem, failure or arrival evidence changed |
| `byteLimit`, `missingData` | Storage limit, unavailable input, incomplete record or missing end marker |
| `invalid`, `unsupportedVersion` | Invalid structure, wrong call order or an unsupported container version |

The native format checks finite binary64 values exactly. This is intentionally stricter than a physical arrival tolerance. A changed command requires new observations from a separately identified closed-loop simulation or the real host. Reusing an old receipt cannot validate the new trajectory. A matching run shows consistency with the supplied data. It does not authenticate the recording or establish live-world safety.

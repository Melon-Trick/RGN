# Record and replay a journey

Use this diagnostic when the same goal seems to produce a different command after a host, world or planner change. Java uses the [Robot journey](journey.md) and its native recorder. Capture is optional, in memory and disabled on a new journey. The application owns any persistence.

## Record the inputs you can reproduce

Define a versioned host schema. Encode the resolved profile, movement models, start time, goal, limits, topology and geometry with explicit units and stable IDs. Include host state and per-tick changes such as observation availability, cancellations, world edits, and any avoidance input. Choose a deterministic field order and never store live handles. The host must implement both encoding and restoration.

Open the same journey you normally use. Keep the automatic target installed if it already handles dispatch. The native recorder observes the command before submission and the receipt on return, including reconciliation of an uncertain effect. Your host still owns permissions, sampling, physical limits and duplicate suppression.

```java
var limits = new RobotTrace.Limits(recordingBytes, eventBytes);
var scene = new RobotTrace.Scenario(schemaRevision, effectiveProfile, worldRevision,
    body, metresPerUnit, secondsPerTimeUnit, encodedSettings, encodedGeometry);
var started = journey.startRecording(scene, limits);
boolean recording = started == RobotTrace.Status.READY;
```

Start once before the first tick, receipt or cancellation. A wrong body gives `SCENARIO_MISMATCH`. A header that does not fit gives `BYTE_LIMIT`. A failed start leaves recording disabled. Keep driving the journey even when diagnostics fail.

```java
// Once per observation, on the journey's owning thread.
var result = recording
    ? journey.tickRecorded(nowNanos, observation, step, work, avoidance, events)
    : journey.tick(nowNanos, observation, step, work, avoidance);
handleDecision(result);
// Only explicit delivery returns commands. An automatic target owns
// submission and reconciliation throughout recording.
result.command().ifPresent(command -> {
    var receipt = submitOrReconcileOnce(command);
    journey.receiveMovement(receipt, receiptWork);
});
```

With an automatic target, omit the entire `result.command().ifPresent(...)` block. Replay consumes the recorded receipts without calling that target. The remaining decision work at each receipt is recorded exactly. An explicit driver that grants a fresh budget for every receipt can therefore produce different bytes even for identical effects.

Ordinary `tick` records an empty event payload while recording is enabled. Call `missingTraceInput()` if an input is lost. Oversized events also mark a gap. This does not cancel the journey. Handle uncertain receipts through the [normal settlement protocol](journey.md).

After `finished()` and before `close()`, call `capture()` on a recording journey. Only `COMPLETE` signals a terminal record. A prefix can help localize a problem, even when it cannot demonstrate arrival. A complete capture can also describe cancellation or failure.

## Inspect and restore offline

Load the matching Java and native library pair first. Bound the file read before creating the array. Treat data from a recording as untrusted. Validate the host schema and resolve the expected scene independently. Restore a fresh profile, world, owner identity and host disconnected from physical devices. Keep the adapters alive for the synchronous call. The application supplies `sandbox` and the decoding functions in this example.

```java
var header = RobotTrace.inspect(bytes, limits.maximumBytes());
if (header.status() != RobotTrace.Status.READY) {
    reportHeaderError(header.status());
    return;
}
var sandbox = reconstructAndCheck(header.scenario().orElseThrow());
var replay = new RobotTrace.Replay(bytes, sandbox.expectedScenario(), limits, replayWork,
    (now, observation, step, events) -> {
        if (!sandbox.restore(now, observation, step, events))
            return Optional.empty();
        return Optional.of(new RobotTrace.Restored(sandbox.cancelled(), sandbox.avoidance()));
    });
var report = Robot.builder(owner, body)
    .usingProfile(sandbox.profile())
    .in(sandbox.context())
    .host(sandbox.host())
    .replayTo(goal, journeyLimits, setupWork, startNanos, replay);
```

Select `regional()` too if the original journey used a regional provider. Recreate any custom registry selections. Restore the observation before navigation callbacks run. For a tick without cancellation or avoidance, return `Optional.of(new RobotTrace.Restored())`. Never enter another native owner operation from the callback. A missing input or exception stops the replay. Inspect `report.cause()` for the original exception.

## Interpret the first difference

Record zero covers setup and the header. Check `opening()` if setup failed. Tick, receipt and terminal records are numbered from one. The native reader stops at the first discrepancy. No target is installed and no command is returned to the caller.

| Status | What to check |
|---|---|
| `READY` | Recording started, a prefix is still open, or header inspection succeeded |
| `COMPLETE` | All comparisons including the terminal phase succeeded during replay |
| `SCENARIO_MISMATCH` | Schema, profile or world revision, body, units or encoded host payloads differ |
| `DECISION_MISMATCH` | Status, phase, execution event or navigation problem changed |
| `COMMAND_MISMATCH` | Command identity, presence, permission, timing, program, model or state changed |
| `RECEIPT_MISMATCH` | Receipt identity or the resulting update changed |
| `TERMINAL_MISMATCH` | Final phase, problem, failure or arrival evidence changed |
| `MISSING_DATA`, `BYTE_LIMIT` | Lost event, incomplete input, storage or event ceiling |
| `WORK_LIMIT` | The replay grant cannot cover the next operation |
| `INVALID`, `UNSUPPORTED_VERSION` | Malformed data, failed opening or incompatible container |

Finite floating-point outputs compare bit for bit. Physical arrival still uses the configured tolerances. A different command must be evaluated using new observations in a separate simulation or live host. An old receipt cannot validate a different command.

## Account for memory and work

- Recording reserves the byte ceiling and a separate event scratch area. Header encoding temporarily copies both host payloads. Each `capture()` copies the written prefix to a new Java array. Export once when practical.
- Inspection and replay copy the input once into bounded native memory. Scenario comparison also temporarily holds the expected payloads. The callback receives a fresh array bounded by `maximumEventBytes`. Keep input arrays unchanged during each call.
- Opening uses its own grant. Each operation must fit its full recorded grant within the remaining replay budget. The balance decreases by actual consumption, including avoidance conversion. The reported work excludes opening, file reads, decoding time and JVM allocations. Limit those separately.

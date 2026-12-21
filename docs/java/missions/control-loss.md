# SDK scenario — recover a lost receipt and hand back control

Use a [standard journey](journey.md) with a host that resolves destination 17. Run the same two directed one-second edges at 0.125-second intervals. The Java test uses x = 0, 1, 2 with constant unit velocity along x in an empty world. It uses a sampled acceleration driver and a separate braking model. The portable native flight starts at x = 32 and uses a force-based actuator. Restore the scenario declared by each recording.

## Short driver

Use the same profile, source, work grants and target settings for both executions. The following snippets assume a controller that owns the journey across ticks and has already created the limits described in the journey guide.

```java
var sampling = new RobotJourney.Sampling(work, bytes);
var actuation = new RobotJourney.Actuation(target, work, bytes, Optional.of(sampling));
var opened = Robot.builder(owner, body)
    .usingProfile(profile).in(context).host(host)
    .navigateTo(MissionValue.integer(17), limits, work, 0, Optional.of(actuation));
var journey = opened.journey().orElseThrow();
```

In the observation handler, request cancellation on the edge that transfers control. Apply the independent permission check inside the target immediately before any effect.

```java
if (takeoverRequested)
    journey.cancel();
var result = journey.tick(nowNanos, current, step, work);
```

`RobotJourney.Target.submit` sees new commands. Check the execution identity, sequence, source and current body. Retain the actual receipt even when the response channel loses it. `reconcile` returns the retained outcome for that identity. While the outcome is uncertain, return `Disposition.UNKNOWN` without submitting a second effect.

## Explicit driver with recording

Open a fresh journey with the same arguments and `Optional.empty()` instead of `Optional.of(actuation)`. Start [recording](replay.md) before the first tick. Here `device` is the application's physical boundary. It consumes validated sample references for advances and can query a previous response by execution and sequence. Its methods must enforce the same physical and memory limits as the automatic target.

```java
if (takeoverRequested)
    journey.cancel();
var events = takeoverRequested ? new byte[] {2} : new byte[0];
var result = journey.tickRecorded(nowNanos, current, step, work,
                                  Optional.empty(), events);
var outstanding = journey.pendingMovement();
if (outstanding.isPresent()) {
    var pending = outstanding.orElseThrow();
    Receipt receipt;
    if (result.command().isPresent()) {
        var samples = pending.kind() == CommandKind.ADVANCE
            ? Optional.of(journey.samplePending(pending.sequence(), current.source(),
                                                work, bytes))
            : Optional.<SampleResult>empty();
        receipt = device.dispatch(pending, samples);
    } else {
        receipt = device.resolve(pending.execution(), pending.sequence());
    }
    var update = journey.receiveMovement(receipt, work);
    inspect(update);
}
```

Use the nested `MovementExecution` types `CommandKind`, `Receipt`, `Disposition` and `SampleResult`. Inspect statuses before using the results. A failed sample must prevent an unverified advance. A confirmed refusal and an uncertain effect need distinct receipts.

## Verify the outcome

| Injection | What to check |
|---|---|
| First command applied, response lost | One reconciliation, eighteen applications and an arrival matching the current observation. |
| Revise the body world just before dispatch | A stale command causes no movement. |
| Reject the initial command | A declined receipt causes a failed journey without arrival. |
| Take over after the first advance | The next command interrupts. Check the retained stop observation and zero velocity before closing. |

In the Java fixture the simulated stop settles immediately. In the native recording the brake is asynchronous. Let the recorded receipts determine the outcome of offline replay. The flight decoder consumes event byte 1 when the initial route becomes available and restores byte 2 with `new RobotTrace.Restored(true, Optional.empty())`. Omitting the second event must produce a decision mismatch before any stop receipt is consumed.

The SDK contract category is `controlLoss`. It compares automatic dispatch with explicit submission and replay on fresh journeys. A completed recording means the result was captured. Always inspect the terminal phase separately before publishing arrival.

# SDK scenario — recover a lost receipt and hand back control

Start a [standard journey](journey.md) to destination 17. Use the same profile, source, grant, clock and physical target in both versions below. Run one incident at a time with a fresh journey and target.

## Set up the flight

The reference fixture uses a three-state directed chain at x = 32, 33 and 34, with y = z = 0. Start at the first state with velocity (1, 0, 0), in free space without gravity or support. The body half-extents are (0.2, 0.5, 0.2). Each edge takes one second. Use LPA* with at most 128 states and 128 queue entries. The actuator has mass 2, maximum force 1,000, impulse speed limit 20 and braking acceleration 20. The observation step is 0.125 seconds. The mission clock is separate.

Use body 1 and a fresh execution identity. The host resolves the route once the initial input becomes available. The target checks the command against the current source revision and control permissions at dispatch. The host keeps the original response by execution revision and sequence until reconciliation. The test target can retain just the latest response because each body has one outstanding command.

## Short driver

Use the target overload every host tick. Here `current` is a fresh physical observation. The target advances any pending brake under the physical grant before publishing it. `operation` and `physical` are separate work contexts.

```cpp
if (takeoverRequested)
    journey.cancel();
auto result = journey.tick(now, current, step, operation, target, physical);
```

Check the returned status and phase. A pending receipt retains its owner. Keep the controller alive and continue observing until settlement. A stop request cannot establish physical release by itself.

## Explicit driver with recording

Open the same journey and create a [trace writer](replay.md) before the first tick. Supply the available-input event as byte 1 and manual takeover as byte 2 in this flight schema. All other ticks have an empty event range. In your own schema define the event format explicitly.

```cpp
const auto remaining = [&] {
    return operation.work.limit() - operation.work.used();
};
if (takeoverRequested)
    journey.cancel();
rgn::RobotTraceTick input{now, current, step, remaining(), events};
auto result = journey.tick(input.now, input.observation, input.step, operation);
writer.tick(input, result, journey.problem());

if (const auto* pending = journey.pendingMovement()) {
    auto receipt = result.command
        ? target.submit(*result.command, physical)
        : target.reconcile(pending->execution(), pending->sequence(), physical);
    auto credits = remaining();
    auto update = journey.receiveMovement(receipt, operation.work);
    writer.receipt({receipt, credits}, update);
}
```

The example target converts uncertain delivery into `ExecutionReceiptStatus::unknown`. The receipt is returned even if the device has already applied the command. An exception in a host adapter also requires reconciliation if the effect might have happened. Check every update, preserve unresolved identities and report capture gaps separately. Finish the writer only once the journey has settled.

## Run the four injections

| Injection | Expected evidence |
|---|---|
| Hide the first applied response and return unknown | The next reconciliation recovers that same response. Eighteen unique commands and nineteen receipts end in observed arrival. |
| Advance the live world revision after the proposal but before the first effect | The original command is stale. No actuator effect or physics step occurs. |
| Deny the first command at the authority boundary | The host declines the command. The journey fails with no arrival. |
| Request manual takeover after begin and one advance | The third submission is an interrupt. This physical target returns unknown until its braking tick. Confirm zero velocity, released ownership and a stop proof. |

For a negative replay, omit byte 2 when restoring the takeover. The first decision differs after two receipts. Stop at that point. Feeding the saved braking receipt to a new drive command would associate the observation with the wrong effect.

In the SDK test build, run `rgn.navigation-session-contracts robot-trace-faults`. To inspect one recording use `robot-trace-export flight.rgn takeover` on that executable and replay it with `robot-trace-replay flight.rgn`. The other export names are `lost`, `stale` and `refused`. Use a new output file. Capture is in memory unless export is explicitly requested.

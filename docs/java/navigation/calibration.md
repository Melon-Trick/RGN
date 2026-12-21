# Passive motion calibration

Use `MovementCalibration` from `rgn.navigation.execution` with a
[Robot journey](../missions/journey.md). Java forwards the confirmed pair to
the [native estimator](../../cpp/navigation/calibration.md). That guide
defines units, formulas, eligibility, uncertainty and confidence. The
binding and native library must share JNI revision 138 or a compatible
later contract. Calibration is off unless you open and feed an owner.

## Open a confined experiment

```java
var domain = new MovementCalibration.Domain(body, worldRevision, modelRevision, setup);
var errors = new MovementCalibration.Tolerances(
    gainError, brakingError, driftError, latencyError);
var settings = new MovementCalibration.Settings(
    pairLimit, minimumFit, minimumValidation, velocityNoiseFloor,
    travelNoiseFloor, allowedDurationError, errors);
var build = MovementCalibration.open(domain, fitExecution, settings,
    MovementCalibration.Mode.AGGREGATE,
    new MovementCalibration.Limits(diagnosticCredits, nativeBytes));
if (build.calibration().isEmpty()) {
    logFailure(build.status());
    return;
}
try (var calibration = build.calibration().orElseThrow()) {
    collect(calibration, firstJourney);
    var result = calibration.beginValidation(otherExecution);
    if (result == MovementCalibration.Status.ACCEPTED) {
        collect(calibration, independentJourney);
        var gain = calibration.report().response();
        inspect(gain.confidence(), gain.checked(), gain.maximumAbsoluteError());
    }
}
```

Here `collect` is the application's existing tick and receipt loop. Keep
the owner on one thread. Use a distinct execution for validation, preserving
the body, model, world and setup. Validation freezes the fitted means. It
does not replenish the work grant or pair capacity. Inspect `report()`
occasionally for cumulative work, native bytes, fitted ranges and errors.
The native quota covers the fixed peer. Java projections use JVM memory.

## Feed the existing receipt loop

For an advance, keep the command and its reference samples from
`journey.samplePending(...)` until the real receipt is reconciled. Use
the reported execution event. For example, inside the explicit loop:

```java
var update = journey.receiveMovement(receipt, executionWork);
if (command.kind() == MovementExecution.CommandKind.ADVANCE
        && update.report().isPresent() && samples.references().isPresent()) {
    var status = calibration.observe(setup, command,
        samples.references().orElseThrow(), receipt,
        update.report().orElseThrow().event(), applicationTiming);
    if (status != MovementCalibration.Status.ACCEPTED)
        logSkippedMeasurement(status);
}
```

Supply `Optional.empty()` for unknown timing. Otherwise supply
`Optional.of(new MovementCalibration.Timing(dispatched, applied))` using
the observation clock. Never infer application time from receipt delivery.
Never resubmit a command to collect data.

Choose `Mode.DETAIL` when per-step inspection is needed. After an accepted
call, `calibration.detail()` exposes only the latest readings. Each reading
is optional. For instance, a steady cruise offers no evidence for braking
or acceleration response. A rejected observation clears the previous detail.
An aggregate owner returns no detail. Both modes are passive and leave
motion constraints, steering and authority untouched.

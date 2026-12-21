# Passive motion calibration

Use this opt-in diagnostic to compare a predicted interval with the observed
effect of a confirmed advance. It never writes to disk, sets limits, requests
a test maneuver or changes a route. Keep using the normal [Robot journey](../missions/journey.md)
for planning, admission and receipt reconciliation. Without a calibration
object there is no measurement loop.

## Define the experiment

Choose one body, world revision, movement model and host setup. Change the
setup revision whenever the controller, axes, clock, actuator or units change.
Start a separate experiment for a different scope. Use the same length and
time units as your observations and movement samples.

```cpp
#include <rgn/navigation/calibration.h>

rgn::CalibrationDomain domain{body, worldRevision, modelRevision, setup};
rgn::CalibrationSettings settings{
    pairLimit, minimumFit, minimumValidation,
    velocityNoiseFloor, travelNoiseFloor, allowedDurationError,
    {gainError, brakingError, driftError, latencyError}
};
rgn::MovementCalibration calibration(domain, fitExecution, settings);
if (!calibration.valid())
    return invalidExperiment();
rgn::WorkBudget measurementWork(diagnosticCredits);
```

All revision identities and versions in the domain and fit execution must
be nonzero. Both sample minima must be positive and fit together in the
pair cap. Noise floors, duration error and per-metric tolerances must be
finite and nonnegative. Size the floors from sensor resolution. Set the
tolerances before looking at validation results.

## Observe once per confirmed advance

Keep the issued command, its model references at the beginning and end of
the interval and the final reconciled receipt. The host must pass the event
returned by the actual owner for that receipt. The diagnostic cannot
authenticate fabricated inputs. Never repeat the physical effect to obtain a
measurement. The normal receipt path runs even with no diagnostic credits.

```cpp
auto result = journey.receiveMovement(receipt, executionWork);
if (command.kind() == rgn::MovementCommandKind::advance && result.update) {
    auto input = rgn::CalibrationCommand::from(
        command, setup,
        {start.position, end.position, start.velocity, end.velocity},
        applicationTiming);
    rgn::CalibrationDetail detail;
    auto status = calibration.observe(input, receipt, result.update->event,
                                      measurementWork, &detail);
    if (status == rgn::CalibrationStatus::accepted)
        inspect(detail.reading(rgn::CalibrationMetric::drift));
}
```

Here `start` and `end` are already sampled model values. If sampling is
needed, do it before actuation against the matching physical world with a
separate budget. Omit the detail pointer for aggregates only. Supply
`std::nullopt` when dispatch or application time is unknown. A known
`CalibrationTiming{dispatched, applied}` must fall inside the observation
interval on the same monotonic clock. The elapsed observation interval must
agree with the planned duration within the configured error.

## Interpret the measurements

| Metric | Measurement | Eligible interval |
|---|---|---|
| Response | Observed velocity change projected onto the requested velocity change, divided by its magnitude. One means matching longitudinal gain. | Requested velocity change above its floor |
| Braking | Observed speed loss divided by elapsed time. Negative means the body sped up. | Requested speed drop above the velocity floor |
| Drift | Magnitude of observed displacement perpendicular to the reference chord, divided by elapsed time | Reference travel above its floor |
| Latency | Application time minus dispatch time | Both timestamps present and ordered |

Drift is an unsigned lateral speed. It does not reveal the side of a
deviation or a persistent parallel offset. Response includes any external
forces and does not identify a causal actuator model. Missing readings do
not enter a mean. An accepted interval with no eligible readings still uses
one pair slot. Inspect per-metric counts before interpreting zero values.

## Validate independently

```cpp
auto status = calibration.beginValidation(otherExecution);
if (status != rgn::CalibrationStatus::accepted)
    return invalidExperiment();
// Feed confirmed intervals from the second run through observe().
const auto& gain = calibration.report().metric(rgn::CalibrationMetric::response);
inspect(gain.confidence, gain.checked, gain.meanAbsoluteError);
```

The transition freezes the fit, resets sequence tracking for one distinct
execution and retains the overall pair limit. Use a genuinely separate path
under the same conditions. The library checks identity, not independence.
Each metric records its fitted mean, observed spread and ranges for starting
speed, elapsed duration and requested magnitude. The magnitude is velocity
change, speed drop, chord length or planned duration in the table order.
Ranges are inclusive, axis-independent and marginal. They do not prove
that all combinations or directions are safe.

Confidence starts unavailable. It is insufficient below the fit minimum and
unverified until enough held-out pairs have been checked. Outside-range
observations are counted separately and block validation. A held-out error
over tolerance rejects the estimate. Otherwise it becomes validated after
both minima. Mean and maximum absolute errors summarize only in-range
validation data. Confidence describes this experiment, never a probability
or a guaranteed stopping distance.

Every eligible call costs one diagnostic credit, including rejected inputs.
An invalid configuration or full pair cap fails before charging. A duplicate,
older observation, unconfirmed receipt, missing observation, clock mismatch,
incompatible domain or nonfinite computation cannot advance the accepted
cursor or partially update a metric. Sequence gaps between advances are
allowed. Use one owner thread and the same cumulative work grant. Storage
and work per pair are constant. Caller sampling costs are separate.

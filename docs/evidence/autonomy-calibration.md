# Calibration and inspection boundaries

## Existing evidence

A movement command identifies an execution and sequence, a starting observation,
a model, a candidate and its local time interval. The execution owner checks
the receipt, including any required coordination, regional and steering permits.
An applied receipt can carry an observation. Neither a proposal nor an unknown
receipt establishes what the actuator did. Use the same execution owner for
reconciliation. Never submit the command again for measurement.

Each observation identifies a body, source revision, version, clock, motion
state and optional owner. Compare observations only in the same units, clock
and frame. A change of owner, world or actuator configuration invalidates an
unqualified comparison. A position delta can include an external force. A
receipt interval includes sampling and transport. A precise actuator delay
requires a separately observed application time on a compatible clock.

The bounded Robot recording already carries scenario identities, unit scales,
opaque configuration and geometry, ordered ticks, host events and receipts.
Native and Java replay already stop at the first discrepancy. The host owns
the interpretation of its payload. The current record does not enumerate
rejected alternatives or prove which physical controls the host actually sent.
An absent event is unknown. A truncated recording is incomplete.

Studio already provides an Inspection panel, a route view, smoothing details
and on-demand link inspection. Its candidate sampler evaluates the model on
a time interval. It describes a prediction. Display the measured effect and
the reason for a refusal separately, and identify the first divergent event
using the existing replay cursor. The absence of a comparable measurement
must remain visible.

## Evidence required before use

The optional estimator below is qualified on synthetic inputs. The Studio
segment view and real host calibration remain open.
Keep estimates separate from hard movement and safety constraints. Report
sample coverage, observed ranges and error on held-out runs. Do not assign
a probability of success based on correlated ticks. Keep passive collection
off by default. Any active test requires explicit host authorization.

Measurement references include the [WPILib identification routine](https://docs.wpilib.org/en/latest/docs/software/advanced-controls/system-identification/creating-routine.html),
[NIST guidance on non-random data](https://www.itl.nist.gov/div898/handbook/eda/section2/eda251.htm)
and [MathWorks guidance on input delay estimation](https://www.mathworks.com/help/ident/ug/preliminary-step-estimating-model-orders-and-input-delays.html).

## Native calibration

[Usage and formulas](../cpp/navigation/calibration.md). A separate diagnostic
observes only already confirmed advances. It cannot command motion. An
experiment fixes the body, world, model and host setup. One execution fits
running means. Another checks the frozen estimates inside the observed
ranges. Confidence is a coverage and error classification. No independence
or probability follows from counting ticks.

Running means use constant space and avoid retaining trajectories. The
observed minimum and maximum preserve the spread, and the maximum held-out
error catches an outlier hidden by the mean. This choice is sensitive to
noise and small datasets. Set resolution floors and tolerances up front.
See [SAS on one-pass updates](https://blogs.sas.com/content/iml/2026/04/06/welford-mean-var.html),
[NIST on dispersion](https://www.itl.nist.gov/div898/handbook/eda/section3/eda356.htm)
and [scikit-learn on held-out evaluation](https://scikit-learn.org/stable/modules/cross_validation.html)
and [absolute error](https://scikit-learn.org/stable/modules/generated/sklearn.metrics.mean_absolute_error.html).

Windows x64 Release and Linux x64 Debug each passed eleven categories.
Five isolate the estimates, validation, provenance, clocks and limits.
The remaining six cover aggregate and detailed journeys, disabled recording,
parity, round-trip replay and uncertain receipts. The known half-second
braking experiment at a translated origin recovered gain 0.75, speed loss
1.5 units per squared second, lateral speed 0.25 and application delay
0.0625 seconds on three axes. The fit used starting speeds 3, 4 and 5,
with gains 0.625, 0.75 and 0.875. Another execution along a different axis
at speed 3.5 and gain 0.8125 produced absolute gain error 0.0625.
One 0.5 error rejected the fit. A speed of 9 blocked validation as outside
coverage. Uncertain receipts, revision changes, duplicates, incompatible
times, nonfinite positions and missing observations left accepted counts
unchanged. Exact pair capacity and zero credits were tested separately.

### Native cost

Windows Release, eleven alternating groups of four processes, ten warmup
and 100 measured trips per process. All 4,400 measured trips reached the
observed destination and released the body. Median / nearest-rank p95 in
microseconds. The first movement time here is the first changed position
in a receipt. The last column includes logical settlement.

| Mode | First command | First motion | Completion |
|---|---:|---:|---:|
| Prior executable | 19.5 / 29.3 | 21.8 / 31.8 | 41.0 / 55.2 |
| Disabled | 20.4 / 30.1 | 22.6 / 33.4 | 41.6 / 55.5 |
| Aggregates | 20.5 / 26.2 | 23.0 / 29.1 | 45.5 / 55.0 |
| Detail | 20.1 / 27.2 | 22.7 / 31.2 | 45.8 / 58.4 |

Each trip retained 319 ordinary credits, 53 tracked allocations, a peak of
6,513 tracked bytes and zero trace bytes. The fixed diagnostic lives on the
stack outside that allocator. Each enabled run observed 16 advances and
sampled 32 reference endpoints on a separate grant. The timed fixture
checks readings as well. Constant speed qualified only lateral drift.
Paired median completion cost versus the prior executable was +1.8%, +11.1%
and +11.7% respectively. The Windows C runtime clock lacks the resolution
to separate CPU cost at this scale. Treat small differences as noise.

Linux Debug, perf at 399 Hz with frame pointers, 2,200 identical journeys
per mode. [Before](autonomy-calibration-before.svg) recorded 381 process
samples. [Aggregates](autonomy-calibration-aggregate.svg) recorded 393 and
[detail](autonomy-calibration-detail.svg) 391. Within journey stacks the
observer accounted for 2.3% inclusive / 0.5% self and 3.3% / 0.3%.
These small samples locate work and cannot resolve sub-percent differences.

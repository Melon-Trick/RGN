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

These findings describe existing contracts only. The optional estimator and
the per-segment decision view still require implementation and qualification.
Keep estimates separate from hard movement and safety constraints. Report
sample coverage, observed ranges and error on held-out runs. Do not assign
a probability of success based on correlated ticks. Keep passive collection
off by default. Any active test requires explicit host authorization.

Measurement references include the [WPILib identification routine](https://docs.wpilib.org/en/latest/docs/software/advanced-controls/system-identification/creating-routine.html),
[NIST guidance on non-random data](https://www.itl.nist.gov/div898/handbook/eda/section2/eda251.htm)
and [MathWorks guidance on input delay estimation](https://www.mathworks.com/help/ident/ug/preliminary-step-estimating-model-orders-and-input-delays.html).

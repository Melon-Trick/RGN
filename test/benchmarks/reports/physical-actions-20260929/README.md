# PLAN-001 physical actions, interruption and individual traffic

Diagnostics against the coherent shared Windows ARM64 archive, with staged changed units linked separately. Common development validation remains authoritative; C/Java transport suites must run after ABI integration.

- `before-composite-traffic.log`: former blanket unsupported result for physical action plans.
- `individual-forecast.log`: public native comparator scores15/10seconds; shared scoring, per-edge provenance, work quota, same goal, true resting terminal, monotonic time and cancellation during scoring tested.
- `studio-traffic.log`: ladder-loading-dock and parkour-islands, both directions, full-body action executors and individual traffic forecasts. High hysteresis deliberately retains the route; each run proves at least one successful comparison and real arrival. Linear speed/acceleration/jerk checked without tolerance on every continuous model step. The host action executor and parking capture remain explicit external capabilities.
- `catalog-interruption.log`: standard interruption/failure/rest recovery scenarios plus native `navigateReservationCatalog` and `replanReservationCatalog` with the same full-body callback. The two `catalog=1` runs execute to their real goal after interruption, in both directions.

Regression sources: driven_motion_tests.cpp, engine_driven_interruption_tests.cpp, engine_composite_traffic_tests.cpp, traffic_arbitration_tests.cpp, driven_motion_api_tests.cpp, editor composed_dynamics_tests.cpp, JavaEngineDrivenTest and JavaCompositeTrafficTest. The latter now covers public forecast comparison, retained policy ownership, shared memory admission and cancellation in addition to the full composite replay.

The public comparator accepts host-certified futures, validates their timeline, work and terminal hold, and never creates reservations. Terrain/action capabilities and current source generations remain the caller's responsibility. Studio retains each candidate's immutable action trajectories and exchanges the session only after the shared comparison and current-scene checks.

## Physical completion acknowledgement

The isolated pre-fix replay exposed eight acknowledgement ticks (two consecutive
actions, both directions, GroundVehicle and SixDof) with unchanged position,
velocity 1 m/s and zero model evaluations while consuming 0.03125 seconds. Exact
forecast/replay alone had concealed the duplicated stationary tick.

The same scenarios now consume the fresh landing observation and resume the real
model within that tick, without recalling the action predictor. Measured
displacement is 0.0341797 m at 1.09375 m/s. The actual model sweep is reserved and
scored using the destination segment provenance. A physical interruption retains
its held-state acknowledgement. Studio no longer overwrites this resumed physical
step with its separate kinematic landing reset. The explicit inelastic action
executor remains an independent limitation.

The eight Studio replays still pass strict actual speed/acceleration/jerk checks;
parkour takes 19.3333 / 18.5333 seconds. These isolated archive-linked probes are
not a replacement for the upcoming common development.py and Java checkpoint.
See ack-before.log, ack-after.log and ack-studio.log.

## Restart from an externally held brake

Java nativeTest exposed a second failure after interruption: its callback released
throttle and retained full brake, while the original C++ fixture retained throttle.
A C++ replay with the Java actuator state reproduced noPath on replanning. The
coordinate fitter rejected neutral controls at exactly equal cost and remained
trapped behind the brake when probing throttle independently.

For constrained model execution only, admissible equal-cost candidates now prefer
smaller squared actuator effort. No velocity or force is synthesized and no
feasibility bound changes; the standalone fitter retains its original selection.
The ten interruption/recovery cases pass with zero throttle and full brake. Eight
Studio cases also pass strict actual bounds (parkour 19.3167 / 18.5 seconds).
These are isolated diagnostics; Java FFM validation awaits the rebuilt library.
See brake-tie-before.log, brake-tie-after.log and brake-tie-studio.log.

## Measured visual evidence

The two PNGs were inspected after rendering. They show all eight native replays
with shared spatial and temporal scales: blue continuous model steps, orange
action/transition steps, and stars at arrivals. Orange action speeds follow the
selected guided/ballistic action envelope; the dashed 3 m/s bound applies to the
continuous model. The displayed acceleration and jerk maxima likewise refer to
continuous steps, not impulsive guided-action contacts. No general rigid-body
contact or energy-continuity claim is made.

`replays/` retains the compressed native run reports, scene configuration and
measured traces. Python only renders these values. Reproduce with:

```text
python tools/visualization/render_composed_physics.py test/benchmarks/reports/physical-actions-20260929/replays test/benchmarks/reports/physical-actions-20260929 --configuration "Diagnostic natif isolé · modèle et callbacks identiques en prévision et exécution"
```

The existing `editor-composed-dynamics` test now writes these reports/traces to
its configured output directory for subsequent common checkpoints.

# Recast terminal arrival diagnostic — 2026-09-29

## Latest combined diagnostic

The final isolated run restores all **22 historical arrivals**, keeping the six unavailable routes and four old incomplete trips. The original 1800-step/30-second limit is unchanged. `zero-reports.log` is the complete 32-case result. It combines terminal prediction, the position/physical-velocity separation, fresh reciprocal avoidance, conditional visibility anticipation, nominal physical budget before geometric rounding repair, and a certified two-step exact stop. This is still an isolated diagnostic pending the common development.py checkpoint.

`zero-movement.log` passes the movement-controller contracts including translated coordinates and the new actual Recast multiaxis residual. `before-zero-movement.log` retains its failure with the previous exact-zero condition. The new case also rejects an immediate zero whose following acceleration release would violate jerk.

Latest pair1 arrival: tick 1797 (29.9667 s), physical velocity/acceleration exactly zero, final jerk 28.75525 <= 64 m/s³. `zero-pair1.csv` retains its samples. Two gzipped native reports retain the restored pair1 and pair3 forward scenes.

## Prior stages, retained failures


Isolated probes use the configured native/editor/Jolt archives and freshly compiled selected translation units. They are diagnostics, not the common development.py validation.

- Baseline Recast pair 1 direction 0, at 30 s: distance inside the 0.25 m arrival tolerance but speed 0.2431965 m/s, acceleration 4.507455 m/s². Preferred velocity equals applied velocity throughout the final 60 steps: avoidance is not responsible.
- Geometric arrival starts braking only at tick 1792. A bounded speculative terminal braking tail starts earlier, only after the exact shared controller proves an endpoint stop satisfying both ordered arc progress and endpoint tolerance. It reuses ControllerStepTransaction, the original kinematics, rounded position validation and terrain sweep.
- Support anticipation has priority and excludes the terminal rollout. Thus each update uses at most maximumPredictionSteps; there is no recursion into update(), route copy or new public configuration.
- Runner used to demand old acceleration zero, despite a certified command releasing that acceleration within jerk. It now retains old velocity zero, commanded velocity/acceleration zero, and actual model contracts. No motion is erased.
- After: pair 1 direction 0 arrives at tick 1799 (the last original 30 s step), actual velocity/acceleration exactly zero; final jerk is 58.08436 m/s³ <= 64. Position is unchanged during the final acceleration release.
- The existing report test now checks position preservation, old/final velocity, final acceleration, and jerk on every pure kinematic arrival.

## Corpus results and remaining limitation

The same 32 external cases (two directions and edited worlds) yield 18 arrivals before and 20 after. Only pair 1 direction 0 in both edit phases changes from incomplete to succeeded. At this intermediate stage the historical requirement remains 22; it is not relaxed and the corpus still fails. The later combined run above restores it. Conditional CBS visibility cap adds no further arrival in a combined diagnostic.

Pair 2 direction 0 stays incomplete at 30 s. Pair 3 direction 0 refuses at tick 194 with speed near 3 m/s and acceleration still increasing speed; pair 3 reverse stays incomplete. The shared position quantization/continuation work may address these separately. Neither the terminal fix nor these diagnostics establish a full corpus pass.

Files: before.csv, stopping-runner.csv, baseline-reports.log, reports.log, pair3.csv. Staged compiler scripts retain commands; all shared build outputs are untouched.

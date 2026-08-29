# Closed-loop navigation laboratory

This runner validates a complete control loop rather than replaying a prepared
path:

1. generate a seeded heightfield and feed the same samples to navigation and physics;
2. build a BeyondTheStars volume and install both a moving oriented-box
   occluder and its conservative motion envelope;
3. compare the primary query with deterministic replay and an A* oracle;
4. convert the route to a continuous trajectory when validation permits it;
5. apply BeyondTheStars movement commands as forces to a dynamic Jolt capsule;
6. update and replan around the independently simulated kinematic obstacle;
7. fail on divergence, non-finite physics, obstacle contact, timeout or missed goal.

## Run headless

```sh
cmake --preset lab
cmake --build --preset lab
ctest --preset lab
```

The smoke scenario writes `summary.json`, `events.ndjson`, `frames.ndjson`, the
exact `scenario.json` and `telemetry.mcap` below
`build/lab/test/lab/artifacts/smoke`.
`summary.json` is the stable CI contract and the process returns non-zero when
any mandatory check fails.

## Inspect live

```sh
./build/lab/test/lab/beyond-the-stars.lab \
  --scenario test/lab/scenarios/procedural_hills.json \
  --output test/artifacts/live \
  --live
```

Connect Foxglove to `ws://127.0.0.1:8765`, or open the resulting MCAP after the
run. Live mode is paced at the scenario timestep; headless mode runs as fast as
the host permits while retaining simulation timestamps.

## Add a scenario

Copy `procedural_hills.json`, keep it valid against `scenario.schema.json`, and
change only data. The seed controls terrain generation, while all budgets and
failure thresholds are explicit in the scenario. New regression scenarios
should be registered as separate CTest cases rather than hidden inside the
runner.

`gravity_factor` is explicit. The bundled volumetric scenario uses `0` because
a 3D planner may climb over terrain and obstacles. A terrestrial scenario must
use the ground provider and a non-zero gravity factor instead of silently
constraining a volumetric route after planning.

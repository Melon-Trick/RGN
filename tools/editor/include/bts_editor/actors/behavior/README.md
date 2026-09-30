# Actor programs

`Behavior` is the value contract for a program. `behaviorTargets` validates its
inputs and selects a generator from an immutable table. Each implementation under
`src/actors/behavior` produces destinations synchronously without retaining inputs.

The runner owns progress, pauses, cycles and movement execution. Generators never
import it or a scene. `waypoint_targets.h` shares waypoint ordering between the
relevant strategies; the registry does not duplicate their calculations.

To add a mode, extend `BehaviorKind` before `count`, implement its generator,
register it and update names, persistence, controls and contract tests. The table
requires one registration per identity. The existing behavior test links only
`bts_editor_actors`, so an accidental dependency on scene/simulation fails to link.

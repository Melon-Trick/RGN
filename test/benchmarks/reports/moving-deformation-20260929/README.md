# PLAN-001 — physical formation deformation

Integrated into the main build from base `4521036a`, Windows ARM64 Release,
LLVM MinGW. This is execution through the shared Studio model, including Jolt
body checks, not a Python simulation. Public C++/C/Java configuration and ABI
1.119 are unchanged; native preparation supplies the new behavior to all consumers.

## Correction and scope

Direct interpolation between grid/column slots could intersect members or reject
an otherwise usable passage. The shared deformation contract now tries bounded
direct, axis-batch and longitudinal-lane proposals. It certifies separation,
terrain and endpoints centrally, then certifies every actual timed physical step.
Initial/final assembly uses the same oracle. Local retiming keeps acceleration and
jerk within each member's limits. Failed optional restoration preserves the
certified contracted arrival; cancellation, stale terrain and budget failures
reject the whole unpublished program.

The earlier one-column footprint approximation is replaced by the envelope of
generated endpoint layouts. Its old helper is removed; the footprint regression
now checks the actual envelope against every generated slot in extreme finite
directions. Candidate dispatch, candidate algorithms, certification, parameter
calculation, geometry and timing are separate units with explicit contracts.

## Retained validation

- Final development run: **32/32 native/Studio tests and Java**, 60.96 s total,
  including 5.00 s build and 43.01 s native tests. It includes existing reservation,
  action/model, moving-formation and C API contracts, not only the new tests.
- Minimal build: **10/10**, 4.54 s after the incremental build. An earlier run
  rejected two incorrect test names in the temporary policy; retained unchanged.
- **26/26 clang-tidy units** under repository warnings-as-errors; missing direct
  includes and internal linkage findings corrected. An intermediate compile
  caught Work definitions removed by include-cleaner; retained with its correction.
- Six development-runner Python tests pass. The sandboxed first invocation could
  not create/use its temporary fixtures; the ordinary-permission rerun passes.
- Eight edited Recast Dungeon replays: 8/16 members, Ground/Volume, both directions.
  Real opening **1.60 m**, unchanged bodies, Volume voxel **0.15 m**. Every run
  arrives and physically restores four columns. The Volume **0.30 m** capture
  still explicitly refuses terrain with no partial program.
- Previous external cases remain in the five Studio suites: original/edited
  geometry, compatible large groups and reserved moving third-party crossings.
- The new narrow-passage test linked against the earlier native archive fails
  at preparation. Its log, source/archive hashes and native failure report are
  retained in `before/`; it is distinct from the integrated successful run.
- Four historical adjacent benchmark comparisons pass: `path-following`,
  `trajectory`, `trajectory-retarget`, `navigation-engine`, eight alternations
  with reference controls and unchanged policies/functional metrics. Reference
  `209a4af3a514762160d77ccf999a72b601411df9`. They do not directly benchmark this
  new deformation algorithm and do not close the separate avoidance regression.

`evidence.tar.xz` retains reports/logs and native CSV/scene data. `manifest.json`
records hashes; redundant scene triangles are replaced by a hash of the existing
Recast fixture. `metrics.json` contains applied speed/acceleration/jerk, separation,
checks, forecast steps and retained memory. Memory is the retained ledger, not RSS.

## Reproduce and inspect

```text
python tools/test/development.py --scope coordination
cmake --build build/Windows/native-dev --target beyond-the-stars.editor-moving-deformation-corpus-tests
ctest --test-dir build/Windows/native-dev -R editor-moving-deformation-corpus --output-on-failure
python tools/visualization/render_moving_deformation.py test/benchmarks/reports/moving-deformation-20260929/evidence.tar.xz build/moving-deformation-images
```

All four PNGs were inspected. Equal spatial/time scales show the actual
reorganization slowdowns. Arrival ranges from 19.75 to 39.07 simulated seconds,
up to 336,933 checks, 3,498 forecast steps and 2.37 MiB retained. These are not
optimal-time claims. This matrix covers one edited external room, up to 16
members; mixed physical models/actions, larger crowds and simultaneous deformation
with third-party interference are not proved by this lot.

[8 Ground](8-ground.png) · [8 Volume](8-volume.png) ·
[16 Ground](16-ground.png) · [16 Volume](16-volume.png)

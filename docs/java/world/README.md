# World, bodies and movement

## Define your host conventions

Use consistent units for positions, velocities, acceleration, time and gravity. Define the body's reference point and each source's frame. `State` records position, velocity, optional support and opaque host state. States at the same position can have different legal moves.

A `Revision` pairs identity with revision. Publish a new revision when inputs to planning or validation change. Keep snapshots coherent throughout a call. A rebuilt mesh can assign different IDs to the same locations. Open a new canonical source when you cannot map its states reliably.

## Query independent trajectory bounds

When your validator already needs several time windows, allocate a `TrajectoryBounds` buffer per callback owner and reuse it between validations. The capacity is a hard limit. Times are phase-local seconds. For a validator that checks two scheduled windows, the setup and callback body look like this.

```java
// Field on a thread-confined validator
private final TrajectoryBounds windows = new TrajectoryBounds(2);

// Inside the callback, while the trajectory is borrowed
double end = trajectory.duration();
var report = windows.clear().add(0, end / 2).add(end / 2, end).query(trajectory);
if (report.status() == Status.READY) {
    Bounds first = windows.get(0);
    Bounds second = windows.get(1);
    // Check both windows against the body's extent, pose and contact requirements.
}
```

Propagate failures through the validator. On failure, `report.completed()` counts the successful prefix and identifies the first unsuccessful index when one exists. Reads outside the prefix throw. Each edit or new query invalidates previous buffer results. A copied `Bounds` stays valid. Do not retain the borrowed trajectory, reenter the buffer during a query or share the buffer across threads.

The buffer stores eight doubles per interval. A query uses one JNI entry and bounded native scratch. RGN still charges each interval in order. A trajectory outside the native binding returns `UNSUPPORTED`. Keep using `trajectory.bounds(begin, end)` when the next check depends on the current result. The host remains responsible for collision and actuation checks.

## Choose a spatial representation

| Source | Inputs | Example |
| --- | --- | --- |
| Ground | Oriented triangles, local bounds, up axis, body dimensions and sampling policy | Sloped floors, bridges and stacked levels |
| Imported Ground | Local double vertices, polygons and adjacency | A navmesh built by the host |
| Sparse Volume | Bounded region, box classifier, refinement depth and variants | Free-space motion through a warehouse |
| Declared source | Canonical states, directed transitions, movement models and legal durations | Lifts, portals and authored jumps |
| Mixed | Ground, Volume, placements, ports and transfers | Take off from a floor, fly and land on a roof |

### Ground

Use `GroundRequest.Mesh` or an existing `GroundMesh` with the Ground source supported by `NavigationContext`. Give triangles a consistent normal toward the walkable surface and choose one of six cardinal up axes. Mesh coordinates are local to the supplied origin. Cell size and height control discretization. Radius, height, maximum climb, slope, contours and region settings determine what the build considers traversable. Check narrow openings against the actual collision body.

`GroundHost.sample` maps a point and polygon to a canonical state. Return `READY` with a state, `ABSENT` for a point with none, or an explicit refusal. Keep stable support IDs and actual elevations for overlapping floors. A change of floor needs a physically usable transition.

### Volume and mixed worlds

`VolumeProvider` and `VolumeGeometry` provide reusable geometry. Supply a conservative classifier and handle body validation in `VolumeHost`. Homogeneous cells can remain coarse. Mixed cells refine under limits for depth, bytes, work and cells. Variants let an agent consider different velocities or host states at the same leaf. A free leaf still requires whole-body collision checks.

For Ground–Volume transfers, declare both canonical endpoints, the movement and its allowed duration. Express endpoints in their domain's frame and read the published phases in the common frame. Protect transfer boundaries when smoothing. Follow the [mixed planning walkthrough](../navigation/README.md#plan-across-ground-and-volume).

- **2D.** Declare the movement plane and constrain the physical and control axes.
- **2.5D.** Keep elevation and support in Ground states, even when a calculation projects onto a horizontal plane.
- **3D.** Use Volume for free-space motion. Provide orientation and pose observations for shape-dependent validation.

## Declare movements

| Mechanism | Use |
| --- | --- |
| `CubicMovement` and `MovementDescription` | Predict a generic cubic motion between endpoint states under speed, acceleration, duration and contact limits. |
| `SampledMovement` and `SampledMovementStep` | Use known trajectory samples with valid times and conservative bounds between samples. |
| `HostMovementModel` and `MovementModel` | Predict, sample and bound motion in your simulator. |
| `MovementCatalogue` and profile movement entries | Share versioned descriptions. Let each profile select the keys it can use and their generation parameters. |

For a dash, choose the permitted initial states, available durations and resulting velocities. Supply an envelope and contact policy. Give it a cost relative to other legal moves. Keep ability selection, generation distance, dynamic feasibility and cost separate. For example, a heavy profile can select surface travel and a lift, while a lighter profile adds a short jump from the same catalogue.

## Select motion and contact policies

| Setting | Meaning |
| --- | --- |
| `MovementMetric.SPATIAL` | Measure in space, for example the displacement of an aerial body. |
| `MovementMetric.GRAVITY_PLANE` | Use the plane perpendicular to gravity for the selected metric. Keep the actual height in the state. |
| `Contact.CONTINUOUS_SUPPORT` | Require support throughout a movement. |
| `Contact.ENDPOINT_SUPPORT` | Check support at endpoints according to the policy. |
| `Contact.TAKEOFF_AND_LANDING` | Validate departure from support, the intervening phase and touchdown. |
| `EndpointSupport.ANY`, `REQUIRED`, `FORBIDDEN` | Specify whether endpoint support is unrestricted, mandatory or prohibited. |

## Validate the actual body

`MovementValidator.validate` receives the reference sweep and phase. A collision-free centerline is useful only after checking the actual body and contact geometry. Expand the reference envelope for the body. Account for orientation and intermediate poses. If a conservative bound overlaps an obstacle, refine it under the granted quota or refuse. Check continuous support between endpoints when the movement requires it.

Callbacks should honor work and scratch quotas, report unavailable geometry explicitly and avoid reentering the active owner. Do not retain a borrowed sink or callback context. Use the snapshot for planning and the current world for admission. When a door closes or a body changes, publish the proper revision and follow [repair and restart](../navigation/README.md#repair-or-restart).

The [getting-started example](../getting-started/README.md) shows a minimal host. The [execution guide](../control/README.md#observed-execution) covers how to apply a proposed phase.

## Derive reach from the selected movement

Supply durations and choose how the native catalogue should filter proposals. This example uses a declared `MovementDescription` and an existing profile builder. The host chooses the model revision, catalogue revision, quotas and permitted durations.

```java
var generation = MovementCatalogue.Generation.automatic(List.of(0.75, 1.0));
var step = new MovementCatalogue.Entry("step",
    new MovementCatalogue.Declared(modelRevision, description), generation);
var built = MovementCatalogue.create(catalogueRevision, List.of(step), catalogueLimits);
if (built.catalogue().isEmpty()) {
    reportFailure(built.report());
    return;
}
try (var catalogue = built.catalogue().orElseThrow();
     var selected = catalogue.select(selectionLimits, "step")) {
    var entry = catalogue.find("step", inspectionLimits).entry().orElseThrow();
    showReach(entry.generation().reach(), entry.generation().maximumDistance());
    builder.movements(selected);
    // Resolve the profile while the selection and catalogue are open.
    useResolvedProfile(builder);
}
```

The reporting and profile consumption helpers belong to the application. Check the inspected entry or its read status before relying on the distance. Use the resolved value from inspection. The automatic input carries a placeholder until the native resolver has the movement definition.

- `FROM_MODEL` derives a spatial radius from the declared range. A 2.09-unit move remains a candidate when the range is 2.3. Physical preparation still checks velocity, contact and clearance.
- `EXPLICIT_DISTANCE` preserves a deliberate discovery cap. For example, `new MovementCatalogue.Generation(2.0, durations)` omits that same candidate before validation. Use explicit distances for hosted models.
- `MovementRequest.Generation.automatic(durations)` requests the same policy for a patch. An authorized request can only narrow the profile's resolved radius and duration multiset.

A gravity-plane range does not constrain height. The native resolver uses the largest finite distance to avoid losing viable neighbors to a 3D radius. Bound the region and grant enough work for a denser candidate set. This policy operates on the states and variants supplied to the provider. It does not generate poses or grant permission to move. Keep the matching Java and native artifacts together.

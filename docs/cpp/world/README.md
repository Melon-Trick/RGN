# World, bodies and movement

## Define your host conventions

Use consistent units for positions, velocities, acceleration, time and gravity. Define the body's reference point and each source's frame. `Vec3`, `Aabb` and `Triangle` describe geometry. `MovementState` carries position, velocity, optional support and opaque host state. States at the same position can have different legal moves.

A `SourceRevision` pairs identity with revision. Publish a new revision when inputs to planning or validation change. Keep snapshots coherent throughout a call. A rebuilt mesh can assign different IDs to the same locations. Open a new canonical source when you cannot map its states reliably.

## Query independent trajectory bounds

Inside a host validation callback, include `<rgn/movement/trajectory_bounds.h>` to query several known time intervals on the borrowed trajectory. Use seconds relative to the phase. For example, a host checking two scheduled collision windows can request both boxes together.

```cpp
const auto mid = trajectory.duration() / 2;
std::array<rgn::TrajectoryInterval, 2> windows{{{0, mid}, {mid, trajectory.duration()}}};
auto report = rgn::queryTrajectoryBounds(trajectory, windows);
if (report.status == rgn::MovementStatus::ready) {
    // Both reference point boxes are available for the host's body checks.
    const auto& first = *windows[0].bounds;
    const auto& second = *windows[1].bounds;
}
```

Only the first `report.completed` entries belong to this call. On failure propagate the status and ignore the remaining entries, which may contain older results. Each attempted interval uses the same work budget as a scalar query. The batch borrows the array for the call and takes constant extra space. The caller still checks body extent, orientation, contacts and control. For adaptive subdivision, call `trajectory.bounds(begin, end)` directly and request children only when necessary.

## Choose a spatial representation

| Source | Inputs | Example |
| --- | --- | --- |
| Ground | Oriented triangles, local bounds, up axis, body dimensions and sampling policy | Sloped floors, bridges and stacked levels |
| Imported Ground | Local double vertices, polygons and adjacency | A navmesh built by the host |
| Sparse Volume | Bounded region, box classifier, refinement depth and variants | Free-space motion through a warehouse |
| Declared source | Canonical states, directed transitions, movement models and legal durations | Lifts, portals and authored jumps |
| Mixed | Ground, Volume, placements, ports and transfers | Take off from a floor, fly and land on a roof |

### Ground

Use `RecastGroundBuilder::build` with `GroundFrame` and `GroundSettings`. For an existing topology, use `importGroundMesh`. Give triangles a consistent normal toward the walkable surface and choose one of six cardinal up axes. Mesh coordinates are local to the supplied origin. Cell size and height control discretization. Radius, height, maximum climb, slope, contours and region settings determine what the build considers traversable. Check narrow openings against the actual collision body.

`GroundStateSampler` maps a candidate to a canonical state. Respect the projection distance and report the correct support. `GroundSearchSpace` can explore polygons alone. Use `NavigationBuilder::ground` for a physical body. Keep stable support IDs and actual elevations for overlapping floors. A change of floor needs a physically usable transition.

### Volume and mixed worlds

`SparseVolumeBuilder` classifies the declared bounds through `VolumeGeometry`. Use `VolumeSearchSpace` for geometric queries and `NavigationBuilder::volume` for movement planning. Homogeneous cells can remain coarse. Mixed cells refine under limits for depth, bytes, work and cells. Variants let an agent consider different velocities or host states at the same leaf. A free leaf still requires whole-body collision checks.

For Ground–Volume transfers, declare both canonical endpoints, the movement and its allowed duration. Express endpoints in their domain's frame and read the published phases in the common frame. Protect transfer boundaries when smoothing. Follow the [mixed planning walkthrough](../navigation/README.md#plan-across-ground-and-volume).

- **2D.** Declare the movement plane and constrain the physical and control axes.
- **2.5D.** Keep elevation and support in Ground states, even when a calculation projects onto a horizontal plane.
- **3D.** Use Volume for free-space motion. Provide orientation and pose observations for shape-dependent validation.

## Declare movements

| Mechanism | Use |
| --- | --- |
| `MovementBuilder` and `MovementDescription` | Predict a generic cubic motion between endpoint states under speed, acceleration, duration and contact limits. |
| Sampled movements and declared sources | Use known trajectory samples with valid times and conservative bounds between samples. |
| A custom `MovementModel` | Predict, sample and bound motion in your simulator. |
| `MovementCatalogueBuilder` | Share versioned descriptions. Let each profile select the keys it can use and their generation parameters. |

For a dash, choose the permitted initial states, available durations and resulting velocities. Supply an envelope and contact policy. Give it a cost relative to other legal moves. Keep ability selection, generation distance, dynamic feasibility and cost separate. For example, a heavy profile can select surface travel and a lift, while a lighter profile adds a short jump from the same catalogue.

## Select motion and contact policies

| Setting | Meaning |
| --- | --- |
| `MovementMetric::spatial` | Measure in space, for example the displacement of an aerial body. |
| `MovementMetric::gravityPlane` | Use the plane perpendicular to gravity for the selected metric. Keep the actual height in the state. |
| `MovementContact::continuousSupport` | Require support throughout a movement. |
| `MovementContact::endpointSupport` | Check support at endpoints according to the policy. |
| `MovementContact::takeoffAndLanding` | Validate departure from support, the intervening phase and touchdown. |
| `EndpointSupport::any`, `required`, `forbidden` | Specify whether endpoint support is unrestricted, mandatory or prohibited. |

## Validate the actual body

`MovementWorld` supplies gravity and validation. `prepareMovement` predicts the phase and asks the host to certify the required coverage. Expand the reference envelope for the body. Account for orientation and intermediate poses. If a conservative bound overlaps an obstacle, refine it under the granted quota or refuse. Check continuous support between endpoints when the movement requires it.

Callbacks should honor work and scratch quotas, report unavailable geometry explicitly and avoid reentering the active owner. Do not retain a borrowed sink or callback context. Use the snapshot for planning and the current world for admission. When a door closes or a body changes, publish the proper revision and follow [repair and restart](../navigation/README.md#repair-or-restart).

The [getting-started example](../getting-started/README.md) shows a minimal host. The [execution guide](../control/README.md#observed-execution) covers how to apply a proposed phase.

## Derive reach from the selected movement

```cpp
const std::array durations{0.75, 1.0};
const std::array entries{
    rgn::MovementCatalogueInput{"step", modelRevision, description,
        rgn::MovementGeneration::automatic(durations)}
};
auto built = rgn::MovementCatalogueBuilder()
    .entries(entries)
    .build(catalogueRevision, catalogueLimits, work, memory);
```

With a spatial description, a declared maximum range of 2.3 keeps a 2.09-unit proposal eligible. A profile replacing the declaration gets the replacement's range. To deliberately shorten discovery, supply `rgn::MovementGeneration{2.0, durations}`. A request cannot widen that cap or add durations. Opaque models require an explicit distance. Inspect `entry->generation().reach` for the policy and `entry->choice().maximumDistance` for the resolved 3D filter.

With a gravity-plane description, vertical travel has no bound from the horizontal range alone. Automatic reach keeps all finite distances among the provider's possible neighbors. It may visit many candidates on dense Ground maps. Limit the sampled region and grant work explicitly. Duration, velocity, contact and full-body clearance still require physical validation. This option does not invent states, crossing ports or movement variants. Rebuild consumers of the native headers together when updating this API.

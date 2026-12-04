# World, bodies and movement

## Define your host conventions

Use consistent units for positions, velocities, acceleration, time and gravity. Define the body's reference point and each source's frame. `State` records position, velocity, optional support and opaque host state. States at the same position can have different legal moves.

A `Revision` pairs identity with revision. Publish a new revision when inputs to planning or validation change. Keep snapshots coherent throughout a call. A rebuilt mesh can assign different IDs to the same locations. Open a new canonical source when you cannot map its states reliably.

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

# Steering and smoothing modes

Select steering roles with the [control DSL](README.md). Provide bounded observations, speed, radii, weights, response time, prediction horizon and acceleration through the profile. A preference must still be physically admitted.

## Steering primitives

| C++ constant | Role | What it does |
| --- | --- | --- |
| `steeringAlgorithms::stop` | Linear | Prefer zero velocity within the acceleration bound. Use the execution protocol for a confirmed stop. |
| `steeringAlgorithms::seek` | Linear | Point toward a target within profile speed limits. Useful for an intermediate waypoint. |
| `steeringAlgorithms::arrive` | Linear | Slow inside the approach radius and settle in the arrival region. |
| `steeringAlgorithms::flee` | Linear | Move away from a point using the configured safety distance. |
| `steeringAlgorithms::matchVelocity` | Linear | Match the observed target velocity without steering to its position. |
| `steeringAlgorithms::pursue` | Linear | Pursue a predicted target position using a bounded horizon. |
| `steeringAlgorithms::evade` | Linear | Move away from a predicted target position with a fresh observation and bounded horizon. |
| `steeringAlgorithms::intercept` | Linear | Aim for a feasible interception point and time within the prediction model. |
| `steeringAlgorithms::leadTarget` | Linear | Aim ahead of the target. Accelerated prediction needs an estimate and explicit bounds. |
| `steeringAlgorithms::rendezvous` | Linear | Reduce both position and velocity error to join a moving reference. |
| `steeringAlgorithms::spring` | Linear | Use a restoring and damping preference. Tune its response to the time step and saturation. |
| `steeringAlgorithms::elasticFollow` | Radial | Apply damped radial correction. Combine with a tangential mode when needed. |
| `steeringAlgorithms::maintainRange` | Radial | Correct toward a preferred distance from the target. |
| `steeringAlgorithms::maintainBand` | Radial | Correct outside the distance band. Inside it, the band correction is zero. |
| `steeringAlgorithms::strafe` | Tangential | Move tangentially around a target in the supplied plane. |
| `steeringAlgorithms::orbit` | Linear | Combine tangential progression with correction toward the desired radius. |
| `steeringAlgorithms::ellipticOrbit` | Linear | Follow an ellipse in an observed frame. Supply its axes and dimensions. |
| `steeringAlgorithms::maintainPlane` | Normal | Correct signed distance to a reference plane. |
| `steeringAlgorithms::moveDirection` | Drive | Request motion along a direction at a configured speed. |
| `steeringAlgorithms::moveVelocity` | Drive | Request a bounded explicit velocity vector. |
| `steeringAlgorithms::accelerate` | Drive | Prefer acceleration along a specified direction. |
| `steeringAlgorithms::matchAcceleration` | Drive | Follow a target acceleration vector within controller limits. |
| `steeringAlgorithms::brake` | Drive | Reduce observed speed under the target and braking limits. |
| `steeringAlgorithms::coast` | Passive drive | Express passive translation. A role requiring active correction rejects this choice. |
| `steeringAlgorithms::faceTarget` | Facing | Face a target with the required pose, frame or plane. |
| `steeringAlgorithms::faceVelocity` | Facing | Face the observed velocity. Provide an appropriate policy when velocity has no direction. |
| `steeringAlgorithms::lookAhead` | Facing | Look toward an anticipated guide or observation point, for example before a turn. |
| `steeringAlgorithms::matchAttitude` | Facing | Move toward an observed target attitude. |
| `steeringAlgorithms::alignOrientation` | Facing | Align with a target frame subject to orientation axes and angular limits. |
| `steeringAlgorithms::matchAngularVelocity` | Facing | Move toward a target angular velocity in the declared frame. |

For moving targets, keep predictions within their observation horizon. Use radial and tangential roles to control distance and lateral motion separately. A stopped body requires an actual execution receipt.

## Composition choices

| Choice | Use it when |
| --- | --- |
| Single primitive | You have one position, orientation or velocity preference. |
| Weighted blend | Several compatible terms contribute to the same role. |
| Recipe | Different roles need explicit coordination, such as translation and facing. |
| Guarded program | Several recipes apply in different circumstances. Define a fallback when a valid one exists. |
| Adaptive following | Guide look-ahead should respond to speed and curvature within profile limits. |
| Preference plus avoidance | Fresh neighbor data should constrain the preferred velocity before phase preparation. |

A guarded program can use support, distance and other observations supported by its guard builder. Keep unavailable data distinct from a false condition.

## Guided and collective services

| Service | API | Use |
| --- | --- | --- |
| Vector and destination fields | `steering_field.h` | Follow a field value in space or project it onto the surface. Check coverage and revision. |
| Surface, terrain and climbing | `surface_steering.h` | Follow a tangent plane, adapt to terrain clearance or use an authorized climb direction. |
| Corridor, lane and centering | `steering_section.h` | Use declared cross-sections and geometry to prefer a position within a guide. |
| Side and passing | `passing_side.h` | Keep a declared side or test a lateral passage on the current guide. |
| Queue | `queue.h` | Use an observed order or predecessor for approach and slowing. |
| Yield | `yield.h` | Approach a waiting area, give way, hold or resume after clearance and release. |
| Overtake and merge | `traffic_steering.h` | Shift, pass, return to lane, match flow or join an observed gap. |
| Formation | `formation.h` | Resolve a center, slot, assignment or free placement against the current frame and population. |
| Flock | `flock.h` | Combine separation, alignment and cohesion as preferences, then validate the realized movement. |
| Targets and exploration | `steering.h` | Resolve lead, intercept, offset, pose, trail, region, wander or sampled points for steering. |

For a crowd, use the field to point toward a destination, steering to choose an instantaneous preference and avoidance to constrain it. Validate the resulting motion and enforce any passage permit before applying its command.

## Smoothing modes

| Selection | Effect and limits |
| --- | --- |
| `smoothingAlgorithms::greedyShortcut` | Try shortcuts across multiple phases in a bounded window. The model must accept the proposed motion. |
| `smoothingAlgorithms::catmullRom` | Compute knots and tangents from local neighbors. Check margin and safety between knots. |
| `smoothingAlgorithms::gradientDescent` | Trade off regularity and fidelity under a maximum displacement, bounded step, stop threshold and iteration limit. |
| `smoothingAlgorithms::naturalCubic` | Build a physical-time spline with continuous acceleration and natural boundary conditions under a tolerance. Requires an attested cubic reference. |
| `smoothingAlgorithms::cubicBSpline` | Use the local support of a cubic B-spline. Smooth interior knots and validate the model's connections to fixed endpoints. |
| `smoothingAlgorithms::groundFunnel` | Reconstruct crossed portals on a planar Ground level and tighten the route within that corridor. Validate the realized segments. Ramps, level changes, ambiguous passages and mesh boundaries limit where the pass can apply. |
| `smoothingAlgorithms::adaptiveOptimal` | Compare candidate shortcuts and the remaining suffix by exact cost at the current cursor. Prefer fewer phases on ties, subject to quotas. |
| `smoothingAlgorithms::adaptiveComfort` | Use natural cubic smoothing when configured, otherwise use cubic B-spline. |
| `smoothingAlgorithms::adaptiveBalanced` | Try a shortcut for an aligned window. For a change of direction, use configured projected gradient smoothing or cubic B-spline. |
| Host key | Register a `SmoothingFunction` in `SmoothingRegistry`. The pass uses the bounded `SmoothingPass` operations. |

Passes run in order with the current sequence and protected boundaries. Smoothing after Funnel can change the straight segments it produced. Adaptive smoothing is opt-in. `.mode()` selects `optimal`, and the other choices are `comfortable` and `balanced`.

For a flat hall, compare phases and cost after Funnel. For a camera path through a volume, try natural cubic smoothing and check the whole-body sweep again. For a short grant, prefer small eligible windows and read the measured refusals.

[All 126 steering recipes and host intents](recipes.md) · [Control and execution](README.md).

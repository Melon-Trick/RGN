#pragma once

#include <rgn/motion/following/tracking_intent.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cstddef>

namespace rgn::motion_detail {
/// Immutable view of the owning user's tracking configuration, not new defaults.
/// Composition maps the selected smoothing policy to anticipateCurvature; this
/// geometric producer does not depend on controller, progress or fitting owners.
struct TrajectoryTrackingSettings {
    float waypointTolerance;
    float lookAheadDistance;
    float slowdownDistance;
    float arrivalTolerance;
    std::size_t maximumSteeringRefinements;
    bool anticipateCurvature;
};

struct TrajectoryTrackingDynamics {
    float maximumSpeed;
    float maximumAcceleration;
    float maximumDeceleration;
};

/// Synchronous curve producer sharing the discrete producer's TrackingIntent.
/// Preconditions: validated user settings/dynamics, finite observed position and
/// velocity, positive finite step. Curve and optional swept oracle are borrowed
/// for this call; the caller owns cursor in its existing tracking transaction.
/// Invalid curve/oracle/projection refuses without inventing a certificate or
/// authority. Cursor retains the existing partial-progress semantics on a late
/// refusal; the controller owns rollback. No publication, callbacks retained,
/// body integration, allocation or independent lifecycle. The extra approach
/// rule is neutral: the curve already supplies its own geometric speed limit.
class TrajectoryTrackingProducer final {
public:
    [[nodiscard]] static TrackingIntent follow(const NavigationTrajectory& trajectory,
                                               const TrajectoryConstraint* constraint,
                                               float& cursor,
                                               const TrajectoryTrackingDynamics& dynamics,
                                               const TrajectoryTrackingSettings& settings,
                                               bool finalDestination,
                                               Vec3 position,
                                               Vec3 currentVelocity,
                                               float deltaTime,
                                               bool anticipate);
};
} // namespace rgn::motion_detail

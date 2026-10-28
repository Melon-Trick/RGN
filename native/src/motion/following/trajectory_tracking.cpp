#include <rgn/motion/following/arrival_speed.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/motion/following/tracking_intent.h>
#include <rgn/motion/following/trajectory_projection.h>
#include <rgn/motion/following/trajectory_tracking.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::motion_detail {
namespace {
// Energy identity v_now^2 <= v_bend^2 + 2*D*gap, with v_bend^2=A/k.
// Positive curvature and nonnegative ordered arc gap are producer preconditions.
// This is a preference bound, not a jerk, collision or stopping certificate.
// O(1) time/stack, no allocation, callback or retained state. The existing curve
// sampling, physical certificates and reclamation keep their separate costs.
float curvatureApproachSpeed(float curvature,
                             float gap,
                             const TrajectoryTrackingDynamics& dynamics,
                             float maximumSpeed) {
    // The factor two is the energy identity above. Above half FLT_MAX its
    // float intermediate would overflow, and multiplying by a zero arc gap
    // would erase the cap through NaN. This is a representation boundary,
    // not a user limit. Preserve ordinary arithmetic exactly; widen only that
    // unsafe intermediate and apply the user's ceiling before narrowing.
    constexpr float largestSafelyDoubledFloat = std::numeric_limits<float>::max() / 2;
    if (dynamics.maximumDeceleration <= largestSafelyDoubledFloat)
        return std::min(maximumSpeed,
                        std::sqrt(dynamics.maximumAcceleration / curvature
                                  + 2 * dynamics.maximumDeceleration * gap));
    const double squared = double(dynamics.maximumAcceleration) / double(curvature)
                           + 2. * double(dynamics.maximumDeceleration) * double(gap);
    return static_cast<float>(std::min(double(maximumSpeed), std::sqrt(squared)));
}

// Same bounded scan as the controller previously owned. For A retained arc
// samples, each sample costs O(log A); the existing 17 reads cost O(log A)
// overall, with O(1) auxiliary/retained storage and no oracle/allocation. This
// is ownership extraction, not a performance improvement or new sampling budget.
float curvatureSpeedLimit(const NavigationTrajectory& trajectory,
                          float cursor,
                          float remainingDistance,
                          Vec3 currentVelocity,
                          const TrajectoryTrackingDynamics& dynamics,
                          const TrajectoryTrackingSettings& settings,
                          bool anticipate,
                          float maximumSpeed) {
    const float length = trajectory.length();
    if (settings.anticipateCurvature || remainingDistance <= settings.slowdownDistance
        || anticipate) {
        // Account for bends BEFORE the look-ahead target, with enough distance to brake.
        // A terminal look-ahead can already be on a straight final span while the body
        // is still crossing a bend. Finite-time arrival must not bypass that bend's cap.
        // The sampling budget is fixed; safety remains enforced by the retained swept oracle.
        const float horizon =
            std::min(length,
                     cursor + settings.lookAheadDistance
                         + currentVelocity.lengthSquared() / (2 * dynamics.maximumDeceleration));
        for (int i = 0; i <= 16; ++i) {
            const float along = std::lerp(cursor, horizon, static_cast<float>(i) / 16);
            const auto future = trajectory.sample(along);
            if (!future || future->curvature <= 1.e-6F)
                continue;
            maximumSpeed =
                curvatureApproachSpeed(future->curvature, along - cursor, dynamics, maximumSpeed);
        }
    }
    return maximumSpeed;
}

TrackingIntent followGeometry(const NavigationTrajectory& trajectory,
                              const TrajectoryConstraint* constraint,
                              float& cursor,
                              const TrajectoryTrackingDynamics& dynamics,
                              const TrajectoryTrackingSettings& settings,
                              bool finalDestination,
                              Vec3 position,
                              Vec3 currentVelocity,
                              float deltaTime,
                              bool anticipate) {
    TrackingIntent tracking;
    auto& result = tracking.motion;
    if (!trajectory.valid()
        || !steeringStartPermitted(constraint, position, trajectory.clearanceRadius()))
        return tracking;
    const float length = trajectory.length();
    // A successful retarget may shorten the arc below the old cursor. Keep the
    // projection interval ordered before converting its sample count to size_t.
    cursor = std::clamp(cursor, 0.0F, length);
    const float searchEnd = std::min(
        length, cursor + settings.lookAheadDistance * 2.0F + currentVelocity.length() * deltaTime);
    const float searchStep = std::max(0.025F, settings.lookAheadDistance / 24.0F);
    // Continuous geometric progress is independent of destination acceptance policy.
    // Sample-phase jumps otherwise disturb curvature anticipation and terminal braking.
    // Intermediate link endpoints still retain their waypoint approach contract below.
    const auto projected = projectObservedTrajectory(
        trajectory, position, cursor, searchEnd, searchStep, settings.waypointTolerance);
    if (!projected)
        return tracking;
    cursor = std::max(cursor, *projected);
    const auto endpoint = trajectory.sample(length);
    if (!endpoint)
        return tracking;
    const float endpointDistance = distance(position, endpoint->position);
    // Endpoint proximity is ambiguous on loops and returning spans. Consume the
    // ordered arc before accepting arrival; a nearby endpoint cannot skip its prefix.
    const float finalRadius = finalDestination ? settings.arrivalTolerance : 0.F;
    const float arrivalRadius = finalRadius > 0 ? finalRadius : settings.waypointTolerance;
    if (length - cursor <= arrivalRadius && endpointDistance <= arrivalRadius) {
        cursor = length;
        result.target = endpoint->position;
        result.facingDirection = endpoint->facing;
        result.hasFacingDirection = true;
        result.pathPointIndex = endpoint->segment;
        result.reachedPathEnd = true;
        result.valid = true;
        tracking.setTerminal(endpoint->position, finalDestination, true, true);
        return tracking;
    }

    const auto preview =
        trajectoryPreviewLimit(trajectory,
                               cursor,
                               std::min(length, cursor + settings.lookAheadDistance),
                               searchStep,
                               settings.waypointTolerance);
    if (!preview)
        return tracking;
    const auto target = visibleSteeringTarget(
        constraint,
        position,
        trajectory.clearanceRadius(),
        cursor,
        *preview,
        settings.maximumSteeringRefinements,
        [&](float distanceAlong) { return trajectory.sample(distanceAlong); });
    if (!target)
        return tracking;
    Vec3 direction = (target->position - position).normalized();
    if (direction.lengthSquared() < 0.5F)
        direction = target->tangent;
    // Exhausting the arc does not imply physical arrival (overshoot or a moved
    // endpoint). Keep braking tied to the distance still separating the agent.
    // Keep the distance to the actual endpoint. Braking toward the acceptance boundary
    // can asymptotically stop just outside it (and before the ordered curve cursor).
    // Once inside the final region, the ordinary bounded terminal braking takes over.
    result.remainingDistance = std::max(endpointDistance, length - cursor);
    const float slowdown = arrivalSpeedScale(result.remainingDistance, settings.slowdownDistance);
    float maximumSpeed = dynamics.maximumSpeed;
    // A predicted physical refusal makes a shortened visible chord a braking
    // target. Ordinary narrow corridors keep their existing cruise policy.
    if (anticipate && target->distance < std::min(length, cursor + settings.lookAheadDistance))
        maximumSpeed = std::min(maximumSpeed,
                                dynamics.maximumSpeed
                                    * arrivalSpeedScale(distance(position, target->position),
                                                        settings.slowdownDistance));
    // Apply future curvature at its ordered location, including the distance
    // available for deceleration. A preview bend is not the body's current bend.
    // The visible terminal chord still ends at rest, not at its endpoint curvature.
    if (target->position != endpoint->position && target->curvature > 1.0e-6F)
        maximumSpeed = curvatureApproachSpeed(
            target->curvature, target->distance - cursor, dynamics, maximumSpeed);
    maximumSpeed = curvatureSpeedLimit(trajectory,
                                       cursor,
                                       result.remainingDistance,
                                       currentVelocity,
                                       dynamics,
                                       settings,
                                       anticipate,
                                       maximumSpeed);
    const Vec3 requestedVelocity = direction * (maximumSpeed * slowdown);
    result.speedLimit = maximumSpeed;
    Vec3 velocityDelta = requestedVelocity - currentVelocity;
    const float maximumDelta = dynamics.maximumAcceleration * deltaTime;
    if (velocityDelta.lengthSquared() > maximumDelta * maximumDelta)
        velocityDelta = velocityDelta.normalized() * maximumDelta;
    result.velocity = currentVelocity + velocityDelta;
    result.direction =
        result.velocity.lengthSquared() > 1.0e-8F ? result.velocity.normalized() : direction;
    result.facingDirection = target->facing;
    result.hasFacingDirection = true;
    result.acceleration = velocityDelta / deltaTime;
    result.speed = result.velocity.length();
    result.target = target->position;
    result.pathPointIndex = target->segment;
    result.valid = result.velocity.finite() && result.facingDirection.finite();
    tracking.setTerminal(endpoint->position, finalDestination, true, target->distance == length);
    return tracking;
}

} // namespace

TrackingIntent TrajectoryTrackingProducer::follow(const NavigationTrajectory& trajectory,
                                                  const TrajectoryConstraint* constraint,
                                                  float& cursor,
                                                  const TrajectoryTrackingDynamics& dynamics,
                                                  const TrajectoryTrackingSettings& settings,
                                                  bool finalDestination,
                                                  Vec3 position,
                                                  Vec3 currentVelocity,
                                                  float deltaTime,
                                                  bool anticipate) {
    return followGeometry(trajectory,
                          constraint,
                          cursor,
                          dynamics,
                          settings,
                          finalDestination,
                          position,
                          currentVelocity,
                          deltaTime,
                          anticipate);
}
} // namespace rgn::motion_detail

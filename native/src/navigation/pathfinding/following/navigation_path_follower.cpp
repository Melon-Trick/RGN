#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/following/navigation_path_follower.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace beyond_the_stars {

bool NavigationPathFollowerSettings::valid() const noexcept {
    return std::isfinite(waypointTolerance) && waypointTolerance >= 0.0F
           && std::isfinite(lookAheadDistance) && lookAheadDistance >= waypointTolerance
           && std::isfinite(maximumSpeed) && maximumSpeed >= 0.0F
           && std::isfinite(maximumAcceleration) && maximumAcceleration > 0.0F
           && std::isfinite(slowdownDistance) && slowdownDistance > 0.0F;
}

NavigationPathFollower::NavigationPathFollower(NavigationPathFollowerSettings settings)
    : settings_(settings) {}

bool NavigationPathFollower::setPath(Path path) {
    if (!settings_.valid() || path.points.empty())
        return false;
    for (const PathPoint& point : path.points)
        if (!point.position.finite() || !point.direction.finite() || !point.facingDirection.finite()
            || !std::isfinite(point.clearance) || point.clearance < 0.0F
            || !std::isfinite(point.curvature) || point.curvature < 0.0F
            || !std::isfinite(point.recommendedSpeed) || point.recommendedSpeed < 0.0F)
            return false;
    path_ = std::move(path);
    cursor_ = 0;
    return true;
}

void NavigationPathFollower::clear() noexcept {
    path_ = {};
    cursor_ = 0;
}

float NavigationPathFollower::remainingDistance(Vec3 position) const noexcept {
    if (!hasPath() || cursor_ >= path_.points.size())
        return 0.0F;
    float remaining = distance(position, path_.points[cursor_].position);
    for (std::size_t index = cursor_ + 1; index < path_.points.size(); ++index)
        remaining += distance(path_.points[index - 1].position, path_.points[index].position);
    return remaining;
}

NavigationDesiredMotion
NavigationPathFollower::follow(Vec3 position, Vec3 currentVelocity, float deltaTime) {
    NavigationDesiredMotion result;
    if (!settings_.valid() || !hasPath() || !position.finite() || !currentVelocity.finite()
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return result;

    while (cursor_ + 1 < path_.points.size()) {
        const Vec3 waypoint = path_.points[cursor_].position;
        const bool reached = distance(position, waypoint) <= settings_.waypointTolerance;
        bool passed{};
        if (cursor_ > 0) {
            const Vec3 segment = waypoint - path_.points[cursor_ - 1].position;
            passed = segment.lengthSquared() > 0.0F
                     && dot(position - path_.points[cursor_ - 1].position, segment)
                            >= segment.lengthSquared();
        }
        if (!reached && !passed)
            break;
        ++cursor_;
    }

    const Vec3 endpoint = path_.points.back().position;
    if (cursor_ + 1 == path_.points.size()
        && distance(position, endpoint) <= settings_.waypointTolerance) {
        result.target = endpoint;
        result.remainingDistance = distance(position, endpoint);
        result.pathPointIndex = cursor_;
        result.reachedPathEnd = true;
        result.valid = true;
        return result;
    }

    std::size_t targetIndex = cursor_;
    float accumulated = distance(position, path_.points[targetIndex].position);
    while (targetIndex + 1 < path_.points.size() && accumulated < settings_.lookAheadDistance) {
        accumulated +=
            distance(path_.points[targetIndex].position, path_.points[targetIndex + 1].position);
        ++targetIndex;
    }

    const Vec3 target = path_.points[targetIndex].position;
    const Vec3 direction = (target - position).normalized();
    result.remainingDistance = remainingDistance(position);
    const float slowdown =
        std::clamp(result.remainingDistance / settings_.slowdownDistance, 0.0F, 1.0F);
    const float trajectorySpeed = path_.points[targetIndex].recommendedSpeed;
    const float maximumSpeed = trajectorySpeed > 0.0F
                                   ? std::min(settings_.maximumSpeed, trajectorySpeed)
                                   : settings_.maximumSpeed;
    const Vec3 requestedVelocity = direction * (maximumSpeed * slowdown);
    Vec3 velocityDelta = requestedVelocity - currentVelocity;
    const float maximumDelta = settings_.maximumAcceleration * deltaTime;
    if (velocityDelta.lengthSquared() > maximumDelta * maximumDelta)
        velocityDelta = velocityDelta.normalized() * maximumDelta;

    result.velocity = currentVelocity + velocityDelta;
    result.direction = result.velocity.normalized();
    const Vec3 trajectoryFacing = path_.points[targetIndex].facingDirection;
    result.hasFacingDirection = trajectoryFacing.lengthSquared() > 1.0e-8F;
    result.facingDirection = trajectoryFacing.lengthSquared() > 1.0e-8F
                                 ? trajectoryFacing.normalized()
                                 : result.direction;
    result.acceleration = velocityDelta / deltaTime;
    result.speed = result.velocity.length();
    result.target = target;
    result.pathPointIndex = targetIndex;
    result.valid = result.velocity.finite() && result.facingDirection.finite();
    return result;
}

} // namespace beyond_the_stars

#include <beyond_the_stars/motion/following/navigation_path_follower.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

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
    if (!preparePath(path))
        return false;
    path_ = std::move(path);
    sharedPath_.reset();
    return true;
}

bool NavigationPathFollower::setSharedPath(std::shared_ptr<const Path> path) {
    if (!path || !preparePath(*path))
        return false;
    sharedPath_ = std::move(path);
    path_ = {};
    return true;
}

bool NavigationPathFollower::preparePath(const Path& path) {
    if (!settings_.valid() || path.points.empty())
        return false;
    for (const PathPoint& point : path.points)
        if (!point.position.finite() || !point.direction.finite() || !point.facingDirection.finite()
            || !std::isfinite(point.clearance) || point.clearance < 0.0F
            || !std::isfinite(point.curvature) || point.curvature < 0.0F
            || !std::isfinite(point.recommendedSpeed) || point.recommendedSpeed < 0.0F)
            return false;
    std::vector<float> distanceToEnd(path.points.size());
    for (std::size_t index = path.points.size() - 1; index > 0; --index)
        distanceToEnd[index - 1] =
            distanceToEnd[index]
            + distance(path.points[index - 1].position, path.points[index].position);
    distanceToEnd_ = std::move(distanceToEnd);
    cursor_ = 0;
    return true;
}

void NavigationPathFollower::clear() noexcept {
    path_ = {};
    sharedPath_.reset();
    distanceToEnd_ = std::vector<float>{};
    cursor_ = 0;
}

float NavigationPathFollower::remainingDistance(Vec3 position) const noexcept {
    if (!hasPath() || cursor_ >= path().points.size())
        return 0.0F;
    return distance(position, path().points[cursor_].position) + distanceToEnd_[cursor_];
}

NavigationDesiredMotion
NavigationPathFollower::follow(Vec3 position, Vec3 currentVelocity, float deltaTime) {
    NavigationDesiredMotion result;
    if (!settings_.valid() || !hasPath() || !position.finite() || !currentVelocity.finite()
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return result;

    while (cursor_ + 1 < path().points.size()) {
        const Vec3 waypoint = path().points[cursor_].position;
        const bool reached = distance(position, waypoint) <= settings_.waypointTolerance;
        bool passed{};
        if (cursor_ > 0) {
            const Vec3 segment = waypoint - path().points[cursor_ - 1].position;
            passed = segment.lengthSquared() > 0.0F
                     && dot(position - path().points[cursor_ - 1].position, segment)
                            >= segment.lengthSquared();
        }
        if (!reached && !passed)
            break;
        ++cursor_;
    }

    const Vec3 endpoint = path().points.back().position;
    if (cursor_ + 1 == path().points.size()
        && distance(position, endpoint) <= settings_.waypointTolerance) {
        result.target = endpoint;
        result.remainingDistance = distance(position, endpoint);
        result.pathPointIndex = cursor_;
        result.reachedPathEnd = true;
        result.valid = true;
        return result;
    }

    std::size_t targetIndex = cursor_;
    Vec3 target = path().points[targetIndex].position;
    if (settings_.lookAheadDistance > 1.0e-6F) {
        Vec3 segmentStart = position;
        float remainingLookAhead = settings_.lookAheadDistance;
        for (; targetIndex < path().points.size(); ++targetIndex) {
            const Vec3 segmentEnd = path().points[targetIndex].position;
            const float segmentLength = distance(segmentStart, segmentEnd);
            if (segmentLength > 1.0e-6F && remainingLookAhead <= segmentLength) {
                target = segmentStart
                         + (segmentEnd - segmentStart) * (remainingLookAhead / segmentLength);
                break;
            }
            target = segmentEnd;
            remainingLookAhead = std::max(0.0F, remainingLookAhead - segmentLength);
            segmentStart = segmentEnd;
            if (targetIndex + 1 == path().points.size())
                break;
        }
    }

    const Vec3 direction = (target - position).normalized();
    result.remainingDistance = remainingDistance(position);
    const float slowdown =
        std::clamp(result.remainingDistance / settings_.slowdownDistance, 0.0F, 1.0F);
    const float trajectorySpeed = path().points[targetIndex].recommendedSpeed;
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
    const Vec3 trajectoryFacing = path().points[targetIndex].facingDirection;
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

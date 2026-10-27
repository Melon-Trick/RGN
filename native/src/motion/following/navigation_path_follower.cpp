#include <rgn/motion/following/arrival_speed.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <utility>

namespace rgn {
namespace {

bool sameRouteSpace(const PathPoint& first, const PathPoint& second) noexcept {
    return first.volume == second.volume && first.referenceFrame == second.referenceFrame;
}

// Neumaier compensated summation, also used for negative consumed lengths. Keep the two
// roundoff-sensitive subtractions ordered (no associative/fast-math reassociation).
// https://doi.org/10.1002/zamm.19740540106
void accumulateLength(double value, double& sum, double& correction) noexcept {
    const double updated = sum + value;
    correction +=
        std::abs(sum) >= std::abs(value) ? (sum - updated) + value : (value - updated) + sum;
    sum = updated;
}

// A look-ahead may carry the observed body beyond a waypoint without entering its arrival
// radius. An incoming near-zero seam can then point opposite to the outgoing route. Recognize
// progress only on that outgoing ray, within the user's lateral tolerance and look-ahead window.
// This is an ordered progress predicate, NOT a support certificate: the caller still checks its
// ordinary next-waypoint shortcut. Finite binary32 inputs are widened before subtraction;
// squared differences/products fit binary64, including subnormal-length outgoing legs.
// O(1) time/storage; no oracle, allocation or retained state and no CPU improvement claimed.
bool passedOutgoingLeg(
    Vec3 position, Vec3 waypoint, Vec3 end, float tolerance, float lookAhead) noexcept {
    const double dx = static_cast<double>(end.x) - static_cast<double>(waypoint.x);
    const double dy = static_cast<double>(end.y) - static_cast<double>(waypoint.y);
    const double dz = static_cast<double>(end.z) - static_cast<double>(waypoint.z);
    const double px = static_cast<double>(position.x) - static_cast<double>(waypoint.x);
    const double py = static_cast<double>(position.y) - static_cast<double>(waypoint.y);
    const double pz = static_cast<double>(position.z) - static_cast<double>(waypoint.z);
    const double squared = dx * dx + dy * dy + dz * dz;
    const double projection = px * dx + py * dy + pz * dz;
    const double window = static_cast<double>(lookAhead);
    if (!(squared > 0) || !(projection > 0) || px * px + py * py + pz * pz > window * window)
        return false;
    const double fraction = projection / squared;
    const double ox = px - fraction * dx;
    const double oy = py - fraction * dy;
    const double oz = pz - fraction * dz;
    const double lateral = static_cast<double>(tolerance);
    return ox * ox + oy * oy + oz * oz <= lateral * lateral;
}

} // namespace

bool NavigationPathFollowerSettings::valid() const noexcept {
    return std::isfinite(waypointTolerance) && waypointTolerance >= 0.0F
           && std::isfinite(lookAheadDistance) && lookAheadDistance >= waypointTolerance
           && std::isfinite(maximumSpeed) && maximumSpeed >= 0.0F
           && std::isfinite(maximumAcceleration) && maximumAcceleration > 0.0F
           && std::isfinite(slowdownDistance) && slowdownDistance > 0.0F
           && std::isfinite(arrivalTolerance) && arrivalTolerance >= 0.0F;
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
    // This owner advances continuous movement only. Route composition must split
    // semantic boundaries before admission; proximity/look-ahead cannot execute
    // an action or acknowledge a provider transfer. Refuse before changing state.
    if (!settings_.valid() || path.points.empty() || !path.discontinuities.empty()
        || !path.portalTraversals.empty())
        return false;
    for (const PathPoint& point : path.points)
        if (!point.position.finite() || !point.direction.finite() || !point.facingDirection.finite()
            || !std::isfinite(point.clearance) || point.clearance < 0.0F
            || !std::isfinite(point.curvature) || point.curvature < 0.0F
            || !std::isfinite(point.recommendedSpeed) || point.recommendedSpeed < 0.0F)
            return false;
    double length{};
    double correction{};
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        const float edge = distance(path.points[index - 1].position, path.points[index].position);
        if (!std::isfinite(edge))
            return false;
        accumulateLength(static_cast<double>(edge), length, correction);
    }
    if (length + correction > static_cast<double>(std::numeric_limits<float>::max()))
        return false;
    suffixDistance_ = length;
    suffixCorrection_ = correction;
    cursor_ = 0;
    return true;
}

void NavigationPathFollower::clear() noexcept {
    path_ = {};
    sharedPath_.reset();
    suffixDistance_ = 0;
    suffixCorrection_ = 0;
    cursor_ = 0;
}

float NavigationPathFollower::remainingDistance(Vec3 position) const noexcept {
    if (!hasPath() || cursor_ >= path().points.size())
        return 0.0F;
    return distance(position, path().points[cursor_].position)
           + static_cast<float>(std::max(0.0, suffixDistance_ + suffixCorrection_));
}

NavigationDesiredMotion NavigationPathFollower::follow(Vec3 position,
                                                       Vec3 currentVelocity,
                                                       float deltaTime,
                                                       const TrajectoryConstraint* constraint,
                                                       float clearanceRadius,
                                                       std::size_t maximumSteeringRefinements,
                                                       bool finalDestination) {
    NavigationDesiredMotion result;
    if (!settings_.valid() || !hasPath() || !position.finite() || !currentVelocity.finite()
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F || !std::isfinite(clearanceRadius)
        || clearanceRadius < 0.0F
        || !motion_detail::steeringStartPermitted(constraint, position, clearanceRadius))
        return result;

    bool retainedCorner = false;
    // Monotone scan through equal-position knots: across N inspected route points this adds
    // O(N) work and O(1) local storage, not one suffix scan per duplicate. Frame/volume boundaries
    // stop the scan. Existing provider queries, visibility repair and reclamation are separate.
    std::size_t outgoing = cursor_ + 1;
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
        if (!reached && !passed) {
            const auto& current = path().points[cursor_];
            // Outgoing progress does not authorize an incoming namespace transfer.
            if (cursor_ == 0 || sameRouteSpace(path().points[cursor_ - 1], current)) {
                outgoing = std::max(outgoing, cursor_ + 1);
                while (outgoing + 1 < path().points.size()
                       && path().points[outgoing].position == waypoint
                       && sameRouteSpace(path().points[outgoing], current))
                    ++outgoing;
                const auto& next = path().points[outgoing];
                passed = sameRouteSpace(next, current)
                         && passedOutgoingLeg(position,
                                              waypoint,
                                              next.position,
                                              settings_.waypointTolerance,
                                              settings_.lookAheadDistance);
            }
        }
        if (!reached && !passed)
            break;
        // Proximity alone must not discard a corner needed to stay on the support.
        // Otherwise look-ahead refinement approaches the blocked chord's boundary
        // instead of preserving the waypoint that leads around it.
        if (constraint
            && !constraint->permitsSegment(
                position, path().points[cursor_ + 1].position, clearanceRadius)) {
            bool visible = false;
            float lookAhead = distance(position, path().points[cursor_ + 1].position);
            for (std::size_t next = cursor_ + 2;
                 next < path().points.size() && next - cursor_ - 1 <= maximumSteeringRefinements;
                 ++next) {
                lookAhead +=
                    distance(path().points[next - 1].position, path().points[next].position);
                if (lookAhead > settings_.lookAheadDistance)
                    break;
                if (constraint->permitsSegment(
                        position, path().points[next].position, clearanceRadius)) {
                    visible = true;
                    break;
                }
            }
            if (!visible) {
                retainedCorner = true;
                break;
            }
        }
        accumulateLength(
            -static_cast<double>(distance(waypoint, path().points[cursor_ + 1].position)),
            suffixDistance_,
            suffixCorrection_);
        ++cursor_;
        if (cursor_ + 1 == path().points.size()) {
            suffixDistance_ = 0;
            suffixCorrection_ = 0;
        }
    }

    const Vec3 endpoint = path().points.back().position;
    const float finalRadius = finalDestination ? settings_.arrivalTolerance : 0.F;
    const float arrivalRadius = finalRadius > 0 ? finalRadius : settings_.waypointTolerance;
    // Match curved tracking: a final acceptance region can consume its short
    // remaining ordered tail. Endpoint proximity alone cannot skip a loop.
    const bool terminalSuffix = cursor_ + 1 == path().points.size()
                                || (finalRadius > 0 && remainingDistance(position) <= finalRadius);
    if (terminalSuffix && distance(position, endpoint) <= arrivalRadius) {
        cursor_ = path().points.size() - 1;
        suffixDistance_ = suffixCorrection_ = 0;
        result.target = endpoint;
        result.remainingDistance = distance(position, endpoint);
        result.pathPointIndex = cursor_;
        result.reachedPathEnd = true;
        result.valid = true;
        return result;
    }

    struct Target {
        Vec3 position;
        std::size_t index;
    };
    std::optional<Target> rejoin;
    float originDistance = 0;
    if (constraint && !retainedCorner && cursor_ > 0 && settings_.lookAheadDistance > 0) {
        const auto& previous = path().points[cursor_ - 1];
        const auto& current = path().points[cursor_];
        // Sample the active route leg, not a disconnected chord from an avoidance
        // displacement toward its upcoming waypoint. Preserve the ordered cursor
        // and never bridge a volume or reference-frame transition.
        if (sameRouteSpace(previous, current)) {
            const auto segment = current.position - previous.position;
            const auto squared = segment.lengthSquared();
            const float fraction =
                squared > 0
                    ? std::clamp(dot(position - previous.position, segment) / squared, 0.F, 1.F)
                    : 0.F;
            const auto origin = previous.position + segment * fraction;
            const auto gap = distance(position, origin);
            if (gap > 0 && gap <= settings_.lookAheadDistance) {
                rejoin = Target{origin, cursor_};
                originDistance = gap;
            }
        }
    }
    const auto sampleTarget = [&](float lookAheadDistance) -> std::optional<Target> {
        std::size_t targetIndex = cursor_;
        Vec3 target = path().points[targetIndex].position;
        if (lookAheadDistance > 1.0e-6F) {
            Vec3 segmentStart = rejoin ? rejoin->position : position;
            float remainingLookAhead = std::max(0.F, lookAheadDistance - originDistance);
            motion_detail::OrderedSteeringDirection preview(
                cursor_ > 0 ? motion_detail::SteeringLeg{path().points[cursor_ - 1].position,
                                                         path().points[cursor_].position}
                            : motion_detail::SteeringLeg{});
            for (; targetIndex < path().points.size(); ++targetIndex) {
                const Vec3 segmentEnd = path().points[targetIndex].position;
                if (preview.alignment({segmentStart, segmentEnd}) < 0) {
                    target = segmentStart;
                    if (targetIndex > cursor_)
                        --targetIndex;
                    break;
                }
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
        return Target{target, targetIndex};
    };
    const auto selected =
        retainedCorner ? (constraint->permitsSegment(
                              position, path().points[cursor_].position, clearanceRadius)
                              ? std::optional<Target>{{path().points[cursor_].position, cursor_}}
                              : std::nullopt)
                       : motion_detail::visibleSteeringTarget(constraint,
                                                              position,
                                                              clearanceRadius,
                                                              originDistance,
                                                              settings_.lookAheadDistance,
                                                              maximumSteeringRefinements,
                                                              sampleTarget,
                                                              rejoin);
    if (!selected)
        return result;
    const Vec3 target = selected->position;
    if (retainedCorner && target == position)
        return result;
    const auto targetIndex = selected->index;

    const Vec3 direction = (target - position).normalized(0);
    result.remainingDistance = remainingDistance(position);
    const float slowdown =
        motion_detail::arrivalSpeedScale(result.remainingDistance, settings_.slowdownDistance);
    const float trajectorySpeed = path().points[targetIndex].recommendedSpeed;
    const float maximumSpeed = trajectorySpeed > 0.0F
                                   ? std::min(settings_.maximumSpeed, trajectorySpeed)
                                   : settings_.maximumSpeed;
    const float requestedSpeed =
        constraint ? std::min(maximumSpeed * slowdown, distance(position, target) / deltaTime)
                   : maximumSpeed * slowdown;
    result.speedLimit = maximumSpeed;
    const Vec3 requestedVelocity = direction * requestedSpeed;
    Vec3 velocityDelta = requestedVelocity - currentVelocity;
    const float maximumDelta = settings_.maximumAcceleration * deltaTime;
    if (velocityDelta.lengthSquared() > maximumDelta * maximumDelta)
        velocityDelta = velocityDelta.normalized() * maximumDelta;

    result.velocity = currentVelocity + velocityDelta;
    result.direction = result.velocity.normalized(0);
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

} // namespace rgn

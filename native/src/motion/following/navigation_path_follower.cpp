#include <rgn/motion/following/arrival_speed.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/motion/following/tracking_intent.h>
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

bool sameApproachConditions(const PathPoint& a, const PathPoint& b) noexcept {
    // Cell coordinates locate source samples, not a behavioral transition.
    // Keep every source point/cursor; this only bounds an extra speed envelope.
    return sameRouteSpace(a, b) && a.direction == b.direction
           && a.facingDirection == b.facingDirection && a.clearance == b.clearance
           && a.curvature == b.curvature && a.recommendedSpeed == b.recommendedSpeed;
}

bool forwardCollinear(Vec3 start, Vec3 corner, Vec3 end) noexcept {
    // Widen before subtraction: finite binary32 differences/products, including
    // subnormals, fit binary64. No metric/angle tolerance or new behavioral knob.
    const double ax = double(corner.x) - double(start.x);
    const double ay = double(corner.y) - double(start.y);
    const double az = double(corner.z) - double(start.z);
    const double bx = double(end.x) - double(corner.x);
    const double by = double(end.y) - double(corner.y);
    const double bz = double(end.z) - double(corner.z);
    if ((ax == 0 && ay == 0 && az == 0) || (bx == 0 && by == 0 && bz == 0))
        return true;
    return ax * bx + ay * by + az * bz > 0 && ax * by == ay * bx && ax * bz == az * bx
           && ay * bz == az * by;
}

/// A visibility-retained bend keeps its approach envelope until observation
/// passes its incoming end plane, leaves the user's slowdown horizon or changes
/// route space. Proximity/cursor advancement alone cannot erase that envelope:
/// an immediately faster outgoing target can demand an unsafe filtered turn.
/// This state records a preparation fact, never an old visibility permission.
/// Every candidate/physical step still uses the current borrowed support.
/// With D coincident knots before this one retained bend: O(D+1) time and O(1)
/// auxiliary storage, no allocation or oracle. One source index is retained;
/// controller checkpoints restore it alongside the ordinary cursor. Releasing
/// this hint neither consumes a waypoint nor declares arrival. Callback,
/// physical preview and source reclamation costs are excluded; no CPU gain or
/// asymptotic improvement is claimed. Source ownership remains with the caller.
std::optional<motion_detail::TrackingApproach> pendingJointApproach(const Path& path,
                                                                    std::size_t jointIndex,
                                                                    Vec3 position,
                                                                    float slowdown) noexcept {
    if (jointIndex == 0 || jointIndex + 1 >= path.points.size())
        return {};
    const auto& joint = path.points[jointIndex];
    if (!sameRouteSpace(joint, path.points[jointIndex + 1]))
        return {};
    auto incoming = jointIndex;
    while (incoming > 0 && path.points[incoming - 1].position == joint.position
           && sameRouteSpace(path.points[incoming - 1], joint))
        --incoming;
    if (incoming == 0 || !sameRouteSpace(path.points[incoming - 1], joint))
        return {};
    const motion_detail::SteeringLeg leg{path.points[incoming - 1].position, joint.position};
    if (motion_detail::projectedSteeringOffset(position, leg)
        >= motion_detail::squaredSteeringLength(leg))
        return {};
    const float gap = distance(position, joint.position);
    return gap < slowdown ? std::optional<motion_detail::TrackingApproach>{{gap, slowdown}}
                          : std::nullopt;
}

/// Anchor approach to the first unconsumed source bend, metadata boundary or
/// endpoint, never to a clear moving preview alone. A visible shortcut does not
/// prove that current momentum can round its bend: cursor consumption retains
/// that boundary. Forward collinear subdivisions defer it without consuming any
/// source point. Retained corners, shortened visibility and rejoin frontiers
/// preserve their old cap. This is no certificate for unseen support.
/// With K source points up to the user's slowdown horizon beyond the cursor,
/// preparation is O(K) time, O(1) auxiliary/retained storage, zero new oracle
/// calls/allocations. Public geometry-only follow() does not request this scan.
/// K is bounded by remaining source size, not by steering-refinement credits;
/// it is route bookkeeping, not extra visibility work. Projection/visibility,
/// callbacks, physical certification and reclamation retain their existing cost.
/// No asymptotic or CPU improvement claimed; this repairs a moving-target cap.
std::optional<motion_detail::TrackingApproach> approachBoundary(const Path& path,
                                                                std::size_t index,
                                                                Vec3 position,
                                                                float targetDistance,
                                                                float slowdownDistance,
                                                                bool frontier) noexcept {
    if (targetDistance >= slowdownDistance)
        return {};
    if (frontier || targetDistance == 0 || index >= path.points.size())
        return motion_detail::TrackingApproach{targetDistance, slowdownDistance};
    float distanceAlong = 0;
    Vec3 incoming = position;
    Vec3 previous = position;
    for (; index < path.points.size(); ++index) {
        const auto& point = path.points[index];
        if (point.position != previous) {
            distanceAlong += distance(previous, point.position);
            incoming = previous;
        }
        if (distanceAlong >= slowdownDistance)
            return {};
        if (index + 1 == path.points.size())
            return motion_detail::TrackingApproach{std::max(targetDistance, distanceAlong),
                                                   slowdownDistance};
        const auto& next = path.points[index + 1];
        if (!sameApproachConditions(point, next)
            || !forwardCollinear(incoming, point.position, next.position))
            return motion_detail::TrackingApproach{std::max(targetDistance, distanceAlong),
                                                   slowdownDistance};
        previous = point.position;
    }
    return {};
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
    approachCorner_ = 0;
    return true;
}

void NavigationPathFollower::clear() noexcept {
    path_ = {};
    sharedPath_.reset();
    suffixDistance_ = 0;
    suffixCorrection_ = 0;
    cursor_ = 0;
    approachCorner_ = 0;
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
    return prepareTracking(position,
                           currentVelocity,
                           deltaTime,
                           constraint,
                           clearanceRadius,
                           maximumSteeringRefinements,
                           finalDestination,
                           false)
        .motion;
}

motion_detail::TrackingIntent
NavigationPathFollower::prepareTracking(Vec3 position,
                                        Vec3 currentVelocity,
                                        float deltaTime,
                                        const TrajectoryConstraint* constraint,
                                        float clearanceRadius,
                                        std::size_t maximumSteeringRefinements,
                                        bool finalDestination,
                                        bool captureApproach) {
    motion_detail::TrackingIntent tracking;
    auto& result = tracking.motion;
    if (!settings_.valid() || !hasPath() || !position.finite() || !currentVelocity.finite()
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F || !std::isfinite(clearanceRadius)
        || clearanceRadius < 0.0F
        || !motion_detail::steeringStartPermitted(constraint, position, clearanceRadius))
        return tracking;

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
                if (captureApproach)
                    approachCorner_ = cursor_;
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
        approachCorner_ = 0;
        result.target = endpoint;
        result.remainingDistance = distance(position, endpoint);
        result.pathPointIndex = cursor_;
        result.reachedPathEnd = true;
        result.valid = true;
        tracking.setTerminal(endpoint, finalDestination, captureApproach, true);
        return tracking;
    }

    struct Target {
        Vec3 position;
        std::size_t index;
        float previewDistance;
        bool topologyFrontier;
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
                rejoin = Target{origin, cursor_, gap, true};
                originDistance = gap;
            }
        }
    }
    const auto sampleTarget = [&](float lookAheadDistance) -> std::optional<Target> {
        std::size_t targetIndex = cursor_;
        Vec3 target = path().points[targetIndex].position;
        bool topologyFrontier = false;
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
                    topologyFrontier = true;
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
        return Target{target, targetIndex, lookAheadDistance, topologyFrontier};
    };
    const auto selected =
        retainedCorner
            ? (constraint->permitsSegment(
                   position, path().points[cursor_].position, clearanceRadius)
                   ? std::optional<Target>{{path().points[cursor_].position, cursor_, 0.F, true}}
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
        return tracking;
    const Vec3 target = selected->position;
    if (retainedCorner && target == position)
        return tracking;
    const auto targetIndex = selected->index;

    const Vec3 direction = (target - position).normalized(0);
    result.remainingDistance = remainingDistance(position);
    const float slowdown =
        motion_detail::arrivalSpeedScale(result.remainingDistance, settings_.slowdownDistance);
    const float trajectorySpeed = path().points[targetIndex].recommendedSpeed;
    const float maximumSpeed = trajectorySpeed > 0.0F
                                   ? std::min(settings_.maximumSpeed, trajectorySpeed)
                                   : settings_.maximumSpeed;
    const float targetDistance = constraint ? distance(position, target) : 0.F;
    const float requestedSpeed = constraint
                                     ? std::min(maximumSpeed * slowdown, targetDistance / deltaTime)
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
    const bool endpointSelected = targetIndex + 1 == path().points.size() && target == endpoint;
    tracking.setTerminal(endpoint, finalDestination, captureApproach, endpointSelected);
    if (captureApproach && constraint && result.valid) {
        const bool frontier = retainedCorner || selected->topologyFrontier || endpointSelected
                              || selected->previewDistance < settings_.lookAheadDistance
                              || (rejoin && target == rejoin->position);
        tracking.approach = approachBoundary(
            path(), cursor_, position, targetDistance, settings_.slowdownDistance, frontier);
        const auto pending =
            pendingJointApproach(path(), approachCorner_, position, settings_.slowdownDistance);
        if (!pending)
            approachCorner_ = 0;
        else if (!tracking.approach || pending->distance < tracking.approach->distance)
            tracking.approach = pending;
    }
    return tracking;
}

} // namespace rgn

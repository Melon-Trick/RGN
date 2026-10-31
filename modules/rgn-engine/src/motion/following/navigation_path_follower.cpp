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
#include <numeric>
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
            || !motion_detail::forwardCollinear(incoming, point.position, next.position))
            return motion_detail::TrackingApproach{std::max(targetDistance, distanceAlong),
                                                   slowdownDistance};
        previous = point.position;
    }
    return {};
}

// Observation-local borrowed inputs. Path/settings/support remain with the same
// serialized follower; none of these stages retains an oracle or selects a mode.
struct PathObservation {
    const Path& path;
    const NavigationPathFollowerSettings& settings;
    Vec3 position;
    const TrajectoryConstraint* support;
    float clearance;
    std::size_t refinements;
};
// The follower owns these values. Update in the original order, including partial
// bookkeeping before an oracle exception; controller transactions still own rollback.
struct ObservedPathCursor {
    std::size_t& index;
    double& suffix;
    double& correction;
    std::size_t& approach;
};
bool observedWaypointReached(const PathObservation& source,
                             std::size_t index,
                             std::size_t& outgoing) {
    const auto& points = source.path.points;
    const auto waypoint = points[index].position;
    const bool reached = distance(source.position, waypoint) <= source.settings.waypointTolerance;
    bool passed{};
    if (index > 0) {
        const auto segment = waypoint - points[index - 1].position;
        passed = segment.lengthSquared() > 0.F
                 && dot(source.position - points[index - 1].position, segment)
                        >= segment.lengthSquared();
    }
    if (reached || passed)
        return true;
    const auto& current = points[index];
    if (index == 0 || sameRouteSpace(points[index - 1], current)) {
        outgoing = std::max(outgoing, index + 1);
        while (outgoing + 1 < points.size() && points[outgoing].position == waypoint
               && sameRouteSpace(points[outgoing], current))
            ++outgoing;
        const auto& next = points[outgoing];
        passed = sameRouteSpace(next, current)
                 && motion_detail::passedOutgoingLeg(source.position,
                                                     waypoint,
                                                     next.position,
                                                     source.settings.waypointTolerance,
                                                     source.settings.lookAheadDistance);
    }
    return passed;
}
bool continuationVisible(const PathObservation& source, std::size_t index) {
    const auto& points = source.path.points;
    if (!source.support
        || source.support->permitsSegment(
            source.position, points[index + 1].position, source.clearance))
        return true;
    bool visible = false;
    float lookAhead = distance(source.position, points[index + 1].position);
    for (std::size_t next = index + 2;
         next < points.size() && next - index - 1 <= source.refinements;
         ++next) {
        lookAhead += distance(points[next - 1].position, points[next].position);
        if (lookAhead > source.settings.lookAheadDistance)
            break;
        if (source.support->permitsSegment(
                source.position, points[next].position, source.clearance)) {
            visible = true;
            break;
        }
    }
    return visible;
}
// Same monotone duplicate scan and visibility budget as the original owner.
// Across N consumed points: O(N) bookkeeping/O(1) local storage. Oracle work,
// callbacks and reclamation retain their costs; no optimization is claimed.
bool observePathCursor(const PathObservation& source,
                       ObservedPathCursor state,
                       bool captureApproach) {
    const auto& points = source.path.points;
    auto outgoing = state.index + 1;
    while (state.index + 1 < points.size()) {
        if (!observedWaypointReached(source, state.index, outgoing))
            break;
        if (!continuationVisible(source, state.index)) {
            if (captureApproach)
                state.approach = state.index;
            return true;
        }
        motion_detail::accumulateSteeringLength(
            -static_cast<double>(
                distance(points[state.index].position, points[state.index + 1].position)),
            state.suffix,
            state.correction);
        ++state.index;
        if (state.index + 1 == points.size())
            state.suffix = state.correction = 0;
    }
    return false;
}
struct PathSteeringTarget {
    Vec3 position;
    std::size_t index;
    float previewDistance;
    bool topologyFrontier;
};
std::optional<PathSteeringTarget> pathRejoin(const PathObservation& source, std::size_t index) {
    if (!source.support || index == 0 || source.settings.lookAheadDistance <= 0)
        return {};
    const auto& previous = source.path.points[index - 1];
    const auto& current = source.path.points[index];
    if (!sameRouteSpace(previous, current))
        return {};
    const auto segment = current.position - previous.position;
    const auto squared = segment.lengthSquared();
    const auto fraction =
        squared > 0
            ? std::clamp(dot(source.position - previous.position, segment) / squared, 0.F, 1.F)
            : 0.F;
    const auto origin = previous.position + segment * fraction;
    const auto gap = distance(source.position, origin);
    if (gap > 0 && gap <= source.settings.lookAheadDistance)
        return PathSteeringTarget{origin, index, gap, true};
    return {};
}
// Synchronous sampler contract consumed by visibleSteeringTarget; never mutates
// the ordered cursor or bypasses its provider/frame and swept-support predicates.
struct OrderedPathSampler {
    const PathObservation& source;
    std::size_t index;
    const std::optional<PathSteeringTarget>& rejoin;
    float originDistance;
    std::optional<PathSteeringTarget> operator()(float lookAheadDistance) const {
        auto targetIndex = index;
        auto target = source.path.points[targetIndex].position;
        bool topologyFrontier = false;
        if (lookAheadDistance > 1.e-6F) {
            auto segmentStart = rejoin ? rejoin->position : source.position;
            auto remainingLookAhead = std::max(0.F, lookAheadDistance - originDistance);
            motion_detail::OrderedSteeringDirection preview(
                index > 0 ? motion_detail::SteeringLeg{source.path.points[index - 1].position,
                                                       source.path.points[index].position}
                          : motion_detail::SteeringLeg{});
            for (; targetIndex < source.path.points.size(); ++targetIndex) {
                const auto segmentEnd = source.path.points[targetIndex].position;
                if (preview.alignment({segmentStart, segmentEnd}) < 0) {
                    target = segmentStart;
                    topologyFrontier = true;
                    if (targetIndex > index)
                        --targetIndex;
                    break;
                }
                const auto segmentLength = distance(segmentStart, segmentEnd);
                if (segmentLength > 1.e-6F && remainingLookAhead <= segmentLength) {
                    target = segmentStart
                             + (segmentEnd - segmentStart) * (remainingLookAhead / segmentLength);
                    break;
                }
                target = segmentEnd;
                remainingLookAhead = std::max(0.F, remainingLookAhead - segmentLength);
                segmentStart = segmentEnd;
                if (targetIndex + 1 == source.path.points.size())
                    break;
            }
        }
        return PathSteeringTarget{target, targetIndex, lookAheadDistance, topologyFrontier};
    }
};

// Pure proposal from both retained legs, never consumption of their corner.
// The user's waypoint neighbourhood and remaining look-ahead bound the extension.
// A missing/other-space incoming leg or zero refinement budget retains the exact
// original corner. No body projection, hidden margin, new setting or source write.
// K coincident incoming knots: O(K+1) scalar work/O(1) local storage, no allocation
// or callback. Source lifetime, following, geometry and reclamation keep their
// owners/costs. Not an optimization or a universal progress certificate.
motion_detail::CornerContinuation cornerContinuation(const PathObservation& source,
                                                     std::size_t index) {
    const auto& points = source.path.points;
    if (source.refinements == 0 || index == 0 || !sameRouteSpace(points[index], points[index + 1]))
        return {};
    const auto corner = points[index].position;
    const auto gap = motion_detail::steeringDistance(source.position, corner);
    if (source.settings.waypointTolerance <= 0 || gap > double(source.settings.waypointTolerance)
        || gap >= double(source.settings.lookAheadDistance))
        return {};
    auto incoming = index;
    while (incoming > 0 && points[incoming - 1].position == corner) {
        if (!sameRouteSpace(points[incoming - 1], points[index]))
            return {};
        --incoming;
    }
    if (incoming == 0 || !sameRouteSpace(points[incoming - 1], points[index]))
        return {};
    const auto previous = points[incoming - 1].position;
    const auto direction = motion_detail::cornerSteeringDirection(
        {previous, corner}, {corner, points[index + 1].position});
    const auto span = float(std::min(double(source.settings.waypointTolerance),
                                     double(source.settings.lookAheadDistance) - gap));
    return {direction, span};
}
// Same optional-target sampler contract as the ordinary ordered preview. It
// supplies only geometry: visibleSteeringTarget spends the EXISTING per-selection
// refinement allowance, including the final original-corner probe. Each proposed
// chord still queries the same support/radius; no geometry budget is renewed.
struct RetainedCornerSampler {
    const PathObservation& source;
    std::size_t index;
    Vec3 direction;
    bool bounded(Vec3 target) const noexcept {
        return target.finite()
               && motion_detail::steeringDistance(target, source.path.points[index].position)
                      <= double(source.settings.waypointTolerance)
               && motion_detail::steeringDistance(target, source.position)
                      <= double(source.settings.lookAheadDistance);
    }
    std::optional<PathSteeringTarget> operator()(float span) const {
        const auto corner = source.path.points[index].position;
        auto target = corner;
        if (span > 0) {
            const auto proposed = corner + direction * span;
            if (bounded(proposed))
                target = proposed;
            else {
                // Float conversion may exceed a strict user bound. One midpoint
                // repairs only this representability case; otherwise keep the
                // original corner. O(1) math, no extra oracle or margin setting.
                const auto middle = corner + direction * std::midpoint(0.F, span);
                if (bounded(middle))
                    target = middle;
            }
        }
        return PathSteeringTarget{target, index, 0.F, true};
    }
};

struct PathSteeringSelection {
    std::optional<PathSteeringTarget> target;
    std::optional<PathSteeringTarget> rejoin;
};
PathSteeringSelection
selectPathSteering(const PathObservation& source, std::size_t index, bool retainedCorner) {
    if (retainedCorner) {
        const auto extension = cornerContinuation(source, index);
        const RetainedCornerSampler sample{source, index, extension.direction};
        return {motion_detail::visibleSteeringTarget(source.support,
                                                     source.position,
                                                     source.clearance,
                                                     0.F,
                                                     extension.span,
                                                     source.refinements,
                                                     sample),
                {}};
    }
    const auto rejoin = pathRejoin(source, index);
    const auto gap = rejoin ? rejoin->previewDistance : 0.F;
    const OrderedPathSampler sample{source, index, rejoin, gap};
    const auto waypoint = source.path.points[index].position;
    const float waypointArc = rejoin ? gap + distance(rejoin->position, waypoint) : gap;
    std::optional<PathSteeringTarget> landmark;
    if (rejoin && index + 1 < source.path.points.size()
        && motion_detail::steeringDistance(source.position, waypoint)
               <= double(source.settings.lookAheadDistance))
        landmark = PathSteeringTarget{waypoint, index, waypointArc, true};
    return {motion_detail::visibleSteeringTarget(source.support,
                                                 source.position,
                                                 source.clearance,
                                                 gap,
                                                 source.settings.lookAheadDistance,
                                                 source.refinements,
                                                 sample,
                                                 rejoin,
                                                 {waypointArc, landmark}),
            rejoin};
}
NavigationDesiredMotion desiredPathMotion(const PathObservation& source,
                                          const PathSteeringTarget& selected,
                                          Vec3 currentVelocity,
                                          float deltaTime,
                                          float remainingDistance,
                                          float targetDistance) {
    NavigationDesiredMotion result;
    const auto target = selected.position;
    const auto targetIndex = selected.index;
    const auto direction = (target - source.position).normalized(0);
    result.remainingDistance = remainingDistance;
    const auto slowdown = motion_detail::arrivalSpeedScale(result.remainingDistance,
                                                           source.settings.slowdownDistance);
    const auto trajectorySpeed = source.path.points[targetIndex].recommendedSpeed;
    const auto maximumSpeed = trajectorySpeed > 0.F
                                  ? std::min(source.settings.maximumSpeed, trajectorySpeed)
                                  : source.settings.maximumSpeed;
    const auto requestedSpeed = source.support
                                    ? std::min(maximumSpeed * slowdown, targetDistance / deltaTime)
                                    : maximumSpeed * slowdown;
    result.speedLimit = maximumSpeed;
    const Vec3 requestedVelocity = direction * requestedSpeed;
    auto velocityDelta = requestedVelocity - currentVelocity;
    const auto maximumDelta = source.settings.maximumAcceleration * deltaTime;
    if (velocityDelta.lengthSquared() > maximumDelta * maximumDelta)
        velocityDelta = velocityDelta.normalized() * maximumDelta;
    result.velocity = currentVelocity + velocityDelta;
    result.direction = result.velocity.normalized(0);
    const auto facing = source.path.points[targetIndex].facingDirection;
    result.hasFacingDirection = facing.lengthSquared() > 1.e-8F;
    result.facingDirection =
        facing.lengthSquared() > 1.e-8F ? facing.normalized() : result.direction;
    result.acceleration = velocityDelta / deltaTime;
    result.speed = result.velocity.length();
    result.target = target;
    result.pathPointIndex = targetIndex;
    result.valid = result.velocity.finite() && result.facingDirection.finite();
    return result;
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
        motion_detail::accumulateSteeringLength(static_cast<double>(edge), length, correction);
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

    const PathObservation source{
        path(), settings_, position, constraint, clearanceRadius, maximumSteeringRefinements};
    const bool retainedCorner = observePathCursor(
        source, {cursor_, suffixDistance_, suffixCorrection_, approachCorner_}, captureApproach);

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

    const auto steering = selectPathSteering(source, cursor_, retainedCorner);
    const auto& selected = steering.target;
    const auto& rejoin = steering.rejoin;
    if (!selected)
        return tracking;
    const Vec3 target = selected->position;
    if (retainedCorner && target == position)
        return tracking;
    const auto targetIndex = selected->index;

    const float targetDistance = constraint ? distance(position, target) : 0.F;
    result = desiredPathMotion(
        source, *selected, currentVelocity, deltaTime, remainingDistance(position), targetDistance);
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

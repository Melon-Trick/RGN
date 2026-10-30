#pragma once
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/position_sampling.h>
#include <rgn/motion/trajectory/prefix_capture.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
namespace rgn::motion_detail {
struct TrajectoryArcPoint {
    Vec3 position;
    float distance;
};
// Synchronous immutable frame schedule: retain every fitted-span endpoint in the
// existing uniform search grid. Otherwise a short returning span can disappear
// between two grid positions. Both projection and preview use the same ordered
// curve chords and branch predicate. Q grid intervals and S spans cost
// O((Q+S) log A) reads for A arc samples, O(1) stack storage, no allocation/world
// callback. This adds topology visits, not an asymptotic optimization; curve
// ownership, fitting, physical certification and reclamation remain separate.
class TrajectoryArcWalk final {
public:
    TrajectoryArcWalk(const NavigationTrajectory& curve, float start, float end, float step)
        : curve_(curve), start_(start), end_(end), step_(step) {
        if (!std::isfinite(start) || !std::isfinite(end) || !std::isfinite(step) || start < 0
            || end < start || end > curve.length() || step <= 0)
            return;
        const double intervals = std::ceil((double(end) - double(start)) / double(step));
        if (intervals >= double(std::numeric_limits<std::size_t>::max()))
            return; // Structural index range, never a hidden work-budget override.
        count_ = static_cast<std::size_t>(intervals);
        const auto first = curve.sample(start);
        if (!first)
            return;
        point_ = {first->position, start};
        span_ = first->segment;
        valid_ = true;
    }
    bool valid() const noexcept {
        return valid_;
    }
    const TrajectoryArcPoint& point() const noexcept {
        return point_;
    }
    std::optional<TrajectoryArcPoint> next() {
        if (!valid_ || point_.distance == end_)
            return {};
        while (!hasBoundary_ || boundary_.distance <= point_.distance) {
            if (span_ >= curve_.segmentCount()) {
                valid_ = false;
                return {};
            }
            const auto last = curve_.sampleSpan(span_++, 1);
            if (!last) {
                valid_ = false;
                return {};
            }
            boundary_ = {last->position, last->distance};
            hasBoundary_ = true;
        }
        const float grid =
            index_ == count_ ? end_ : std::min(end_, start_ + static_cast<float>(index_) * step_);
        const float distance = std::min(grid, boundary_.distance);
        if (!(distance > point_.distance)) {
            valid_ = false; // This arc increment is not representable; do not fabricate progress.
            return {};
        }
        if (distance == grid && index_ < count_)
            ++index_;
        if (distance == boundary_.distance) {
            point_ = boundary_;
        } else {
            const auto position = curve_.sample(distance);
            if (!position) {
                valid_ = false;
                return {};
            }
            point_ = {position->position, distance};
        }
        return point_;
    }

private:
    const NavigationTrajectory& curve_;
    float start_, end_, step_;
    TrajectoryArcPoint point_{};
    TrajectoryArcPoint boundary_{};
    bool hasBoundary_{};
    std::size_t span_{}, index_{1}, count_{};
    bool valid_{};
};
// Find the nearest point within the current strictly forward branch. Stop at a
// transverse/returning leg so a later nearby branch cannot consume its prefix.
// Keep all rounded minima inside this one branch: a local distance minimum
// caused by a bend or lateral displacement is not itself a branch boundary.
// Same walk bounds/O(1) storage, no controller or certificate mutation.
// A blocked arc is the first transverse/returning chord, never a later branch.
struct ProjectionResult {
    float distance;
    std::optional<float> blocked;
};
inline std::optional<ProjectionResult> projectTrajectoryBranch(
    const NavigationTrajectory& trajectory, Vec3 position, float start, float end, float step) {
    TrajectoryArcWalk walk(trajectory, start, end, step);
    if (!walk.valid())
        return {};
    auto previous = walk.point();
    float closest = start;
    double squared = squaredSteeringLength({position, previous.position});
    OrderedSteeringDirection branch;
    const auto consider = [&](TrajectoryArcPoint sample) {
        const double candidate = squaredSteeringLength({position, sample.position});
        if (candidate < squared) {
            squared = candidate;
            closest = sample.distance;
        }
    };
    while (const auto next = walk.next()) {
        const SteeringLeg chord{previous.position, next->position};
        const double norm = squaredSteeringLength(chord);
        if (norm > 0) {
            if (branch.alignment(chord) <= 0)
                return ProjectionResult{closest, next->distance};
            consider(*next);
            const double fraction = projectedSteeringOffset(position, chord) / norm;
            if (fraction > 0 && fraction < 1) {
                const float arc =
                    std::lerp(previous.distance, next->distance, static_cast<float>(fraction));
                const auto refined = trajectory_detail::PositionSampling::sample(trajectory, arc);
                if (!refined)
                    return {};
                consider({*refined, arc});
            }
        }
        previous = *next;
    }
    return walk.valid() ? std::optional<ProjectionResult>{{closest, std::nullopt}} : std::nullopt;
}

// Virtual preview targets use nearest-branch geometry only. They are not
// observations and cannot certify that a physical body consumed nearby knots.
inline std::optional<float> projectTrajectory(
    const NavigationTrajectory& curve, Vec3 position, float start, float end, float step) {
    const auto projection = projectTrajectoryBranch(curve, position, start, end, step);
    return projection ? std::optional<float>{projection->distance} : std::nullopt;
}
// An actual observation may cover a small returning prefix within the user's
// waypoint tolerance. Require the whole blocked fitted prefix: endpoints or a
// partially covered prefix cannot grant progress through an uncovered excursion.
// Failure preserves the original nearest-branch result, with no additional work
// credits, retained state, collision permission or final-arrival authority.
inline std::optional<float> projectObservedTrajectory(const NavigationTrajectory& curve,
                                                      Vec3 position,
                                                      float start,
                                                      float end,
                                                      float step,
                                                      float radius) {
    const auto projection = projectTrajectoryBranch(curve, position, start, end, step);
    if (!projection)
        return {};
    if (projection->blocked) {
        const auto covered = trajectory_detail::PrefixCapture::cover(
            curve, position, projection->distance, *projection->blocked, end, radius);
        if (covered)
            return covered;
    }
    return projection->distance;
}
// Projection and preview must agree on which local branch is still unconsumed.
// A long carrot can point forward yet lie on a later crossing/returning leg: its
// nearest point on the current branch is then interior, drawing the body away
// from that prefix until projection stops. Bound that preview at the branch end.
// An ordinary S-bend can continue beyond the end instead: preserve its reach when
// the target projects into the branch's terminal arc neighbourhood, using the
// user's waypoint tolerance. This is not an arrival or cursor mutation.
// At most two bounded arc walks: O((Q+S) log A) reads, O(1) auxiliary/retained
// memory, no allocation/world callbacks/reclamation. Reuse the same projection
// kernel instead of maintaining a second nearest-branch algorithm. No CPU gain
// is claimed; controlled cost is retained in crossed-journeys-20261027 evidence.
inline std::optional<float> trajectoryPreviewLimit(
    const NavigationTrajectory& trajectory, float start, float end, float step, float tolerance) {
    TrajectoryArcWalk walk(trajectory, start, end, step);
    if (!walk.valid())
        return {};
    const auto requested = trajectory.sample(end);
    if (!requested)
        return {};
    auto previous = walk.point();
    OrderedSteeringDirection branch;
    while (const auto next = walk.next()) {
        const SteeringLeg chord{previous.position, next->position};
        if (squaredSteeringLength(chord) > 0 && branch.alignment(chord) <= 0) {
            const auto projected =
                projectTrajectory(trajectory, requested->position, start, previous.distance, step);
            if (!projected)
                return {};
            return previous.distance - *projected <= tolerance ? end : previous.distance;
        }
        previous = *next;
    }
    return walk.valid() ? std::optional<float>{end} : std::nullopt;
}
} // namespace rgn::motion_detail

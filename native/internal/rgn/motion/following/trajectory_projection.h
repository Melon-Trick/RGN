#pragma once
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/position_sampling.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
namespace rgn::motion_detail {
struct TrajectoryArcPoint {
    Vec3 position;
    float distance;
    Vec3 tangent{};
};
// Synchronous immutable frame schedule: retain every fitted-span endpoint in the
// existing uniform search grid. Otherwise a short returning span can disappear
// between two grid positions. Differential directions come from the curve kernel,
// never from subtracting rounded world positions. Q grid intervals and S spans cost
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
        point_ = {first->position, start, first->tangent};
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
            boundary_ = {last->position, last->distance, last->tangent};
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
            point_ = {position->position, distance, position->tangent};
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
inline std::optional<float> projectTrajectory(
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
                return closest;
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
    return walk.valid() ? std::optional<float>{closest} : std::nullopt;
}

// Keep the requested reach whenever its target still makes signed forward
// progress on the active branch. A returning/zero-displacement target instead
// uses the last forward differential frame before the path reverses. This
// avoids both a collapsed-loop carrot and over-clipping ordinary S-bends.
inline std::optional<float> trajectoryPreviewLimit(
    const NavigationTrajectory& trajectory, float start, float end, float step, float tolerance) {
    TrajectoryArcWalk walk(trajectory, start, end, step);
    if (!walk.valid())
        return {};
    const auto origin = walk.point();
    const auto first = walk.next();
    if (!first)
        return walk.valid() ? std::optional<float>{end} : std::nullopt;
    const auto requested = trajectory.sample(end);
    if (!requested)
        return {};
    OrderedSteeringDirection preview({{}, first->tangent});
    // The user's waypoint radius also identifies positional aliasing: a long
    // ordered reach can return inside that same local region without consuming
    // its prefix. Final-destination tolerance does not alter this local rule.
    const bool aliased = end - start > tolerance
                         && squaredSteeringLength({origin.position, requested->position})
                                <= double(tolerance) * double(tolerance);
    if (!aliased && preview.alignment({origin.position, requested->position}) > 0)
        return end;
    auto previous = *first;
    while (const auto next = walk.next()) {
        if (preview.alignment({{}, next->tangent}) < 0)
            return previous.distance;
        previous = *next;
    }
    return walk.valid() ? std::optional<float>{end} : std::nullopt;
}
} // namespace rgn::motion_detail

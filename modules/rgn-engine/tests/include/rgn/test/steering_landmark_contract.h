#pragma once
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/steering_visibility.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <optional>
#include <stdexcept>
namespace rgn::test::steering_landmark_contract {
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class OracleFailure final : public std::runtime_error {
public:
    OracleFailure() : std::runtime_error("landmark oracle failed") {}
};
// Analytic complement of three spheres: closest-point distance certifies the
// WHOLE chord. Original route chords remain above every sphere, without sampling.
class Support final : public TrajectoryConstraint {
public:
    std::array<Vec3, 3> centers;
    std::array<float, 3> radii;
    mutable std::size_t checks{};
    mutable std::array<Vec3, 16> targets{};
    std::size_t throwAt{};
    TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(Vec3 point) const override {
        return clear(point, point, 0);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        if (checks < targets.size())
            targets[checks] = b;
        if (++checks == throwAt)
            throw OracleFailure{};
        return clear(a, b, radius);
    }

private:
    bool clear(Vec3 a, Vec3 b, float radius) const {
        for (std::size_t i = 0; i < centers.size(); ++i) {
            if (radii[i] == 0)
                continue;
            const auto delta = b - a, relative = centers[i] - a;
            const double squared = double(dot(delta, delta));
            const double fraction =
                squared > 0 ? std::clamp(double(dot(relative, delta)) / squared, 0., 1.) : 0;
            const double x = double(relative.x) - fraction * double(delta.x);
            const double y = double(relative.y) - fraction * double(delta.y);
            const double z = double(relative.z) - fraction * double(delta.z);
            const double inset = double(radii[i]) + double(radius);
            if (x * x + y * y + z * z < inset * inset)
                return false;
        }
        return true;
    }
};
enum class Mode {
    visible,
    budget,
    blocked,
    outside,
    exception
};
struct Case {
    float scale;
    std::size_t axis;
    float sign;
    float translation;
    std::size_t duplicates;
    Mode mode;
    std::size_t budget;
    bool earlyClear{};
    Vec3 point(Vec3 value) const {
        const std::array xyz{value.x * scale * sign, value.y * scale, value.z * scale};
        return {xyz[axis] + translation,
                xyz[(axis + 1) % 3] - translation,
                xyz[(axis + 2) % 3] + translation};
    }
};
inline void check(const Case& value) {
    Support support;
    support.centers = {value.point({0, 0, -.125F}),
                       value.point({.5F, .375F, -.125F}),
                       value.point({.5F, 0, -.125F})};
    support.radii = {(value.earlyClear ? .12F : .1207F) * value.scale,
                     .08F * value.scale,
                     value.mode == Mode::blocked ? .08F * value.scale : 0};
    Path path;
    path.points.push_back({value.point({-1, 0, 0})});
    for (std::size_t i = 0; i <= value.duplicates; ++i)
        path.points.push_back({value.point({1, 0, 0})});
    path.points.push_back({value.point({1, 2, 0})});
    for (std::size_t i = 1; i < path.points.size(); ++i)
        require(support.permitsSegment(path.points[i - 1].position, path.points[i].position, 0),
                "original route chords avoid the analytic obstacles");
    const float lookAhead = (value.mode == Mode::outside ? .5F : 2.F) * value.scale;
    NavigationPathFollower follower({.1F * value.scale,
                                     lookAhead,
                                     2 * value.scale,
                                     8 * value.scale,
                                     2 * value.scale,
                                     .1F * value.scale});
    require(follower.setPath(path), "landmark route admitted");
    constexpr float interval = 1.F / 64;
    require(follower.follow(path.points.front().position, {}, interval, &support, 0, 2).valid
                && follower.cursor() == 1,
            "prime the ordered incoming leg");
    const auto position = value.point({0, 0, -.25F}), waypoint = value.point({1, 0, 0});
    require(support.contains(position)
                && !support.permitsSegment(position, value.point({0, 0, 0}), 0),
            "observed source is safe but its route projection is hidden");
    require(support.permitsSegment(position, waypoint, 0) == (value.mode != Mode::blocked),
            "independent whole-chord landmark witness");
    support.checks = 0;
    support.throwAt = value.mode == Mode::exception ? value.budget + 1 : 0U;
    NavigationDesiredMotion motion;
    bool threw{};
    try {
        motion = follower.follow(position, {}, interval, &support, 0, value.budget);
    } catch (const OracleFailure&) {
        threw = true;
    }
    const auto checks = support.checks;
    support.throwAt = 0;
    require(threw == (value.mode == Mode::exception),
            "landmark oracle exceptions propagate unchanged");
    require(follower.cursor() == 1 && checks <= value.budget + 2,
            "candidate keeps ordered cursor and existing visibility credits");
    if (threw) {
        require(checks == value.budget + 1, "no query after original landmark failure");
        return;
    }
    if (value.mode != Mode::visible) {
        require(!motion.valid,
                "insufficient work, blocked or out-of-window landmarks remain refused");
        return;
    }
    const auto expected = value.earlyClear ? value.point({.875F, 0, 0}) : waypoint;
    require(motion.valid && !motion.reachedPathEnd && motion.target == expected
                && support.permitsSegment(position, motion.target, 0),
            "a visible ordered landmark survives hidden projection and midpoint probes");
    if (value.earlyClear)
        require(checks == 3, "an earlier admissible midpoint is never preempted by a landmark");
    if (!value.earlyClear && value.budget == 8) {
        require(checks == value.budget + 1, "landmark spends only the last nonfinal query");
        float along = .875F;
        for (std::size_t i = 2; i < value.budget; ++i) {
            require(support.targets[i] == value.point({along, 0, 0}),
                    "every earlier midpoint query keeps its original argument and order");
            along *= .5F;
        }
    }
    require(distance(position, motion.target) <= lookAhead,
            "landmark respects the user look-ahead");
    require(follower.follow(waypoint, {}, interval, &support, 0, value.budget).valid
                && follower.cursor() == value.duplicates + 2,
            "only a later waypoint observation consumes its ordered knots");
}
struct ArcSample {
    Vec3 position;
    float arc;
};
inline void checkCoincidentOrigin(const Case& value) {
    Support support;
    support.centers = {value.point({8, 0, 0}), value.point({4, 0, 0}), value.point({2, 0, 0})};
    support.radii = {.1F * value.scale, .1F * value.scale, .1F * value.scale};
    const auto sample = [&](float arc) -> std::optional<ArcSample> {
        return ArcSample{value.point({arc / value.scale, 0, 0}), arc};
    };
    const auto found = motion_detail::visibleSteeringTarget(
        &support,
        value.point({}),
        0,
        0,
        8 * value.scale,
        3,
        sample,
        {},
        {4 * value.scale, ArcSample{value.point({4, 0, 0}), 4 * value.scale}});
    require(found && found->arc == 0 && support.checks == 4,
            "a coincident landmark arc cannot suppress the reserved valid origin query");
}

inline void family(Case value, std::array<std::size_t, 5>& counts) {
    for (std::size_t mode = 0; mode < counts.size(); ++mode) {
        value.mode = static_cast<Mode>(mode);
        for (std::size_t budget : {0U, 1U, 2U, 8U}) {
            if ((value.mode == Mode::budget) != (budget < 2))
                continue;
            value.budget = budget;
            check(value);
            ++counts[mode];
            if (value.mode == Mode::visible && budget == 8) {
                value.earlyClear = true;
                check(value);
                value.earlyClear = false;
                ++counts[mode];
            }
        }
    }
    checkCoincidentOrigin(value);
    ++counts[1];
}
inline void run() {
    std::array<std::size_t, 5> counts{};
    for (float scale : {.125F, 1.F, 16.F})
        for (std::size_t axis : {0U, 1U, 2U})
            for (float sign : {-1.F, 1.F})
                for (float translation : {0.F, 64.F})
                    for (std::size_t duplicates : {0U, 2U})
                        family({scale, axis, sign, translation, duplicates, Mode::visible, 2},
                               counts);
    require(counts == std::array<std::size_t, 5>{216, 216, 144, 144, 144},
            "five complete ordered-landmark categories execute");
    std::cout << "landmark_contract visible=" << counts[0] << " budget=" << counts[1]
              << " blocked=" << counts[2] << " outside=" << counts[3] << " exceptions=" << counts[4]
              << '\n';
}
} // namespace rgn::test::steering_landmark_contract

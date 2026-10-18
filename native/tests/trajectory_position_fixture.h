#pragma once

#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/position_sampling.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

namespace trajectory_position_test {
using namespace rgn;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class OpenConstraint final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 153, 1};
    }
    bool contains(Vec3 position) const override {
        return position.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        return a.finite() && b.finite();
    }
};
inline bool same(Vec3 a, Vec3 b) {
    return std::bit_cast<std::uint32_t>(a.x) == std::bit_cast<std::uint32_t>(b.x)
           && std::bit_cast<std::uint32_t>(a.y) == std::bit_cast<std::uint32_t>(b.y)
           && std::bit_cast<std::uint32_t>(a.z) == std::bit_cast<std::uint32_t>(b.z);
}
inline void compare(const NavigationTrajectory& trajectory, float distance) {
    const auto full = trajectory.sample(distance);
    const auto position = trajectory_detail::PositionSampling::sample(trajectory, distance);
    require(full.has_value() == position.has_value(), "position read changed sample validity");
    if (full && position)
        require(same(*position, full->position), "position read changed primitive bits");
}
inline void boundaries(const NavigationTrajectory& trajectory) {
    for (float distance :
         {-std::numeric_limits<float>::infinity(),
          std::numeric_limits<float>::quiet_NaN(),
          -1.F,
          -0.F,
          0.F,
          std::numeric_limits<float>::denorm_min(),
          std::nextafter(trajectory.length(), 0.F),
          trajectory.length(),
          std::nextafter(trajectory.length(), std::numeric_limits<float>::infinity()),
          std::numeric_limits<float>::infinity()})
        compare(trajectory, distance);
}
struct RoundingScope {
    int previous{std::fegetround()};
    RoundingScope() = default;
    RoundingScope(const RoundingScope&) = delete;
    RoundingScope& operator=(const RoundingScope&) = delete;
    RoundingScope(RoundingScope&&) = delete;
    RoundingScope& operator=(RoundingScope&&) = delete;
    ~RoundingScope() {
        std::fesetround(previous);
    }
};
inline void verifyCurve(const NavigationTrajectory& trajectory) {
    RoundingScope restore;
    for (int rounding : {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
        require(std::fesetround(rounding) == 0, "rounding fixture unavailable");
        boundaries(trajectory);
        for (int i = 0; i <= 64; ++i)
            compare(trajectory, trajectory.length() * (static_cast<float>(i) / 64));
    }
}
inline void fitCase(SmoothingMode mode, bool bend, float scale, float tangent, bool rotate) {
    OpenConstraint constraint;
    const std::array<Vec3, 4> bent{{{0, 0, 0}, {2, 1, .25F}, {1, 3, .5F}, {-1, 2, .25F}}};
    const std::array<Vec3, 4> straight{{{0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {3, 0, 0}}};
    Path path;
    for (auto point : bend ? bent : straight) {
        if (rotate)
            point = {-point.y, point.x, point.z};
        path.points.push_back({point * scale + Vec3{32, -16, 8}});
    }
    NavigationTrajectorySettings fitting;
    fitting.agentRadius = 0;
    fitting.tangentScale = tangent;
    fitting.maximumChordLength = .25F * scale;
    fitting.maximumCurveDeviation = .01F * scale;
    SmoothingSettings smoothing;
    smoothing.mode = mode;
    smoothing.iterations = 2;
    auto built = NavigationTrajectory::build(path, constraint, fitting, smoothing);
    require(static_cast<bool>(built), "position fixture curve refused");
    verifyCurve(*built.trajectory);
}
inline void orientations(SmoothingMode mode, bool bend, float scale) {
    for (float tangent : {0.F, 1.F})
        for (bool rotate : {false, true})
            fitCase(mode, bend, scale, tangent, rotate);
}
inline void pipelines() {
    for (auto curve : {SmoothingCurve::polyline,
                       SmoothingCurve::cubicHermite,
                       SmoothingCurve::centripetalCatmullRom,
                       SmoothingCurve::naturalCubicSpline})
        for (auto optimizer : {SmoothingOptimizer::none,
                               SmoothingOptimizer::coordinateSearch,
                               SmoothingOptimizer::gradientDescent})
            for (bool bend : {false, true})
                for (float scale : {.1F, 1.F, 10.F})
                    orientations(smoothingMode(curve, optimizer), bend, scale);
}
inline void ownershipAndRetarget() {
    OpenConstraint constraint;
    Path path;
    path.points = {{{0, 0, 0}}, {{2, 1, 0}}, {{4, 0, 0}}};
    auto built = NavigationTrajectory::build(path, constraint);
    require(static_cast<bool>(built), "position ownership fixture refused");
    NavigationTrajectory moved(std::move(*built.trajectory));
    boundaries(*built.trajectory);
    boundaries(moved);
    require(moved.retarget(constraint, {5, 1, 0}) == NavigationTrajectoryBuildStatus::success,
            "position retarget fixture refused");
    boundaries(moved);
    for (int i = 0; i <= 128; ++i)
        compare(moved, moved.length() * (static_cast<float>(i) / 128));
}
inline void verify() {
    NavigationTrajectory empty;
    boundaries(empty);
    pipelines();
    ownershipAndRetarget();
}
} // namespace trajectory_position_test

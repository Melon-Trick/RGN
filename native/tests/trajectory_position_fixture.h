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
inline void
shortSpanCase(SmoothingMode mode, int exponent, unsigned axis, bool reverse, bool translated) {
    const float scale = std::ldexp(1.F, exponent);
    const Vec3 offset = translated ? Vec3{2048 * scale, 2048 * scale, 2048 * scale} : Vec3{};
    Vec3 delta{};
    if (axis == 0)
        delta.x = scale;
    else if (axis == 1)
        delta.y = scale;
    else
        delta.z = scale;
    const Vec3 start = offset + (reverse ? delta : Vec3{});
    const Vec3 end = offset + (reverse ? Vec3{} : delta);
    Path path;
    path.points = {{start}, {end}};
    NavigationTrajectorySettings fitting;
    fitting.agentRadius = 0;
    SmoothingSettings smoothing;
    smoothing.mode = mode;
    OpenConstraint constraint;
    const auto built = NavigationTrajectory::build(path, constraint, fitting, smoothing);
    require(built && built.trajectory->valid(), "representable short span refused");
    const auto& trajectory = *built.trajectory;
    for (float fraction : {0.F, .25F, .5F, .75F, 1.F}) {
        const auto sample = trajectory.sampleNormalized(fraction);
        require(sample.has_value(), "valid nonzero span lost its arc sample");
        require(same(sample->position, start + (end - start) * fraction),
                "short-span arc sampling changed its representable position");
        require(sample->normalizedDistance == fraction,
                "positive trajectory length lost normalized progress");
        require(sample->tangent == delta / scale * (reverse ? -1.F : 1.F),
                "short span lost its oriented unit tangent");
        compare(trajectory, trajectory.length() * fraction);
        require(trajectory.sampleSpan(0, fraction).has_value(),
                "valid nonzero span lost its parametric sample");
    }
}
inline void shortSpans() {
    for (std::uint32_t mode = 0;
         mode <= static_cast<std::uint32_t>(SmoothingMode::gradientDescentNaturalSpline);
         ++mode)
        for (int exponent : {0, -8, -12, -16, -20, -24, -30, -40, -60, -70})
            for (unsigned axis = 0; axis < 3; ++axis)
                for (bool reverse : {false, true})
                    for (bool translated : {false, true})
                        shortSpanCase(
                            static_cast<SmoothingMode>(mode), exponent, axis, reverse, translated);
}
inline void shortCurvature(int exponent, unsigned turn) {
    const float scale = std::ldexp(1.F, exponent);
    const auto pose = [=](Vec3 value) {
        for (unsigned i = 0; i < turn; ++i)
            value = {value.z, value.x, value.y};
        return value;
    };
    Path path;
    path.points = {{Vec3{}}, {pose({scale, 0, 0})}, {pose({2 * scale, scale, 0})}};
    OpenConstraint constraint;
    NavigationTrajectorySettings fitting;
    fitting.agentRadius = 0;
    fitting.tangentScale = 1;
    SmoothingSettings smoothing;
    smoothing.mode = SmoothingMode::cubicHermite;
    const auto built = NavigationTrajectory::build(path, constraint, fitting, smoothing);
    require(static_cast<bool>(built), "short curved differential fixture refused");
    const auto sample = built.trajectory->sampleSpan(0, .5F);
    require(sample.has_value(), "short curved span lost its differential sample");
    // First span: x=t, y=(t^3-t^2)/2. At t=1/2, v=(1,-1/8), a=(0,1/2).
    // Independent analytic direction and curvature, not a second native sampler.
    const double speed = std::sqrt(1.0 + 1.0 / 64);
    const Vec3 direction =
        pose({static_cast<float>(1 / speed), static_cast<float>(-.125 / speed), 0});
    require((sample->tangent - direction).length() <= 8 * std::numeric_limits<float>::epsilon(),
            "small nonzero derivative was replaced by its chord direction");
    const double curvature = .5 / (speed * speed * speed);
    require(std::abs(double(sample->curvature) * double(scale) - curvature)
                <= 8 * double(std::numeric_limits<float>::epsilon()),
            "short-span curvature was discarded by a fixed speed cutoff");
    compare(*built.trajectory, built.trajectory->length() * .5F);
}
inline void verify() {
    NavigationTrajectory empty;
    boundaries(empty);
    pipelines();
    ownershipAndRetarget();
    shortSpans();
    for (int exponent : {0, -8, -12, -16, -20, -24, -30, -40, -60, -70})
        for (unsigned turn = 0; turn < 3; ++turn)
            shortCurvature(exponent, turn);
}
} // namespace trajectory_position_test

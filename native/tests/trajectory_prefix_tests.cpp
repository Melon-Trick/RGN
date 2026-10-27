#include <rgn/motion/following/trajectory_projection.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/prefix_capture.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cfenv>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {
using namespace rgn;
using trajectory_detail::PrefixCapture;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Open final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return a.finite() && b.finite() && std::isfinite(radius) && radius >= 0;
    }
};
NavigationTrajectory build(std::initializer_list<Vec3> points, SmoothingMode mode) {
    Path path;
    for (auto point : points)
        path.points.push_back({point});
    Open open;
    SmoothingSettings smoothing;
    smoothing.mode = mode;
    auto result = NavigationTrajectory::build(path, open, {}, smoothing);
    require(bool(result), "prefix fixture fit refused");
    return std::move(*result.trajectory);
}
double norm(Vec3 a, Vec3 b) {
    return std::hypot(
        double(a.x) - double(b.x), double(a.y) - double(b.y), double(a.z) - double(b.z));
}
Vec3 rotate(Vec3 p, unsigned plane) {
    for (unsigned i = 0; i < plane; ++i)
        p = {p.z, p.x, p.y};
    return p;
}
void enclosed(SmoothingMode mode, float scale, float origin, unsigned plane, float sign) {
    const auto transform = [&](Vec3 p) {
        return Vec3{origin, origin, origin} + rotate(p * (scale * sign), plane);
    };
    auto curve = build({transform({}),
                        transform({.0625F, .03125F, 0}),
                        transform({.125F, 0, 0}),
                        transform({2, 1, 0})},
                       mode);
    const float required = curve.sampleSpan(1, 1)->distance;
    const Vec3 observed = transform({.0625F, 0, 0});
    const float radius = .25F * scale;
    const auto storage = curve.ownedStorageBytes();
    const auto capture = PrefixCapture::cover(curve, observed, 0, required, curve.length(), radius);
    require(capture && *capture == required, "enclosed fitted prefix was not certified");
    require(curve.ownedStorageBytes() == storage, "prefix proof retained storage");
    // Independent dense oracle supplements (and does not replace) the hull proof.
    for (std::size_t span = 0; span < 2; ++span)
        for (unsigned i = 0; i <= 256; ++i)
            require(norm(curve.sampleSpan(span, float(i) / 256)->position, observed)
                        <= double(radius),
                    "certificate admitted an exterior fitted point");
    const float begin = curve.sampleSpan(0, 1)->distance;
    require(PrefixCapture::cover(curve, observed, begin, required, required, radius).has_value(),
            "lower-bound span tie discarded a covered next prefix");
    require(!PrefixCapture::cover(curve, observed, 0, required, begin, radius),
            "prefix proof escaped the existing search window");
}
void refusals(SmoothingMode mode) {
    auto curve = build({{-.5F, 0, 0}, {0, 2, 0}, {.5F, 0, 0}}, mode);
    require(norm(curve.sample(0)->position, {}) < 1
                && norm(curve.sample(curve.length())->position, {}) < 1,
            "exterior-prefix fixture endpoints must be inside the ball");
    require(!PrefixCapture::cover(curve, {}, 0, curve.length(), curve.length(), 1),
            "near endpoints consumed an exterior prefix");
    auto small = build({{0, 0, 0}, {.0625F, 0, 0}, {.125F, 0, 0}}, mode);
    for (float radius : {0.F,
                         -1.F,
                         std::numeric_limits<float>::infinity(),
                         std::numeric_limits<float>::quiet_NaN()})
        require(!PrefixCapture::cover(small, {}, 0, small.length(), small.length(), radius),
                "invalid radius certified progress");
    require(!PrefixCapture::cover(small, {}, 0, 0, small.length(), 1),
            "empty required prefix certified progress");
    require(!PrefixCapture::cover(small, {}, -1, small.length(), small.length(), 1),
            "invalid begin certified progress");
    require(!PrefixCapture::cover(small,
                                  {std::numeric_limits<float>::infinity(), 0, 0},
                                  0,
                                  small.length(),
                                  small.length(),
                                  1),
            "nonfinite observation certified progress");
    // Boundary contact is not inflated into a proof by a hidden epsilon.
    require(!PrefixCapture::cover(small, {}, 0, small.length(), small.length(), .125F),
            "float evaluation error enlarged the waypoint ball");
    const int previous = std::fegetround();
    for (int modeValue : {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO}) {
        require(std::fesetround(modeValue) == 0, "rounding mode unavailable");
        const auto capture = PrefixCapture::cover(small, {}, 0, small.length(), small.length(), 1);
        const bool preserved = std::fegetround() == modeValue;
        std::fesetround(previous);
        require(!capture && preserved, "unsupported rounding mode certified or changed state");
    }
}
void interiorBulge() {
    auto curve = build({{1, 0, 0}, {1, .25F, 0}, {0, .25F, 0}}, SmoothingMode::cubicHermite);
    const Vec3 observed{0, .125F, 0};
    constexpr float radius = 1.01F;
    require(norm(curve.sampleSpan(0, 0)->position, observed) < double(radius)
                && norm(curve.sampleSpan(0, 1)->position, observed) < double(radius),
            "bulge fixture endpoints must be inside the user ball");
    bool exterior = false;
    for (unsigned i = 0; i <= 256; ++i)
        exterior |= norm(curve.sampleSpan(0, float(i) / 256)->position, observed) > double(radius);
    require(exterior, "bulge fixture lost its exterior polynomial interior");
    const float end = curve.sampleSpan(0, 1)->distance;
    require(!PrefixCapture::cover(curve, observed, 0, end, end, radius),
            "covered span endpoints consumed an exterior cubic bulge");
}
void observations() {
    auto curve =
        build({{}, {.25F, 0, .25F}, {.5F, 0, .5F}, {.515625F, 0, .4375F}, {2, 0, 2}, {4, 0, 3}},
              SmoothingMode::cubicHermite);
    const Vec3 observation{.4F, 0, .4F};
    const auto branch = motion_detail::projectTrajectoryBranch(curve, observation, 0, 4, .05F);
    require(branch && branch->blocked, "fold fixture did not block a branch");
    const auto virtualTarget = motion_detail::projectTrajectory(curve, observation, 0, 4, .05F);
    const auto observed =
        motion_detail::projectObservedTrajectory(curve, observation, 0, 4, .05F, .25F);
    require(virtualTarget && observed && *observed > *virtualTarget,
            "observed covered fold did not advance beyond virtual projection");
    const auto uncovered =
        motion_detail::projectObservedTrajectory(curve, observation, 0, 4, .05F, .001F);
    require(uncovered == virtualTarget, "failed proof changed nearest-branch projection");
}
} // namespace
int main() {
    try {
        for (auto mode : {SmoothingMode::linear,
                          SmoothingMode::cubicHermite,
                          SmoothingMode::centripetalCatmullRom,
                          SmoothingMode::naturalCubicSpline}) {
            refusals(mode);
            for (float scale : {.5F, 2.F})
                for (float origin : {0.F, 5000.F})
                    for (unsigned plane = 0; plane < 3; ++plane)
                        for (float sign : {-1.F, 1.F})
                            enclosed(mode, scale, origin, plane, sign);
        }
        interiorBulge();
        observations();
        std::cout
            << "prefix_hulls=96 refusals=4 observed_virtual_split=1 interior_bulge_refusal=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

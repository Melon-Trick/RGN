#pragma once

#include <rgn/framework/math/projected_line_separation.h>
#include <rgn/framework/math/timed_linear_separation.h>
#include <rgn/motion/constraints/separation_rounding.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/linear_separation.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace rgn::motion_detail {
using StationarySphereCenter = std::array<double, 3>;
/// Match the forecast's float physical centre before widening. A double add/subtract
/// round trip would certify a different chord at large world coordinates.
inline StationarySphereCenter stationarySphereCenter(Vec3 anchor, Vec3 offset) noexcept {
    const auto value = anchor + offset;
    return {
        static_cast<double>(value.x), static_cast<double>(value.y), static_cast<double>(value.z)};
}
inline float stationarySphereMagnitude(const StationarySphereCenter& value) noexcept {
    return Vec3{
        static_cast<float>(value[0]), static_cast<float>(value[1]), static_cast<float>(value[2])}
        .length();
}
/// Constant-sized pair certificate borrowing one immutable chord. Broad separation
/// proves safety; broad overlap proves nothing and requires the narrow primitive.
/// The caller owns admission, work accounting and cooperative checks before narrow().
struct StationarySpherePair {
    const StationarySphereCenter& from;
    const StationarySphereCenter& to;
    StationarySphereCenter obstacle;
    double radius;
    [[nodiscard]] bool broadSeparated() const noexcept {
        // Three structural axes: O(1) work/storage per pair. Over B observations the
        // owning pass remains O(B), with unchanged rounding and counted visits.
        // This skips a narrow primitive, not the outer traversal or terrain oracle.
        for (std::size_t axis = 0; axis < from.size(); ++axis)
            if (coordination_detail::separatedAxisIntervals(std::min(from[axis], to[axis]),
                                                            std::max(from[axis], to[axis]),
                                                            obstacle[axis],
                                                            obstacle[axis],
                                                            radius))
                return true;
        // The same complete radius and primitive centres feed this division-free
        // infinite-line bound. A positive proof skips only the narrow call;
        // uncertainty retains the exact predicate and the caller's touching rule.
        return framework_detail::separatedFromProjectedLine(from, to, obstacle, radius);
    }
    [[nodiscard]] bool narrowSeparated() const noexcept {
        // Unit affine parameter, not a time horizon. This consumer permits exact
        // touching, unlike closed reservation occupancy. Both use the same
        // primitive-input predicate; unsupported input cannot certify safety.
        const auto comparison = framework_detail::compareTimedLinearSeparation(
            {from, 0}, {to, 1}, {obstacle, 0}, {obstacle, 1}, radius);
        return comparison && *comparison >= 0;
    }
};
/// Swept conservative sphere against fixed spheres, independent of any host/domain.
/// Inputs must be finite and radii nonnegative; finite() screens integrator-centre overflow.
/// Each pair retains the native two reserves for forecast/observed float integration.
/// extraRadius is the certified curve-to-chord deviation, not a new clearance setting.
/// No allocation or callback; O(1) construction/pair work and O(1) local storage.
/// Pair views must not escape this chord. Larger passes, allocators, oracles, fitting
/// and routing keep their own costs. No concurrency or motion authority is implied.
class StationarySphereChord {
public:
    StationarySphereChord(Vec3 from, Vec3 to, Vec3 offset, float radius, double extraRadius = 0)
        : from_(stationarySphereCenter(from, offset)), to_(stationarySphereCenter(to, offset)),
          radius_(radius), extra_(extraRadius) {}
    [[nodiscard]] bool finite() const noexcept {
        return std::isfinite(stationarySphereMagnitude(from_))
               && std::isfinite(stationarySphereMagnitude(to_));
    }
    [[nodiscard]] StationarySpherePair
    pair(Vec3 anchor, Vec3 offset, float radius) const& noexcept {
        const auto other = stationarySphereCenter(anchor, offset);
        const double reserve =
            2.
            * static_cast<double>(separationRoundingMargin(
                std::max(stationarySphereMagnitude(from_), stationarySphereMagnitude(to_)),
                stationarySphereMagnitude(other)));
        return {from_,
                to_,
                other,
                static_cast<double>(radius_) + static_cast<double>(radius) + extra_ + reserve};
    }
    StationarySpherePair pair(Vec3, Vec3, float) const&& = delete;

private:
    StationarySphereCenter from_, to_;
    float radius_;
    double extra_;
};
} // namespace rgn::motion_detail

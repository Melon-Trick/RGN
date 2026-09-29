#include <beyond_the_stars/motion/constraints/velocity_projection.h>
#include <beyond_the_stars/motion/constraints/velocity_projection_internal.h>
#include <beyond_the_stars/navigation/foundation/static_algorithm_table.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <utility>

#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::motion_detail {
namespace {
using projection_detail::D3;
bool valid(std::span<const VelocityBall> balls, std::span<const VelocityHalfSpace> planes) {
    for (const auto& b : balls)
        if (!b.center.finite() || !std::isfinite(b.radius) || b.radius < 0)
            return false;
    for (const auto& p : planes)
        if (!p.normal.finite() || !std::isfinite(p.minimum) || !(D3(p.normal).length() > 0))
            return false;
    return true;
}
} // namespace
bool permitsVelocity(Vec3 velocity,
                     std::span<const VelocityBall> balls,
                     std::span<const VelocityHalfSpace> planes) noexcept {
    if (!velocity.finite() || !valid(balls, planes))
        return false;
    const D3 v(velocity);
    for (const auto& b : balls)
        if ((v - D3(b.center)).length() > b.radius)
            return false;
    for (const auto& p : planes)
        if (v.dot(D3(p.normal)) < p.minimum)
            return false;
    return true;
}
VelocityProjectionResult projectVelocity(Vec3 preferred,
                                         std::span<const VelocityBall> balls,
                                         std::span<const VelocityHalfSpace> planes,
                                         const VelocityProjectionSettings& settings) {
    VelocityProjectionResult out;
    if (!preferred.finite() || !settings.maximumIterations || !std::isfinite(settings.inwardMargin)
        || settings.inwardMargin < 0 || !valid(balls, planes)
        || balls.size() > std::numeric_limits<std::size_t>::max() - planes.size())
        return out;
    static constexpr foundation_detail::StaticAlgorithmTable entries{
        std::array{std::pair{VelocityProjectionAlgorithm::dykstra, &projection_detail::dykstra},
                   std::pair{VelocityProjectionAlgorithm::alternatingPairs,
                             &projection_detail::alternatingPairs}}};
    const auto* run = entries.find(settings.algorithm);
    if (!run)
        return out;
    if (settings.inwardMargin == 0 && permitsVelocity(preferred, balls, planes)) {
        out.status = VelocityProjectionStatus::success;
        out.velocity = preferred;
        return out;
    }
    return (*run)(preferred, balls, planes, settings);
}
} // namespace beyond_the_stars::motion_detail

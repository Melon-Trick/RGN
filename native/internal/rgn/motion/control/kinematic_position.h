#pragma once
#include <rgn/framework/math/binary32_affine_rounding.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn {
/// The shared semi-implicit position update. Velocity is the physical integrator state;
/// rounding a world coordinate does not change that velocity or its acceleration.
inline Vec3 integrateKinematicPosition(Vec3 position, Vec3 velocity, float timeStep) noexcept {
    const auto displacement = velocity * timeStep;
    return position + displacement;
}
/// Lift only a nonzero intent lost by world-coordinate quantization, within the original
/// speed cap. The actual response still requires the ordinary dynamics and swept certificate.
inline Vec3 representableProgressVelocity(Vec3 position,
                                          Vec3 requested,
                                          float maximumSpeed,
                                          float timeStep) noexcept {
    if (!std::isfinite(timeStep) || !std::isfinite(maximumSpeed) || !(timeStep > 0)
        || !(maximumSpeed > 0) || !position.finite() || !requested.finite()
        || integrateKinematicPosition(position, requested, timeStep) != position)
        return requested;
    const double speed = std::hypot(double(requested.x), double(requested.y), double(requested.z));
    if (!(speed > 0))
        return requested;
    const auto threshold = [timeStep](float origin, float component) {
        if (component == 0)
            return std::numeric_limits<double>::infinity();
        const float toward = component > 0 ? std::numeric_limits<float>::infinity()
                                           : -std::numeric_limits<float>::infinity();
        const double gap = std::abs(double(std::nextafter(origin, toward)) - double(origin));
        return gap / (2 * std::abs(double(component) * double(timeStep)));
    };
    const double minimum = std::min({threshold(position.x, requested.x),
                                     threshold(position.y, requested.y),
                                     threshold(position.z, requested.z)});
    const double maximum = double(maximumSpeed) / speed;
    if (!std::isfinite(minimum) || minimum >= maximum
        || minimum > double(std::numeric_limits<float>::max()))
        return requested;
    float factor = std::nextafter(static_cast<float>(std::max(1., minimum)),
                                  std::numeric_limits<float>::infinity());
    if (!std::isfinite(factor))
        return requested;
    for (unsigned attempt = 0; attempt < 8; ++attempt) {
        const auto candidate = requested * factor;
        if (!candidate.finite())
            return requested;
        if (std::hypot(double(candidate.x), double(candidate.y), double(candidate.z))
            > double(maximumSpeed))
            return requested;
        if (integrateKinematicPosition(position, candidate, timeStep) != position)
            return candidate;
        factor = std::nextafter(factor, std::numeric_limits<float>::infinity());
    }
    return requested;
}
/// Requires the exact published integration result, then bounds its two float roundings
/// against the widened ideal. This is not a geometric tolerance for arbitrary endpoints.
inline bool
permitsKinematicPosition(Vec3 position, Vec3 velocity, float timeStep, Vec3 next) noexcept {
    if (!position.finite() || !velocity.finite() || !next.finite() || !std::isfinite(timeStep)
        || timeStep <= 0 || next != integrateKinematicPosition(position, velocity, timeStep))
        return false;
    const auto bounded = [timeStep](float from, float speed, float to) {
        const float displacement = speed * timeStep;
        const double idealDisplacement = double(speed) * double(timeStep);
        const double ideal = double(from) + idealDisplacement;
        const double gap = std::max(
            double(std::nextafter(to, std::numeric_limits<float>::infinity())) - double(to),
            double(to) - double(std::nextafter(to, -std::numeric_limits<float>::infinity())));
        const double bound = std::abs(double(displacement) - idealDisplacement) + .5 * gap;
        // The rounded binary64 ideal may overestimate the error at an exact
        // binary32 midpoint. Preserve the usual fast test; on refusal certify
        // the SAME two-rounding inequality from the original primitive values.
        // No geometric epsilon or endpoint repair is introduced. The outer
        // published-integration identity remains mandatory. The fallback has
        // fixed IEEE-bounded O(W) time/stack (W=19), no retained memory/allocation,
        // callbacks or mode mutation; see the math contract for its degree bound.
        return std::abs(double(to) - ideal) <= bound
               || framework_detail::withinBinary32AffineRoundingBound(
                   from, speed, timeStep, displacement, to, .5 * gap);
    };
    return bounded(position.x, velocity.x, next.x) && bounded(position.y, velocity.y, next.y)
           && bounded(position.z, velocity.z, next.z);
}
} // namespace rgn

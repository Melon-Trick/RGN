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
namespace motion_detail {
/// Scalar phase of the common lift: validated finite values, positive step, and
/// lost implies a nonzero component. IEEE binary32 round-to-nearest/gradual-underflow
/// semantics are the same as the position contract below. The addition needs half
/// its directional ULP; the preceding float multiplication also needs a nonzero
/// displacement quantum. Half a subnormal quantum is not representable: repeatedly
/// nudging the scale can leave the velocity on the same float and still multiply to
/// zero. Use the format's minimum displacement, never a metric tolerance or more work.
/// Pure O(1) arithmetic/stack, no allocation, callbacks or retained state.
inline double
coordinateProgressScale(float origin, float component, float step, bool lost) noexcept {
    if (!lost)
        return std::numeric_limits<double>::infinity();
    const float toward = std::copysign(std::numeric_limits<float>::infinity(), component);
    const double gap = std::abs(double(std::nextafter(origin, toward)) - double(origin));
    const double displacement =
        std::max(.5 * gap, double(std::numeric_limits<float>::denorm_min()));
    return displacement / std::abs(double(component) * double(step));
}
/// Cartesian endpoint proposal after dynamics filtering, not a ray-preserving
/// preference. Valid finite inputs and positive step are required. Lift only a
/// nonzero component that was rounded away AND points toward the selected target.
/// One adjacent position quantum avoids the multiplication/addition midpoint;
/// other components, zero intents and motion away from the target stay unchanged.
/// No pose is snapped. This may alter bearing and physical derivatives, so facing
/// constrained/stopping consumers must not use it; the caller must independently
/// admit the original route speed, actual V/A/J and swept-support certificate.
/// O(D)=O(1) arithmetic/stack for D=3, no allocation/retention/callback. This is a
/// numerical proposal, not a progress/feasibility certificate or a CPU improvement.
inline Vec3 representableTargetVelocity(Vec3 position, Vec3 velocity, Vec3 target, float step) {
    const auto next = integrateKinematicPosition(position, velocity, step);
    const auto component = [step](float from, float requested, float to, float integrated) {
        if (requested == 0 || integrated != from || to == from || (to > from) != (requested > 0))
            return requested;
        const double displacement = double(std::nextafter(from, to)) - double(from);
        const float lifted = static_cast<float>(displacement / double(step));
        return std::isfinite(lifted) && std::abs(lifted) > std::abs(requested) ? lifted : requested;
    };
    return {component(position.x, velocity.x, target.x, next.x),
            component(position.y, velocity.y, target.y, next.y),
            component(position.z, velocity.z, target.z, next.z)};
}
} // namespace motion_detail
/// Lift a nonzero intent component lost by world-coordinate quantization, within the original
/// speed cap. A changing coordinate does not prove that the other requested coordinates move:
/// a host may physically constrain that changing axis while a quantized tangent remains stuck.
/// A common positive factor preserves the requested ray before float rounding; no axis is snapped,
/// no host/domain assumption is inferred, and the caller still certifies actual dynamics and sweep.
/// With D=3 coordinates and the existing R=8 bounded ULP attempts: O(D*R)=O(1) time,
/// O(D)=O(1) auxiliary storage, no allocation or retained state. Subnormal/cap-limited cases
/// may keep the original request; this is not an unconditional progress guarantee. Oracle,
/// shaping, allocation/callback and reclamation costs remain with the caller; no CPU gain claimed.
inline Vec3 representableProgressVelocity(Vec3 position,
                                          Vec3 requested,
                                          float maximumSpeed,
                                          float timeStep) noexcept {
    if (!std::isfinite(timeStep) || !std::isfinite(maximumSpeed) || !(timeStep > 0)
        || !(maximumSpeed > 0) || !position.finite() || !requested.finite())
        return requested;
    const auto nominal = integrateKinematicPosition(position, requested, timeStep);
    if (!nominal.finite())
        return requested;
    const bool lostX = requested.x != 0 && nominal.x == position.x;
    const bool lostY = requested.y != 0 && nominal.y == position.y;
    const bool lostZ = requested.z != 0 && nominal.z == position.z;
    if (!lostX && !lostY && !lostZ)
        return requested;
    const double speed = std::hypot(double(requested.x), double(requested.y), double(requested.z));
    if (!(speed > 0))
        return requested;
    const double minimum = std::min(
        {motion_detail::coordinateProgressScale(position.x, requested.x, timeStep, lostX),
         motion_detail::coordinateProgressScale(position.y, requested.y, timeStep, lostY),
         motion_detail::coordinateProgressScale(position.z, requested.z, timeStep, lostZ)});
    const double maximum = double(maximumSpeed) / speed;
    if (!std::isfinite(minimum) || minimum >= maximum
        || minimum > double(std::numeric_limits<float>::max()))
        return requested;
    float factor = std::nextafter(static_cast<float>(std::max(1., minimum)),
                                  std::numeric_limits<float>::infinity());
    if (!std::isfinite(factor))
        return requested;
    // Preserve the original bounded local arithmetic work; exhausting these adjacent
    // scale values keeps the original request, without claiming a progress certificate.
    constexpr unsigned maximumScaleRefinements = 8;
    for (unsigned attempt = 0; attempt < maximumScaleRefinements; ++attempt) {
        const auto candidate = requested * factor;
        if (!candidate.finite())
            return requested;
        if (std::hypot(double(candidate.x), double(candidate.y), double(candidate.z))
            > double(maximumSpeed))
            return requested;
        const auto next = integrateKinematicPosition(position, candidate, timeStep);
        if ((lostX && next.x != position.x) || (lostY && next.y != position.y)
            || (lostZ && next.z != position.z))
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

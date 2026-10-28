#pragma once
#include <rgn/motion/constraints/float_lattice.h>
#include <rgn/motion/constraints/velocity_projection.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>
namespace rgn::motion_detail {
/// One step of the same maximal-jerk decay used by the discrete continuation certificate.
inline Vec3 brakingVelocity(Vec3 velocity, Vec3 acceleration, float maximumJerk, float step) {
    const double magnitude = std::hypot(static_cast<double>(acceleration.x),
                                        static_cast<double>(acceleration.y),
                                        static_cast<double>(acceleration.z));
    const float decay =
        magnitude > 0
            ? static_cast<float>(std::max(
                  0.,
                  1. - static_cast<double>(maximumJerk) * static_cast<double>(step) / magnitude))
            : 0.F;
    return velocity + acceleration * (decay * step);
}
/// Minimum-norm point of the one-tick jerk sphere, as a proposal only. Form its
/// centre in double: rounding velocity + acceleration*dt to Vec3 can erase a
/// thin overlap with the speed sphere. Radial acceleration decay is a different
/// point and may lie many float ULPs away even when a representable overlap exists.
/// Valid finite observations, nonnegative jerk and positive dt are required.
/// O(1) time/stack, no allocation, callback or retained state. Conversion back to
/// float grants nothing: the caller must recertify speed, actual derivatives and
/// the continuation under the original physical bounds.
inline Vec3
minimumNormJerkProposal(Vec3 velocity, Vec3 acceleration, float maximumJerk, float step) {
    const double x = double(velocity.x) + double(acceleration.x) * double(step);
    const double y = double(velocity.y) + double(acceleration.y) * double(step);
    const double z = double(velocity.z) + double(acceleration.z) * double(step);
    const double radius = double(maximumJerk) * double(step) * double(step);
    const double magnitude = std::hypot(x, y, z);
    const double fraction = magnitude > radius ? 1. - radius / magnitude : 0.;
    return {static_cast<float>(x * fraction),
            static_cast<float>(y * fraction),
            static_cast<float>(z * fraction)};
}
/// Conservative continuation envelope. The acceleration sphere uses min(acceleration,braking),
/// so geometric decay of the next acceleration stays valid when its sign relative to velocity
/// changes. Validated finite nonnegative limits and positive step are required by the caller.
inline std::array<VelocityBall, 4> kinematicVelocityBalls(Vec3 velocity,
                                                          Vec3 acceleration,
                                                          float maximumSpeed,
                                                          float maximumAcceleration,
                                                          float maximumDeceleration,
                                                          float maximumJerk,
                                                          float step) {
    const double dt = static_cast<double>(step);
    const auto jerkCentre = velocity + acceleration * step;
    const double horizon =
        maximumJerk > 0
            ? std::max(dt,
                       static_cast<double>(std::max(maximumAcceleration, maximumDeceleration))
                           / static_cast<double>(maximumJerk))
            : std::numeric_limits<double>::infinity();
    const double fraction = dt / horizon;
    return {
        VelocityBall{{}, static_cast<double>(maximumSpeed)},
        VelocityBall{velocity,
                     static_cast<double>(std::min(maximumAcceleration, maximumDeceleration)) * dt},
        VelocityBall{jerkCentre, static_cast<double>(maximumJerk) * dt * dt},
        VelocityBall{velocity * static_cast<float>(1. - fraction),
                     static_cast<double>(maximumSpeed) * fraction}};
}
namespace kinematic_lattice_detail {
/// Geometric proposal only: keep the jerk centre's sum in double, rather than
/// erasing a thin intersection by rounding velocity + acceleration*dt to Vec3.
/// The caller's certificate still evaluates the actual float derivatives.
struct Spheres {
    std::array<std::array<double, 3>, 3> centres;
    std::array<double, 3> radii;

    std::optional<std::pair<double, double>> slice(const std::array<float, 3>& fixed,
                                                  std::size_t free) const {
        const auto u = (free + 1) % 3, w = (free + 2) % 3;
        double low = -std::numeric_limits<double>::infinity();
        double high = std::numeric_limits<double>::infinity();
        for (std::size_t ball = 0; ball < radii.size(); ++ball) {
            const double du = double(fixed[u]) - centres[ball][u];
            const double dw = double(fixed[w]) - centres[ball][w];
            const double residual = radii[ball] * radii[ball] - du * du - dw * dw;
            if (residual < 0 || !std::isfinite(residual))
                return std::nullopt;
            const double half = std::sqrt(residual);
            low = std::max(low, centres[ball][free] - half);
            high = std::min(high, centres[ball][free] + half);
        }
        return low <= high ? std::optional{std::pair{low, high}} : std::nullopt;
    }
};
template <std::size_t Count, FloatLatticeCertificate Certificate>
bool visitSlice(const Spheres& spheres,
                const std::array<std::array<float, Count>, 3>& coordinates,
                const std::array<float, 3>& origin,
                std::size_t free,
                Certificate& certificate) {
    const auto u = (free + 1) % 3, w = (free + 2) % 3;
    for (float first : coordinates[u])
        for (float second : coordinates[w]) {
            auto point = origin;
            point[u] = first;
            point[w] = second;
            const auto interval = spheres.slice(point, free);
            if (!interval)
                continue;
            for (double value : {interval->first, interval->second,
                                 (interval->first + interval->second) * .5}) {
                point[free] = static_cast<float>(value);
                const Vec3 candidate{point[0], point[1], point[2]};
                if (candidate.finite() && certificate(candidate))
                    return true;
            }
        }
    return false;
}
} // namespace kinematic_lattice_detail

/// Construct coupled float candidates instead of independently shifting all
/// components by one metric quantum. For each free axis, fix the other two to
/// neighbours of origin, intersect their speed/acceleration/jerk sphere slices,
/// and round both endpoints and the midpoint. Every candidate needs the borrowed
/// certificate: inversion/rounding is approximate, and neither an empty slice
/// nor exhaustion proves that the observed state has no feasible continuation.
/// Sphere radii come from the shared owner above; its fourth conservative sphere
/// is not part of immediate dynamics. The certificate owns continuation validity.
///
/// For E=Extent, n=2E+1: three rows cost O(nE) adjacent-float work, 3*n^2
/// constant-size slices and at most 9*n^2 certificate calls cost O(n^2+nE)
/// excluding callbacks. Auxiliary storage is 3*n floats plus O(1) scalars, O(n);
/// no heap allocation or retained storage. At the existing E=4 this is 729
/// callbacks and 108 row bytes, replacing the previous metric stencil's 729
/// callbacks; the earlier per-component stencil is unchanged. This changes
/// proposal construction, not the physical limits or the projector's budget.
/// No runtime speedup is assumed. Stable float arithmetic is required; callback
/// allocation/reentrancy/exception and reclamation costs are excluded. Calls are
/// synchronous, no callable/state is retained, and the first success/throw exits.
template <int Extent, FloatLatticeCertificate Certificate>
bool visitKinematicVelocityLattice(Vec3 origin, Vec3 velocity, Vec3 acceleration,
                                   float maximumSpeed, float maximumAcceleration,
                                   float maximumDeceleration, float maximumJerk,
                                   float step, Certificate&& certificate) {
    static_assert(Extent >= 0 && Extent <= (std::numeric_limits<int>::max() - 1) / 2);
    if (!origin.finite() || !velocity.finite() || !acceleration.finite()
        || !std::isfinite(maximumSpeed) || maximumSpeed < 0
        || !std::isfinite(maximumAcceleration) || maximumAcceleration < 0
        || !std::isfinite(maximumDeceleration) || maximumDeceleration < 0
        || !std::isfinite(maximumJerk) || maximumJerk < 0 || !std::isfinite(step) || step <= 0)
        return false;
    const auto balls = kinematicVelocityBalls(velocity, acceleration, maximumSpeed,
                                               maximumAcceleration, maximumDeceleration,
                                               maximumJerk, step);
    const std::array<double, 3> v{static_cast<double>(velocity.x),
                                 static_cast<double>(velocity.y),
                                 static_cast<double>(velocity.z)};
    const std::array<double, 3> a{static_cast<double>(acceleration.x),
                                 static_cast<double>(acceleration.y),
                                 static_cast<double>(acceleration.z)};
    const kinematic_lattice_detail::Spheres spheres{
        {std::array<double, 3>{}, v,
         {v[0] + a[0] * double(step), v[1] + a[1] * double(step), v[2] + a[2] * double(step)}},
        {balls[0].radius, balls[1].radius, balls[2].radius}};
    constexpr std::size_t count = 2 * static_cast<std::size_t>(Extent) + 1;
    std::array<std::array<float, count>, 3> coordinates;
    const std::array<float, 3> point{origin.x, origin.y, origin.z};
    for (std::size_t axis = 0; axis < point.size(); ++axis)
        for (std::size_t index = 0; index < count; ++index) {
            const int offset = (index % 2 ? -1 : 1) * static_cast<int>((index + 1) / 2);
            coordinates[axis][index] = adjacentCoordinate(point[axis], offset);
        }
    for (std::size_t free = 0; free < point.size(); ++free)
        if (kinematic_lattice_detail::visitSlice(spheres, coordinates, point, free, certificate))
            return true;
    return false;
}
/// Recertifies the actual float update independently of rounded sphere centres.
inline bool permitsKinematicVelocity(Vec3 next,
                                     Vec3 velocity,
                                     Vec3 acceleration,
                                     float maximumSpeed,
                                     float maximumAcceleration,
                                     float maximumDeceleration,
                                     float maximumJerk,
                                     float step) noexcept {
    if (!next.finite() || !(step > 0))
        return false;
    const auto change = (next - velocity) / step;
    const auto jerk = (change - acceleration) / step;
    const auto limit = std::min(maximumDeceleration, maximumAcceleration);
    const auto magnitude = [](Vec3 value) {
        return std::hypot(static_cast<double>(value.x),
                          static_cast<double>(value.y),
                          static_cast<double>(value.z));
    };
    if (maximumJerk == 0)
        return change == Vec3{} && acceleration == Vec3{}
               && magnitude(next) <= static_cast<double>(maximumSpeed);
    const double accelerationMagnitude = magnitude(change);
    if (!change.finite() || !jerk.finite() || accelerationMagnitude > static_cast<double>(limit)
        || magnitude(next) > static_cast<double>(maximumSpeed)
        || magnitude(jerk) > static_cast<double>(maximumJerk))
        return false;
    // Reduce the next acceleration by J*dt at each following step, then hold zero.
    // All resulting velocities lie on [next, endpoint]. Its endpoints therefore
    // certify the whole continuation, without reserving the maximum acceleration
    // when the actual acceleration is much smaller.
    const double changePerStep = static_cast<double>(maximumJerk) * static_cast<double>(step);
    const double steps = std::floor(accelerationMagnitude / changePerStep);
    if (!std::isfinite(steps))
        return false;
    const double horizon =
        accelerationMagnitude > 0
            ? static_cast<double>(step)
                  * (steps - (changePerStep / accelerationMagnitude) * steps * (steps + 1) * .5)
            : 0;
    const double future =
        std::hypot(static_cast<double>(next.x) + static_cast<double>(change.x) * horizon,
                   static_cast<double>(next.y) + static_cast<double>(change.y) * horizon,
                   static_cast<double>(next.z) + static_cast<double>(change.z) * horizon);
    return future <= static_cast<double>(maximumSpeed);
}
} // namespace rgn::motion_detail

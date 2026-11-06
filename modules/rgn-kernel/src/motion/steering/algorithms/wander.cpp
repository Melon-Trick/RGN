// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering.h>
#include "../detail/exploration_random.h"
#include <cmath>
#include <limits>
#include <numbers>

namespace rgn {
namespace {
constexpr double pi = std::numbers::pi_v<double>;

double unitDraw(SteeringExplorationSample sample, std::uint64_t displacement) noexcept {
    // The top 53 bits convert exactly to the uniform double grid in [0, 1).
    return static_cast<double>(
               steering_detail::explorationWord(sample.seed, sample.offset + displacement) >> 11)
           * 0x1.0p-53;
}
}

SteeringWanderResult proposeSteeringWander(Vec3 previousHeading,
                                           std::optional<Vec3> planeNormal,
                                           SteeringWanderSettings settings,
                                           SteeringExplorationSample sample,
                                           WorkBudget& work) noexcept {
    const auto fail = [&](SteeringStatus status) {
        return SteeringWanderResult{status, {}, sample.offset};
    };
    if (!std::isfinite(settings.speed) || settings.speed < 0 || !std::isfinite(settings.maximumTurn)
        || settings.maximumTurn < 0 || settings.maximumTurn > pi)
        return fail(SteeringStatus::invalidSettings);
    if (!previousHeading.finite())
        return fail(SteeringStatus::invalidInput);
    const auto heading = previousHeading.unit();
    if (!heading)
        return fail(SteeringStatus::undefinedDirection);
    const auto normal = planeNormal ? planeNormal->unit() : std::optional<Vec3>{};
    if (planeNormal && !normal)
        return fail(SteeringStatus::invalidInput);

    const auto& direction = *heading;
    const auto x = std::abs(direction.x), y = std::abs(direction.y), z = std::abs(direction.z);
    // The least aligned world axis yields a stable tangent in 3D.
    const auto reference = normal             ? *normal
                           : x <= y && x <= z ? Vec3{1, 0, 0}
                           : y <= z           ? Vec3{0, 1, 0}
                                              : Vec3{0, 0, 1};
    const auto tangent = cross(reference, direction).unit();
    if (!tangent)
        return fail(SteeringStatus::undefinedDirection);
    const std::uint64_t draws = normal ? 1 : 2;
    if (sample.offset > std::numeric_limits<std::uint64_t>::max() - draws)
        return fail(SteeringStatus::numericRange);
    if (!work.consume(draws))
        return fail(SteeringStatus::workLimit);

    // One arc or spherical cap, O(1) work and scratch, no allocation.
    // A bounded change of preference still requires physical phase admission.
    Vec3 turned;
    if (normal) {
        const auto angle = (2 * unitDraw(sample, 0) - 1) * settings.maximumTurn;
        turned = cross(*tangent, *normal) * std::cos(angle) + *tangent * std::sin(angle);
    } else {
        // Uniform solid angle, using a half-angle form for narrow cones.
        const auto halfSine = std::sin(settings.maximumTurn * .5) * std::sqrt(unitDraw(sample, 0));
        const auto polarCosine = 1 - 2 * halfSine * halfSine;
        const auto polarSine = 2 * halfSine * std::sqrt(1 - halfSine * halfSine);
        const auto azimuth = 2 * pi * unitDraw(sample, 1);
        const auto radial =
            *tangent * std::cos(azimuth) + cross(direction, *tangent) * std::sin(azimuth);
        turned = direction * polarCosine + radial * polarSine;
    }
    return {SteeringStatus::ready,
            SteeringDirectionTarget{turned, settings.speed},
            sample.offset + draws};
}
} // namespace rgn

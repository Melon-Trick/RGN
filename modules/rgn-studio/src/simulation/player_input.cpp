// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "player_input.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace rgn::studio::simulation {
namespace {
struct Axes {
    int longitudinal, lateral;
    double scale;
};
constexpr double diagonal = 1 / std::numbers::sqrt2;
constexpr std::array directions{
    Axes{1, 0, 1},
    Axes{0, 1, 1},
    Axes{-1, 0, 1},
    Axes{0, -1, 1},
    Axes{1, 1, diagonal},
    Axes{-1, 1, diagonal},
    Axes{-1, -1, diagonal},
    Axes{1, -1, diagonal},
};

std::optional<Vec3> planarUnit(Vec3 direction, Vec3 up, double minimumFraction) noexcept {
    const auto unit = direction.unit();
    if (!unit)
        return {};
    const auto planar = cross(up, cross(*unit, up));
    if (planar.length() < minimumFraction)
        return {};
    return planar.unit();
}
std::optional<PlayerKey> keyFor(int axis, PlayerKey positive, PlayerKey negative) noexcept {
    if (axis == 0)
        return {};
    return axis > 0 ? positive : negative;
}
double axisFor(std::optional<PlayerKey> key, PlayerKey positive, PlayerKey negative) noexcept {
    if (key == positive)
        return 1;
    if (key == negative)
        return -1;
    return 0;
}
} // namespace

bool PlayerInputSettings::valid() const noexcept {
    const std::array keys{bindings.forward, bindings.right, bindings.backward, bindings.left};
    return up.unit().has_value() && minimumPlanarFraction > 0 && minimumPlanarFraction <= 1
           && tieTolerance >= 0 && tieTolerance < 1 && maximumAxisError >= 0 && maximumAxisError < 1
           && (directions == PlayerDirections::cardinal
               || directions == PlayerDirections::cardinalAndDiagonal)
           && std::ranges::all_of(
               keys, [&](PlayerKey key) { return std::ranges::count(keys, key) == 1; });
}

PlayerInputResult PlanarPlayerInput::resolve(Vec3 desired,
                                             const MovementObservation& observed) const noexcept {
    if (!settings_.valid())
        return {PlayerInputStatus::invalidSettings};
    if (!view_ || !view_->source.identity || !view_->source.revision || !view_->version
        || view_->body.value != observed.body.value || view_->source != observed.source
        || view_->version != observed.version)
        return {PlayerInputStatus::staleView};
    const auto up = *settings_.up.unit();
    const auto forward = planarUnit(view_->forward, up, settings_.minimumPlanarFraction);
    if (!forward)
        return {PlayerInputStatus::invalidView};
    if (!desired.finite())
        return {PlayerInputStatus::invalidInput};
    const auto target = planarUnit(desired, up, settings_.minimumPlanarFraction);
    if (!target)
        return {PlayerInputStatus::neutral};
    const auto right = cross(*forward, up);
    const auto longitudinal = dot(*target, *forward), lateral = dot(*target, right);

    // At most eight unit actions, independent of the scene size. O(1) time,
    // scratch and retained state, no heap. Excludes host validation/application.
    const auto count = settings_.directions == PlayerDirections::cardinal ? 4 : directions.size();
    const auto score = [&](Axes axes) {
        return (longitudinal * axes.longitudinal + lateral * axes.lateral) * axes.scale;
    };
    double best = -1;
    for (std::size_t i = 0; i < count; ++i)
        best = std::max(best, score(directions[i]));
    const auto& binding = settings_.bindings;
    for (std::size_t i = 0; i < count; ++i) {
        const auto axes = directions[i];
        if (best - score(axes) > settings_.tieTolerance)
            continue;
        const PlayerKeys keys{keyFor(axes.longitudinal, binding.forward, binding.backward),
                              keyFor(axes.lateral, binding.right, binding.left)};
        const auto direction =
            *forward * axisFor(keys.longitudinal, binding.forward, binding.backward)
            + right * axisFor(keys.lateral, binding.right, binding.left);
        return {PlayerInputStatus::ready, keys, direction * axes.scale};
    }
    return {PlayerInputStatus::invalidInput};
}
} // namespace rgn::studio::simulation

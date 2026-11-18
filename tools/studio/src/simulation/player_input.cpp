// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "player_input.h"
#include <rgn/world/planar_controls.h>
#include <algorithm>
#include <array>

namespace rgn::studio::simulation {
namespace {
PlanarControlSettings planarSettings(const PlayerInputSettings& settings) noexcept {
    return {settings.up,
            settings.minimumPlanarFraction,
            settings.tieTolerance,
            settings.directions == PlayerDirections::cardinalAndDiagonal};
}
std::optional<PlayerKey> keyFor(int axis, PlayerKey positive, PlayerKey negative) noexcept {
    if (axis == 0)
        return {};
    return axis > 0 ? positive : negative;
}
int axisFor(std::optional<PlayerKey> key, PlayerKey positive, PlayerKey negative) noexcept {
    if (key == positive)
        return 1;
    if (key == negative)
        return -1;
    return 0;
}
} // namespace

bool PlayerInputSettings::valid() const noexcept {
    const std::array keys{bindings.forward, bindings.right, bindings.backward, bindings.left};
    return planarSettings(*this).valid() && maximumAxisError >= 0 && maximumAxisError < 1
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
    const auto selection = selectPlanarControls(desired, view_->forward, planarSettings(settings_));
    switch (selection.status) {
        case PlanarControlStatus::neutral:
            return {PlayerInputStatus::neutral};
        case PlanarControlStatus::invalidView:
            return {PlayerInputStatus::invalidView};
        case PlanarControlStatus::invalidInput:
            return {PlayerInputStatus::invalidInput};
        case PlanarControlStatus::invalidSettings:
            return {PlayerInputStatus::invalidSettings};
        case PlanarControlStatus::ready:
            break;
    }
    const auto& binding = settings_.bindings;
    const PlayerKeys keys{keyFor(selection.axes.longitudinal, binding.forward, binding.backward),
                          keyFor(selection.axes.lateral, binding.right, binding.left)};
    return {
        PlayerInputStatus::ready,
        keys,
        selection.frame.direction({axisFor(keys.longitudinal, binding.forward, binding.backward),
                                   axisFor(keys.lateral, binding.right, binding.left)})};
}
} // namespace rgn::studio::simulation

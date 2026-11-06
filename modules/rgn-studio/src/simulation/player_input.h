// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>

namespace rgn::studio::simulation {
enum class PlayerDirections {
    cardinal,
    cardinalAndDiagonal
};
enum class PlayerInputStatus {
    ready,
    neutral,
    staleView,
    invalidView,
    invalidInput,
    invalidSettings
};
using PlayerKey = std::uint32_t;
struct PlayerBindings {
    PlayerKey forward, right, backward, left;
};
struct PlayerKeys {
    std::optional<PlayerKey> longitudinal, lateral;
    friend bool operator==(const PlayerKeys&, const PlayerKeys&) = default;
};
struct PlayerInputSettings {
    Vec3 up;
    PlayerBindings bindings;
    PlayerDirections directions;
    double minimumPlanarFraction, tieTolerance, maximumAxisError;
    [[nodiscard]] bool valid() const noexcept;
};
struct PlayerView {
    MovementBody body;
    SourceRevision source;
    std::uint64_t version;
    Vec3 forward;
};
struct PlayerInputResult {
    PlayerInputStatus status;
    PlayerKeys keys{};
    Vec3 direction{};
};

// Owner-thread input mapping. The host publishes the effective view for each
// observed body version. A selection is valid for one interval and holds no key.
class PlanarPlayerInput {
public:
    explicit PlanarPlayerInput(PlayerInputSettings settings) noexcept : settings_(settings) {}
    void publishView(std::optional<PlayerView> view) noexcept {
        view_ = view;
    }
    [[nodiscard]] const PlayerInputSettings& settings() const noexcept {
        return settings_;
    }
    [[nodiscard]] PlayerInputResult resolve(Vec3 desired,
                                            const MovementObservation&) const noexcept;

private:
    PlayerInputSettings settings_;
    std::optional<PlayerView> view_;
};
} // namespace rgn::studio::simulation

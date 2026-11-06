// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>

namespace rgn {
class AvoidancePopulation;

struct FlockInfluence {
    double radius, weight; // World length and dimensionless weight. Zero weight disables the term.
};
struct FlockSettings {
    FlockInfluence separation, cohesion, alignment;
    double separationSpeed, cohesionSpeed; // World length per time unit.
};
struct FlockMembership {
    SourceRevision population;
    // One host group ID per observation index in this revision. Zero is unassigned.
    std::span<const std::uint64_t> groups;
};
struct FlockPreferences {
    std::optional<Vec3> separation, cohesion, alignment, velocity;
};
struct FlockResult {
    NeighborStatus status;
    std::optional<FlockPreferences> preferences;
    std::size_t candidates;
    std::uint64_t work;
};
// Uses the prepared population's hull bound and exact self observation. The
// caller lends scratch and immutable group membership for this call. The
// output capacity bounds all overlap candidates, including nonmembers.
// Velocity is an optional preference for MOVE_VELOCITY. The full population
// remains available for avoidance and physical admission.
[[nodiscard]] FlockResult evaluateFlock(const AvoidancePopulation&,
                                        std::size_t selfIndex,
                                        const MovementObservation&,
                                        SourceRevision frame,
                                        FlockMembership,
                                        const FlockSettings&,
                                        std::span<std::size_t> scratch,
                                        WorkBudget&) noexcept;
} // namespace rgn

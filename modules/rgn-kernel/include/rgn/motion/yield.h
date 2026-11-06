// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>
#include <rgn/motion/steering.h>

namespace rgn {
enum class YieldMode {
    approach,
    giveWay,
    untilClear
};
enum class YieldAction {
    approach,
    giveWay,
    hold,
    resume
};
struct YieldDirective {
    SourceRevision interaction, population;
    MovementBody yielding, priority;
    Aabb conflict;
    YieldMode mode;
    bool released;                    // The interaction owner has released its priority claim.
    std::optional<Vec3> waitingPoint; // Required for approach and giveWay.
};
struct YieldObservation {
    const MovementObservation& self;
    std::size_t selfIndex;
    SourceRevision interaction;
    SteeringEpoch epoch;
};
struct YieldSettings {
    double holdRadius;       // World length. At least the configured ARRIVE radius.
    double clearanceHorizon; // Positive host time, within the population's horizon.
};
struct YieldPreference {
    YieldAction action;
    std::optional<SteeringComposition> steering; // Empty on resume.
    std::size_t possibleBlockers;
};
struct YieldResult {
    NeighborStatus status;
    std::optional<YieldPreference> preference;
};

// Evaluate only the current snapshot and interaction. Resume means the
// guidance can be considered again at a settled phase boundary. The caller
// still uses the same observation, population, authority and physical checks.
// The clearance horizon must cover the intended next phase.
[[nodiscard]] YieldResult evaluateYield(const AvoidancePopulation&,
                                        const YieldDirective&,
                                        const YieldObservation&,
                                        const YieldSettings&,
                                        WorkBudget&) noexcept;
} // namespace rgn

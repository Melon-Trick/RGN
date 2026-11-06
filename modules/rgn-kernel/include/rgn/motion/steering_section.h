// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/passing_side.h>

namespace rgn {
struct SteeringLaneSection {
    SideGuide guide;
    double length; // Positive length along the unit forward axis from origin.
};
struct SteeringCorridorSection {
    Aabb bounds;
    Vec3 target; // Host-selected reference point, such as a corner in the overlap.
    SteeringEpoch epoch;
    SourceRevision revision;
};
struct SteeringSectionPreference {
    SteeringTargetObservation target;
    std::optional<SteeringPlaneRequest> normal;

    // The composition borrows its dated target through evaluation only.
    [[nodiscard]] SteeringComposition composition() const& noexcept {
        return {.target = target.view(), .linear = steeringAlgorithms::arrive, .normal = normal};
    }
    SteeringComposition composition() const&& = delete;
};
struct SteeringSectionResult {
    SteeringStatus status;
    std::optional<SteeringSectionPreference> preference;
};

// The caller supplies an observed reference position at the exact expected
// epoch and a positive look-ahead in world units. Results are local preferences
// and must be resolved anew at a phase boundary. No guide history is retained.
[[nodiscard]] SteeringSectionResult followSteeringLane(const SteeringLaneSection&,
                                                       SteeringGuideEpoch,
                                                       Vec3 position,
                                                       double lookAhead,
                                                       WorkBudget&) noexcept;
[[nodiscard]] SteeringSectionResult centerSteeringLane(const SteeringLaneSection&,
                                                       SteeringGuideEpoch,
                                                       Vec3 position,
                                                       double lookAhead,
                                                       WorkBudget&) noexcept;
// Bounds are a closed world-space section. Preference checks the reference
// points only. The host must validate whole-body inclusion through the phase
// and fallback, and preserve the prior protection during a section handoff.
[[nodiscard]] SteeringSectionResult followSteeringCorridor(const SteeringCorridorSection&,
                                                           SteeringGuideEpoch,
                                                           Vec3 position,
                                                           double lookAhead,
                                                           WorkBudget&) noexcept;
} // namespace rgn

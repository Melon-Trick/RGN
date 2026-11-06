// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>
#include <rgn/motion/passing_side.h>

namespace rgn {
struct TrafficObservation {
    const MovementObservation& self;
    std::size_t selfIndex;
    SourceRevision population;
    SteeringGuideEpoch guide;
};
struct OvertakeSettings {
    double cruiseSpeed, minimumSpeedAdvantage, returnGap;
    PassingSideSettings passing;
};
struct MergeOpening {
    std::size_t front, rear; // Snapshot indices assigned by the host.
};
struct MergeSettings {
    double minimumGap, maximumSpeed, speedTolerance, horizon;
};
enum class TrafficStage {
    shiftToPass,
    pass,
    returnToLane,
    matchFlow,
    joinFlow
};
struct TrafficPreference {
    TrafficStage stage;
    SteeringDriveRequest drive;
    std::optional<SteeringPlaneRequest> normal;

    [[nodiscard]] SteeringComposition composition() const noexcept {
        return {.normal = normal, .drive = drive};
    }
};
struct TrafficResult {
    SteeringStatus status;
    // Ready without a preference means there is no usable maneuver now.
    std::optional<TrafficPreference> preference;
};

// Distances and speeds use the observation's units. One dated suggestion
// per call. The caller controls intent and re-evaluates roles at each phase.
// Use the complete population and the usual physics/avoidance admission
// and fallback. Local gaps do not grant exclusive use of the destination.
[[nodiscard]] TrafficResult evaluateOvertake(const AvoidancePopulation&,
                                             const SideGuide&,
                                             const TrafficObservation&,
                                             std::size_t slower,
                                             SteeringSide,
                                             const OvertakeSettings&,
                                             WorkBudget&) noexcept;
// Both opening ends are required. The longitudinal estimate assumes constant
// velocities over the configured horizon and includes the observed envelopes.
// The caller bounds the next phase by that horizon.
[[nodiscard]] TrafficResult evaluateMerge(const AvoidancePopulation&,
                                          const SideGuide&,
                                          const TrafficObservation&,
                                          MergeOpening,
                                          const MergeSettings&,
                                          WorkBudget&) noexcept;
} // namespace rgn

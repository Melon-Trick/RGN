// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn {
enum class SteeringSide {
    left,
    right
};
struct SideGuide {
    const SteeringFrameObservation& frame;
    // Allowed reference positions along the guide's left axis in world units.
    double minimumOffset, maximumOffset;
};
struct SteeringGuideEpoch {
    SteeringEpoch steering;
    SourceRevision guide;
};
using SideGuideEpoch = SteeringGuideEpoch;
struct PassingSample {
    const MovementObservation& body;
    // The host supplies conservative observed envelopes in the guide's frame.
    Aabb bodyEnvelope, obstacleEnvelope;
    SteeringEpoch epoch;
};
struct PassingSideSettings {
    double minimumOffset, clearance; // Positive minimum offset and nonnegative clearance.
};
struct SidePreferenceResult {
    SteeringStatus status;
    std::optional<SteeringPlaneRequest> normal;
};

// Compose the result in SteeringComposition::normal. The same guide epoch is
// used for this phase; resolve again at a new boundary. The lateral preference
// preserves the base translation in the plane before common regulation.
[[nodiscard]] SidePreferenceResult resolveKeepSide(
    const SideGuide&, SideGuideEpoch, SteeringSide, double offset, WorkBudget&) noexcept;
[[nodiscard]] SidePreferenceResult resolvePassingSide(const SideGuide&,
                                                      SideGuideEpoch,
                                                      SteeringSide,
                                                      const MovementObservation& current,
                                                      const PassingSample&,
                                                      PassingSideSettings,
                                                      WorkBudget&) noexcept;
} // namespace rgn

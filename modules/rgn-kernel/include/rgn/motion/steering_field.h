// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/passing_side.h>
#include <rgn/planning/destination_field.h>
#include <rgn/planning/movement_graph.h>

namespace rgn {
struct SteeringFieldObservation {
    const MovementObservation& body;
    SteeringGuideEpoch epoch;
};
struct SteeringVectorSample {
    SteeringFieldObservation observed;
    std::optional<Vec3> velocity; // Missing coverage differs from a literal zero.
};
struct SteeringFlowLocation {
    SteeringFieldObservation observed;
    SearchState state;
};
struct SteeringSurfaceSample {
    SteeringFieldObservation observed;
    MovementSupport support;
    Vec3 normal;
};
struct SteeringFieldResult {
    SteeringStatus status;
    std::optional<SteeringDriveRequest> drive;
};

// Observations are borrowed only during the call. Results own a dated
// velocity preference for the existing composition/physics pipeline.
[[nodiscard]] SteeringFieldResult followVectorField(const SteeringVectorSample&,
                                                    const SteeringFieldObservation& current,
                                                    WorkBudget&) noexcept;
[[nodiscard]] SteeringFieldResult followSurfaceFlow(const SteeringVectorSample&,
                                                    const SteeringSurfaceSample&,
                                                    const SteeringFieldObservation& current,
                                                    WorkBudget&) noexcept;

// The host maps the observation to a compatible graph location and profile.
// Original action displacement supplies a direction. A stationary non-goal
// action cannot be represented by translation steering. Root gives zero
// preference without reporting arrival. Actual body validation is separate.
[[nodiscard]] SteeringFieldResult followFlowField(const DestinationField&,
                                                  const MovementSearchGraph&,
                                                  const SteeringFlowLocation&,
                                                  const SteeringFieldObservation& current,
                                                  double speed,
                                                  WorkContext&);
} // namespace rgn

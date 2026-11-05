// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>
#include <rgn/movement/movement_sequence.h>

namespace rgn {
struct SteeringLocomotionInput {
    const MovementObservation& observation;
    const SteeringSettings& limits;
    const SteeringFacingObservation* facing;
    std::optional<Vec3> velocity, angularVelocity;
    double duration;
};
// Opt-in world capability for a bounded local phase. Frame, body definitions
// and capabilities are covered by the world revision. A selected axis supplies
// an end-of-phase velocity in world space; a missing axis stays host-defined.
// Read the initial full pose/rate from the observed state. Endpoint pose data
// and any model program storage are host-owned, revision-bound and bounded.
// Both callbacks are synchronous and read-only with respect to physical state.
// Never retain the inputs, trajectory or scratch. Charge all queries to work.
class SteeringMovementWorld : public MovementWorld {
public:
    virtual SourceRevision steeringFrame() const noexcept = 0;
    virtual MovementEndpointResult resolveSteering(const SteeringLocomotionInput&,
                                                   WorkContext&) = 0;
    // Full physical check for this phase, including the facing observation,
    // realized velocities/limits, contacts and the body's continuous oriented
    // sweep. The ordinary translation-only validation cannot stand in for it.
    virtual MovementBodyCheck validateSteering(const SteeringLocomotionInput&,
                                               const MovementCandidate&,
                                               MovementTrajectory&,
                                               WorkContext&) = 0;
};
struct SteeringExecutionBuild {
    MovementStatus status{MovementStatus::invalidSettings};
    MovementRefusal refusal{MovementRefusal::none};
    SteeringEvaluation preference{SteeringStatus::invalidSettings, {}};
    MovementStatistics preparation{}; // Includes endpoint resolution, excludes preference.
};
} // namespace rgn

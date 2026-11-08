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
    // For guided phases this endpoint fixes position/support. The model
    // decides whether it can reach it with the requested terminal velocities.
    const MovementState* guideEndpoint{};
    bool passiveTranslation{};
    // Phase-specific terminal bound, separate from the profile's limits.
    std::optional<double> terminalSpeedLimit{};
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
    // Opt-in to the selected passive model. Resolve the unforced translation
    // and any independently realizable angular request from the same observation.
    virtual MovementEndpointResult
    resolveCoasting(const SteeringLocomotionInput&, const MovementModel&, WorkContext&) {
        return {MovementStatus::unsupported, MovementRefusal::capability, {}};
    }
    // Certify no active translation, a forward, nonaccelerating course,
    // profile limits, and continuous contacts/body clearance for this phase.
    virtual MovementBodyCheck validateCoasting(const SteeringLocomotionInput&,
                                               const MovementCandidate&,
                                               MovementTrajectory&,
                                               WorkContext&) {
        return {MovementStatus::unsupported, MovementRefusal::capability, {}, revision()};
    }
    // Validate the host permit for retaining control at this exact candidate's
    // endpoint, including a physically checked, time-bounded fallback. The
    // normal phase checks certify only the phase. The command target enforces
    // the permit atomically and owns the fallback through settlement.
    virtual MovementStatus validateSteeringBoundary(const SteeringLocomotionInput&,
                                                    const MovementCandidate&,
                                                    MovementTrajectory&,
                                                    SourceRevision,
                                                    WorkContext&) {
        return MovementStatus::unsupported;
    }
};
// Evidence to check a phase target against the observed body and typed world.
// The policy resolves the endpoint, then passes the inputs the host needs to
// verify it. Settings and facing data survive the target callback by value.
// The world's lifetime is that of the execution. Its physical check must
// preserve all non-orientation semantics of the guide's hostState.
struct SteeringPhaseTarget {
    SteeringMovementWorld* world;
    MovementBody body;
    SourceRevision source;
    std::uint64_t observationVersion;
    SteeringEpoch epoch;
    SteeringSettings limits;
    std::optional<SteeringFacingObservation> facing;
    std::optional<Vec3> velocity, angularVelocity;
};
struct SteeringExecutionBuild {
    MovementStatus status{MovementStatus::invalidSettings};
    MovementRefusal refusal{MovementRefusal::none};
    SteeringEvaluation preference{SteeringStatus::invalidSettings, {}};
    MovementStatistics
        preparation{}; // Includes avoidance and endpoint resolution, excludes preference.
    // Projected terminal velocity, published only after physical admission.
    std::optional<Vec3> avoidedVelocity{};
};

struct SteeringSelectedExecutionBuild {
    SteeringExecutionBuild phase;
    std::optional<std::size_t> branch;
};
} // namespace rgn

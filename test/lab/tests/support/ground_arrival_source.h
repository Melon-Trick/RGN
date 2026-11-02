#pragma once

#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ostream>
#include <tuple>
#include <variant>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/command_sequence_choice.h"
#include "../../src/physics/context.h"
#include "../../src/physics/continuation.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_terminal_candidate.h"
#include "ground_terminal_clamped_sequence.h"
#include "ground_terminal_execution.h"
#include "ground_terminal_linear_sequence.h"
#include "ground_terminal_preparation.h"
#include "ground_terminal_sequence.h"
#include "ground_tracking_contract.h"

namespace rgn::test_lab::test::ground {
// Shared finite deadline policy of historical and Service consumers. Maximum
// resting forecast is capped only by the real remaining window; no shortened
// approach, hidden minimum hold, new duration or permission. Subtract only after
// the strict boundary check. O(1) time/value storage, no callback/allocation.
[[nodiscard]] inline std::optional<std::size_t> groundArrivalRestingSteps(
    std::size_t remaining, std::size_t approach, std::size_t maximumResting) noexcept {
    if (remaining <= approach)
        return std::nullopt;
    return std::min(maximumResting, remaining - approach);
}
// Caller has established that no candidate is accepted. Same owned refusal
// transport for both consumers. Copy raw candidate or replay
// cause, never infer a grant/retry or change paid work. O(1) fixed fact storage
// and copy work; contained value/reclamation costs remain with their contracts.
template <physics_detail::PhysicsCommandSequence Sequence>
[[nodiscard]] GroundTerminalStepResult
groundArrivalFailure(const std::variant<GroundTerminalCandidate<Sequence>,
                                        physics_detail::PhysicsBranchFailure>& prepared) {
    GroundTerminalStepResult result;
    result.status = GroundTerminalStepStatus::certificateRejected;
    if (const auto* candidate = std::get_if<GroundTerminalCandidate<Sequence>>(&prepared))
        result.certificate = candidate->certificate;
    else {
        result.certificate.failure = physics_detail::PhysicsContinuationFailure::replay;
        result.certificate.replay.failure =
            std::get<physics_detail::PhysicsBranchFailure>(prepared);
    }
    return result;
}
// Source-only view of the EXISTING ordered arrival family composition. Parent
// work, output and attempt live through this serialized call; no World/Engine,
// application authority or fake tracking capability. All behavioral settings
// come explicitly from the composing owner. Same capture and ledger, first full
// certificate wins; backend/observer errors retain their original semantics.
// O(1) bindings and fixed family values, plus existing O(sum(E_i)*H) replay for
// E_i assessments of H commands; sequence/backend/observer/allocation/reclamation
// costs keep their contracts. No extra search, replay or optimization claimed.
struct GroundCapturedArrivalSource {
    using TerminalSequence = physics_detail::PhysicsSequenceChoice<PhysicsVelocitySequence,
                                                                   LinearVelocitySequence,
                                                                   ClampedVelocitySequence>;
    physics_detail::PhysicsBranchWork& work;
    NavigationMotionControl control;
    Vec3 offset;
    std::size_t terminalApproachSteps;
    float timeStep, arrivalTolerance;
    int sweeps;
    std::ostream& output;
    GroundTerminalCandidate<TerminalSequence>
    terminalCandidate(const MovementController& cursor,
                      physics_detail::PhysicsWorldAttempt& attempt,
                      const physics_detail::VelocityControlMap& map,
                      Vec3 goal,
                      Vec3 acceleration,
                      std::size_t restingSteps) const {
        const auto& plan = *cursor.motionPlan();
        const auto source = attempt.preview().linearSource();
        if (!source)
            throw physics_detail::PhysicsRolloutError{
                physics_detail::PhysicsBranchFailure::unsupportedSource, std::nullopt};
        const PhysicsVelocitySequence prototype{
            map, control, {}, terminalApproachSteps, restingSteps, timeStep};
        return prepareFirstCertifiedGroundTerminal(
            attempt.preview(),
            {cursor.agent(),
             *plan.constraint(),
             plan.clearanceRadius(),
             offset,
             goal,
             arrivalTolerance,
             acceleration,
             sweeps},
            std::tuple{
                prototype,
                LinearVelocitySequence{prototype},
                ClampedVelocitySequence{prototype, source->observation.velocity, acceleration}},
            GroundTerminalFamilyReporter{output});
    }
};
static_assert(GroundArrivalPreparationSource<GroundCapturedArrivalSource>);
static_assert(!GroundTrackingPreparationSource<GroundCapturedArrivalSource>);
static_assert(!GroundContinuationApplication<GroundCapturedArrivalSource>);
} // namespace rgn::test_lab::test::ground

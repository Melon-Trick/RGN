#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>

#include <cmath>
#include <variant>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/world_attempt.h"

namespace rgn::test_lab::test::ground {
struct GroundServiceCompletionInput {
    NavigationService& service;
    engine_detail::ServiceMovementCompletion& completion;
    physics_detail::PhysicsWorldAttempt& attempt;
    const PhysicsWorld& world;
    Vec3 anchorOffset;
    NavigationMotionControl control;
    float interval;
};
using GroundServiceCompletionResult = std::variant<physics_detail::PhysicsBranchFailure,
                                                   engine_detail::ServiceMovementAcknowledgement>;

// Private host composition of observation then logical acknowledgement. Caller
// supplies the original applied interval, anchor frame and applied control;
// the closed source must have the existing translation-only capability.
// The attempt, World, Service and receipt outlive this serialized call; no
// participating owner may mutate/reenter until it returns. Source refusal
// never calls Native or retries; its caller discards the pending publication
// before authorizing another intent. Native still owns its one-shot receipt.
// O(1) own value/dispatch work, one charged source read, no allocation, model
// evaluation or World update. Existing query/diagnostic/reclamation costs stay
// with their owners. No new parking, execution authority or work quota.
inline GroundServiceCompletionResult
acknowledgeGroundService(const GroundServiceCompletionInput& input) {
    const auto read = input.attempt.observeAcknowledged(input.world);
    if (const auto* failure = std::get_if<physics_detail::PhysicsBranchFailure>(&read))
        return *failure;
    if (!std::isfinite(input.interval) || input.interval <= 0)
        return physics_detail::PhysicsBranchFailure::invalidClock;
    if (!input.anchorOffset.finite())
        return physics_detail::PhysicsBranchFailure::invalidSource;
    const auto source = input.attempt.preview().linearSource();
    if (!source)
        return physics_detail::PhysicsBranchFailure::unsupportedSource;
    const auto& actual = std::get<physics_detail::PhysicsAcknowledgedObservation>(read).observation;
    NavigationDrivenState observed;
    observed.motion.state = physics_detail::linearMotionState(*source, input.anchorOffset);
    observed.motion.state.transform.translation = actual.position - input.anchorOffset;
    observed.motion.state.linearVelocity = actual.velocity;
    observed.observedAcceleration =
        (actual.velocity - source->observation.velocity) / input.interval;
    observed.control = input.control;
    return engine_detail::ServiceUpdate::acknowledge(input.service, input.completion, observed);
}
} // namespace rgn::test_lab::test::ground

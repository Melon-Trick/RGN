#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>

#include <variant>

#include "../../src/physics/applied_motion_observation.h"
#include "../../src/physics/context.h"

namespace rgn::test_lab::test::ground {
struct GroundServiceCompletionInput {
    NavigationService& service;
    engine_detail::ServiceMovementCompletion& completion;
    physics_detail::PhysicsAppliedMotionInput physical;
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
    const auto read = physics_detail::observeAppliedMotion(input.physical);
    if (const auto* failure = std::get_if<physics_detail::PhysicsBranchFailure>(&read))
        return *failure;
    const auto& observed = std::get<physics_detail::PhysicsAppliedMotionObservation>(read).observed;
    return engine_detail::ServiceUpdate::acknowledge(input.service, input.completion, observed);
}
} // namespace rgn::test_lab::test::ground

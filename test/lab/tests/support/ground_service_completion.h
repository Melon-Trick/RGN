#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>

#include <array>
#include <cstddef>
#include <utility>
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

struct GroundServiceCohortMember {
    engine_detail::ServiceMovementCompletion& completion;
    physics_detail::PhysicsAppliedMotionInput physical;
};
struct GroundServiceCohortSourceRefusal {
    std::size_t member;
    physics_detail::PhysicsBranchFailure cause;
};
using GroundServiceCohortResult =
    std::variant<GroundServiceCohortSourceRefusal, engine_detail::ServiceCompletionBatchResult>;

// Private host admission of an explicitly sized cohort. The host serializes
// EVERY World, attempt, source, Service and output through return, including
// native queries; no participating callback may mutate/reenter them. Read each
// actual application before ANY logical claim. Source refusal preserves every
// claim/output, retains earlier read costs and never retries. Afterwards Native
// owns group admission, all-claim consumption and deferred publication/retirement.
// N is a composition-time storage choice, not a hidden runtime horizon/budget.
// O(N) own reads/time and explicit fixed-array stack storage, plus Native's
// O(N log N) admission/O(N) budgeted metadata and existing query/reclamation
// costs. One original-ledger debit per reached read, no credit renewal, backend
// step, model evaluation or new execution authority. No performance claim.
template <std::size_t N>
GroundServiceCohortResult
acknowledgeGroundServices(NavigationService& service,
                          const std::array<GroundServiceCohortMember, N>& members,
                          std::array<engine_detail::ServiceMovementAcknowledgement, N>& outputs) {
    std::array<physics_detail::PhysicsAppliedMotionObservation, N> observations;
    for (std::size_t i = 0; i < N; ++i) {
        const auto read = physics_detail::observeAppliedMotion(members[i].physical);
        if (const auto* failure = std::get_if<physics_detail::PhysicsBranchFailure>(&read))
            return GroundServiceCohortSourceRefusal{i, *failure};
        observations[i] = std::get<physics_detail::PhysicsAppliedMotionObservation>(read);
    }
    const auto claims = [&]<std::size_t... I>(std::index_sequence<I...>) {
        return std::array<engine_detail::ServiceMovementCompletionClaim, N>{
            engine_detail::ServiceMovementCompletionClaim{members[I].completion,
                                                          observations[I].observed}...};
    }(std::make_index_sequence<N>{});
    return engine_detail::ServiceUpdate::acknowledgeAll(service, claims, outputs);
}
} // namespace rgn::test_lab::test::ground

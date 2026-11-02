#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/driven_preparation.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>

#include <optional>
#include <span>

namespace rgn::engine_detail {
// Unadmitted synchronous input. Null producer is an invalid driven request,
// distinct from an absent driven input (ordinary movement). The owner validates
// before creating StepContext's NONNULL borrowed producer view. All references
// and the serialized producer outlive this call; none escapes to an agent.
// Intrinsic validity is not live-source freshness, host permission or a swept
// physics certificate. A captured producer retains its own source/work limits.
struct ServiceDrivenPreparation {
    const motion_detail::IDrivenMovementPreparation* preparation;
    const NavigationDrivenSettings& settings;
    const NavigationDrivenState& observed;

    [[nodiscard]] bool valid() const noexcept {
        return preparation && preparation->valid() && settings.valid() && observed.valid();
    }
};

// Private composition entry for the existing synchronous Service update. Same
// agent/formation/input/action gates and action/movement/finish owners as public
// update/drive. The public facade supplies the model adapter; other admitted
// producers require no stateless model shim. This is not a new public mode or
// authority, action predictor, external physics transaction or capability grant.
// No callbacks before the existing gates; exceptions preserve original effects.
// Logical publication still precedes separately owned host apply/acknowledgement.
// O(1) binding/stack and one generation per agent, charged by its existing memory
// admission; no extra model evaluation. Producer, validation, callbacks,
// allocation/reclamation and all
// existing stage costs remain separate. No CPU improvement claimed.
struct ServiceUpdate {
    [[nodiscard]] static NavigationServiceOutput
    update(NavigationService& service,
           NavigationAgentHandle agent,
           const MovementState& state,
           float deltaTime,
           const ServiceDrivenPreparation* dynamics,
           const MovementState* actionProposal = nullptr,
           std::optional<NavigationDrivenStepReceipt>* receipt = nullptr,
           ServiceMovementCompletion* completion = nullptr);
    // Observe the actual completed model proposal, without advancing time,
    // integrating/commanding a body, promising parking or renewing a grant.
    // O(1) receipt/identity work; current route/support/reservation queries,
    // diagnostics, callbacks and allocation/reclamation keep their costs.
    // The caller serializes participating sources and the Service; query
    // callbacks must not reenter or mutate these owners during acknowledgement.
    [[nodiscard]] static ServiceMovementAcknowledgement
    acknowledge(NavigationService& service,
                ServiceMovementCompletion& completion,
                const NavigationDrivenState& observed);
    // Private collective lifecycle admission, NOT physical application/parking.
    // All inputs, Service, sources and output objects are serialized/exclusive
    // until return; callbacks may not reenter/mutate participants. Reclamation
    // may inspect coherent published facts, never mutate participating owners.
    // Shape/owner/consumed/duplicate refusal and workspace admission occur before
    // claiming. Then ALL claims are consumed before any domain query, including
    // on refusal/throw. All members validate and stage before the first publish.
    // Outputs remain untouched on failure/throw; accepted outputs follow input
    // order. Their old payloads and retired controllers survive the whole commit.
    // N <= retained agent-slot cardinality (structural uniqueness bound, no new
    // setting). O(N log N) own time/O(N) admitted metadata, plus existing member
    // queries, optional diagnostics and deferred reclamation. No retry or CPU gain.
    [[nodiscard]] static ServiceCompletionBatchResult
    acknowledgeAll(NavigationService& service,
                   std::span<const ServiceMovementCompletionClaim> claims,
                   std::span<ServiceMovementAcknowledgement> outputs);

private:
    struct CompletionBatch;
};
} // namespace rgn::engine_detail

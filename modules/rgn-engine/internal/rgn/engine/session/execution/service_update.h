#pragma once

#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cstddef>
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
enum class ServiceCohortStatus {
    published,
    invalidRequest,
    duplicateAgent,
    resourceRefused,
    memberRefused,
    admissionRefused,
    preparationRefused
};
enum class ServiceCohortMemberStatus {
    accepted,
    invalidAgent,
    invalidInput,
    unsupportedContext,
    wrongOwner,
    stalePublication,
    staleRoute,
    movementRejected,
    unsupportedResponse
};
struct ServiceCohortResult {
    ServiceCohortStatus status{ServiceCohortStatus::invalidRequest};
    std::optional<std::size_t> member;
    ServiceCohortMemberStatus cause{ServiceCohortMemberStatus::accepted};
    std::optional<NavigationDrivenStatus> driven;
    std::optional<NavigationReservationConflict> reservation;
};
struct ServiceCohortInput {
    NavigationAgentHandle agent;
    const NavigationDrivenSettings& settings;
    const NavigationDrivenState& observed;
    ServiceMovementCompletion& completion;
};
struct ServiceCohortIntent {
    NavigationAgentHandle agent;
    // Effective controller capabilities/limits, borrowed for this preparation;
    // consumers must not invent their own caps or copy a supported-mode list.
    const NavigationAgentProfile& profile;
    const MovementCommand& movement;
    const NavigationDrivenSettings& settings;
    const NavigationDrivenState& observed;
};
struct ServiceCohortResponse {
    std::optional<NavigationDrivenState> next;
    std::size_t modelSteps{};
};
// One synchronous host preparation after every native geometric intent exists.
// Input/output spans follow request order, not native validation priority. All
// values refer to the same serialized source/interval. Never retain input views,
// mutate Service/live physics, retry or renew work. Return false without invoking
// admission when the complete joint candidate cannot be prepared; the host owns
// its original refusal details and cumulative physics/work accounting. Exceptions
// propagate without publication. Response values own no execution authority.
class IServiceCohortPreparation {
public:
    IServiceCohortPreparation() = default;
    virtual ~IServiceCohortPreparation() = default;
    IServiceCohortPreparation(const IServiceCohortPreparation&) = delete;
    IServiceCohortPreparation& operator=(const IServiceCohortPreparation&) = delete;
    IServiceCohortPreparation(IServiceCohortPreparation&&) = delete;
    IServiceCohortPreparation& operator=(IServiceCohortPreparation&&) = delete;
    [[nodiscard]] virtual bool prepare(std::span<const ServiceCohortIntent>,
                                       float interval,
                                       std::span<ServiceCohortResponse>) = 0;
};
// Ephemeral synchronous commit port. One-shot, no domain/host query or physical
// write; false means no publication. Never retain this borrow beyond admit().
class IServiceCohortPublication {
public:
    IServiceCohortPublication() = default;
    virtual ~IServiceCohortPublication() = default;
    IServiceCohortPublication(const IServiceCohortPublication&) = delete;
    IServiceCohortPublication& operator=(const IServiceCohortPublication&) = delete;
    IServiceCohortPublication(IServiceCohortPublication&&) = delete;
    IServiceCohortPublication& operator=(IServiceCohortPublication&&) = delete;
    [[nodiscard]] virtual bool publish() noexcept = 0;
};
// Caller serializes Service/agents/providers/configuration AND its own sources.
// Called once after every member prepares. Source/permission refusal must not
// publish. Invoke publication before the sole authorized host application;
// exceptions retain original effects (a committed group is never rolled back).
// No Service mutation/reentry/controller replacement is allowed in this scope.
// The caller keeps original typed host refusals/receipts in its owning context.
class IServiceCohortAdmission {
public:
    IServiceCohortAdmission() = default;
    virtual ~IServiceCohortAdmission() = default;
    IServiceCohortAdmission(const IServiceCohortAdmission&) = delete;
    IServiceCohortAdmission& operator=(const IServiceCohortAdmission&) = delete;
    IServiceCohortAdmission(IServiceCohortAdmission&&) = delete;
    IServiceCohortAdmission& operator=(IServiceCohortAdmission&&) = delete;
    virtual void admit(IServiceCohortPublication&) = 0;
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
    // Private model-following batch, not a new public execution mode. Every
    // active controller must be continuous, with no action/formation/observation
    // owner requiring a different transaction. Unsupported contexts explicitly
    // refuse before producers; public individual semantics remain unchanged.
    // Capture every native intent with tracking restored, then prepare ONE joint
    // response in request order. Admit responses in canonical agent order using
    // those same captured intents, without another follow/query. This is not
    // a stateless per-agent approximation of a coupled physical scene.
    // Preparation owns provisional tracking only. All output/receipt payloads
    // stage before admission; publication is nonthrowing and retires old payloads
    // until the entire host admission returns. No work refund or implicit retry.
    // N <= agent-slot cardinality: O(N log N) own uniqueness/order plus O(N)
    // budget-admitted metadata, excluding native/host callbacks, queries and
    // allocation/reclamation. Exactly the existing Service owns every agent.
    [[nodiscard]] static ServiceCohortResult updateAll(NavigationService&,
                                                       std::span<const ServiceCohortInput>,
                                                       float interval,
                                                       std::span<NavigationServiceOutput>,
                                                       IServiceCohortPreparation&,
                                                       IServiceCohortAdmission&);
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
    struct MovementBatch;
};
} // namespace rgn::engine_detail

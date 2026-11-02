#include <rgn/engine/session/execution/movement_step.h>
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/framework/memory/budget_allocator.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <algorithm>
#include <cstddef>
#include <new>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

namespace rgn {
namespace {
using engine_detail::ServiceCompletionEvidence;
using engine_detail::ServiceCompletionStatus;

// Exact finite physical values, not binary observation identity. Signed zeros
// are equivalent, nonfinite data refuses through valid(). Model force estimates,
// contact hints, gear and actuator metadata are not host pose/derivative facts.
ServiceCompletionStatus observedCompletion(const ServiceCompletionEvidence& evidence,
                                           const NavigationDrivenState& observed) {
    const auto& actual = observed.motion.state;
    const auto& expected = evidence.expected.motion.state;
    if (!observed.valid() || actual.transform != expected.transform
        || actual.linearVelocity != expected.linearVelocity
        || actual.angularVelocity != expected.angularVelocity
        || observed.observedAcceleration != evidence.expected.observedAcceleration)
        return ServiceCompletionStatus::invalidObservation;
    if (actual.linearVelocity != Vec3{} || actual.angularVelocity != Vec3{}
        || observed.observedAcceleration != Vec3{}
        || evidence.source.motion.state.linearVelocity != Vec3{}
        || evidence.source.motion.state.angularVelocity != Vec3{})
        return ServiceCompletionStatus::unsettled;
    return ServiceCompletionStatus::accepted;
}
} // namespace

engine_detail::ServiceCompletionStatus
NavigationService::Implementation::MovementStep::admitCompletion(
    Implementation& service,
    const Agent& target,
    const engine_detail::ServiceCompletionEvidence& evidence,
    const NavigationDrivenState& observed,
    std::optional<NavigationReservationConflict>& reservation) {
    if (target.request != evidence.request || target.completionGeneration != evidence.generation
        || target.segmentIndex != evidence.segment
        || target.state != NavigationServiceState::followingPath)
        return ServiceCompletionStatus::stalePublication;
    // Bound formations cannot finish through this individual owner. Their only
    // detach paths reset the request (generation) or fail it (state); an old
    // individual receipt therefore cannot revive after group ownership ends.
    if (target.observation.noLocomotion || target.formationExecution || target.actionExecution
        || !target.plan || target.plan->segmentCount() != 1 || target.plan->departure(0)
        || target.controller.isBraking())
        return ServiceCompletionStatus::unsupportedContext;
    const auto physical = observedCompletion(evidence, observed);
    if (physical != ServiceCompletionStatus::accepted)
        return physical;
    const auto* plan = target.controller.motionPlan();
    if (!plan || plan->path().points.empty()
        || distance(observed.motion.state.transform.translation,
                    plan->path().points.back().position)
               > target.arrivalTolerance
        || !motion_detail::ControllerIntentAccess::arrivalPrefixConsumed(
            target.controller,
            observed.motion.state.transform.translation,
            target.arrivalTolerance))
        return ServiceCompletionStatus::incompleteRoute;
    if (!service.remainingRouteCurrent(target, target.segmentIndex))
        return ServiceCompletionStatus::staleRoute;
    if (!plan->constraint()
        || !plan->constraint()->permitsSegment(observed.motion.state.transform.translation,
                                               observed.motion.state.transform.translation,
                                               plan->clearanceRadius()))
        return ServiceCompletionStatus::supportRejected;
    if (evidence.reservation) {
        const auto& execution = *evidence.reservation;
        reservation = execution.table->checkStep(
            execution.revision,
            execution.identity,
            execution.radius,
            {evidence.source.motion.state.transform.translation + execution.centerOffset,
             evidence.reservationSeconds},
            {observed.motion.state.transform.translation + execution.centerOffset,
             evidence.reservationSeconds + double(evidence.interval)});
        if (reservation->status != ReservationStatus::success)
            return ServiceCompletionStatus::reservationRejected;
    }
    return ServiceCompletionStatus::accepted;
}

engine_detail::ServiceMovementAcknowledgement
engine_detail::ServiceUpdate::acknowledge(NavigationService& service,
                                          ServiceMovementCompletion& completion,
                                          const NavigationDrivenState& observed) {
    using Implementation = NavigationService::Implementation;
    ServiceMovementAcknowledgement result;
    auto* implementation = service.implementation_.get();
    if (!completion.owner_)
        return result;
    if (completion.owner_ != implementation) {
        result.status = ServiceCompletionStatus::wrongOwner;
        return result;
    }
    if (completion.consumed_) {
        result.status = ServiceCompletionStatus::consumed;
        result.output = implementation->output(completion.evidence_.agent,
                                               implementation->resolve(completion.evidence_.agent));
        return result;
    }
    completion.consumed_ = true; // Claim before every query; no implicit retry on refusal/throw.
    auto* target = implementation->resolve(completion.evidence_.agent);
    if (!target) {
        result.status = ServiceCompletionStatus::stalePublication;
        result.output = implementation->output(completion.evidence_.agent, nullptr);
        return result;
    }
    result.status = Implementation::MovementStep::admitCompletion(
        *implementation, *target, completion.evidence_, observed, result.reservation);
    if (result.status == ServiceCompletionStatus::accepted)
        Implementation::MovementStep::completeDestination(*target);
    result.output = implementation->output(completion.evidence_.agent, target);
    return result;
}
// Scoped composition of the EXISTING receipt checks and terminal publication.
// No navigation algorithm, second Engine or retained execution authority.
struct engine_detail::ServiceUpdate::CompletionBatch {
    using Implementation = NavigationService::Implementation;
    using Publication = Implementation::MovementStep::DestinationCompletion;
    struct Item {
        const ServiceMovementCompletionClaim* input;
        std::size_t index;
        Implementation::Agent* target{};
        foundation_detail::BudgetUniquePtr<Publication> publication;
        ServiceMovementAcknowledgement prepared;
    };
    Implementation& service;
    std::span<const ServiceMovementCompletionClaim> claims;
    std::span<ServiceMovementAcknowledgement> outputs;
    foundation_detail::BudgetVector<Item> items;
    bool claimed{};

    CompletionBatch(Implementation& owner,
                    std::span<const ServiceMovementCompletionClaim> inputs,
                    std::span<ServiceMovementAcknowledgement> results)
        : service(owner), claims(inputs), outputs(results), items(owner.agentMemory.get()) {}
    ServiceCompletionBatchResult
    failure(ServiceCompletionBatchStatus status,
            std::optional<std::size_t> member = std::nullopt,
            ServiceCompletionStatus cause = ServiceCompletionStatus::unavailable) const {
        return {status, member, cause, claimed};
    }
    static NavigationAgentHandle handle(const Item& item) noexcept {
        return item.input->completion.evidence_.agent;
    }
    std::optional<ServiceCompletionBatchResult> preflight() const {
        if (claims.empty() || outputs.size() != claims.size()
            || claims.size() > service.agents.size())
            return failure(ServiceCompletionBatchStatus::invalidRequest);
        for (std::size_t i = 0; i < claims.size(); ++i) {
            const auto& receipt = claims[i].completion;
            const auto status = !receipt.owner_              ? ServiceCompletionStatus::unavailable
                                : receipt.owner_ != &service ? ServiceCompletionStatus::wrongOwner
                                : receipt.consumed_          ? ServiceCompletionStatus::consumed
                                                             : ServiceCompletionStatus::accepted;
            if (status != ServiceCompletionStatus::accepted)
                return failure(ServiceCompletionBatchStatus::memberRefused, i, status);
        }
        return std::nullopt;
    }
    std::optional<ServiceCompletionBatchResult> prepareItems() {
        try {
            items.reserve(claims.size());
            for (std::size_t i = 0; i < claims.size(); ++i)
                items.push_back(Item{&claims[i], i, nullptr, {}, {}});
        } catch (const std::bad_alloc&) {
            return failure(ServiceCompletionBatchStatus::resourceRefused);
        }
        // N registered receipts: O(N log N) scalar-handle comparisons, O(N)
        // admitted Item storage. No domain callback, allocation or lookup in
        // sorting; group uniqueness is structural, not a route priority policy.
        std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
            const auto first = handle(a), second = handle(b);
            return std::pair{first.index(), first.generation()}
                   < std::pair{second.index(), second.generation()};
        });
        for (std::size_t i = 1; i < items.size(); ++i)
            if (handle(items[i - 1]) == handle(items[i]))
                return failure(ServiceCompletionBatchStatus::duplicateAgent, items[i].index);
        return std::nullopt;
    }
    std::optional<ServiceCompletionBatchResult> admitMembers() {
        for (auto& item : items)
            item.input->completion.consumed_ = true;
        claimed = true; // Before EVERY domain query; no implicit retry after refusal/throw.
        for (auto& item : items) {
            item.target = service.resolve(handle(item));
            const auto status = item.target ? Implementation::MovementStep::admitCompletion(
                                                  service,
                                                  *item.target,
                                                  item.input->completion.evidence_,
                                                  item.input->observed,
                                                  item.prepared.reservation)
                                            : ServiceCompletionStatus::stalePublication;
            if (status != ServiceCompletionStatus::accepted)
                return failure(ServiceCompletionBatchStatus::memberRefused, item.index, status);
        }
        return std::nullopt;
    }
    std::optional<ServiceCompletionBatchResult> stageMembers() {
        for (auto& item : items) {
            try {
                item.publication = foundation_detail::makeBudgetUnique<Publication>(
                    service.agentMemory.get(), *item.target);
            } catch (const std::bad_alloc&) {
                return failure(ServiceCompletionBatchStatus::resourceRefused, item.index);
            }
            item.prepared.status = ServiceCompletionStatus::accepted;
            item.prepared.output = item.publication->prepareOutput(service, handle(item));
        }
        return std::nullopt;
    }
    ServiceCompletionBatchResult publish() noexcept {
        static_assert(std::is_nothrow_swappable_v<ServiceMovementAcknowledgement>);
        for (auto& item : items)
            static_cast<void>(item.publication->publish());
        // All N states first, then N nothrow swaps. No query, allocation or
        // reclamation in this phase. Old output payloads and ALL retired
        // controllers remain owned by items until the complete publication ends.
        for (auto& item : items) {
            using std::swap;
            swap(outputs[item.index], item.prepared);
        }
        return {ServiceCompletionBatchStatus::accepted,
                std::nullopt,
                ServiceCompletionStatus::accepted,
                true};
    }
    ServiceCompletionBatchResult execute() {
        if (const auto refused = preflight())
            return *refused;
        if (const auto refused = prepareItems())
            return *refused;
        if (const auto refused = admitMembers())
            return *refused;
        if (const auto refused = stageMembers())
            return *refused;
        return publish();
    }
};

engine_detail::ServiceCompletionBatchResult
engine_detail::ServiceUpdate::acknowledgeAll(NavigationService& service,
                                             std::span<const ServiceMovementCompletionClaim> claims,
                                             std::span<ServiceMovementAcknowledgement> outputs) {
    if (!service.implementation_)
        return {};
    CompletionBatch batch{*service.implementation_, claims, outputs};
    return batch.execute();
}
} // namespace rgn

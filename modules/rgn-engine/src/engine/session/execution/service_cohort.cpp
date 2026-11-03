#include <rgn/engine/agents/navigation_navigator.h>
#include <rgn/engine/session/execution/movement_step.h>
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/execution/step_context.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/framework/memory/budget_allocator.h>
#include <rgn/framework/registry/slot_generation.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <new>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

namespace rgn {
struct engine_detail::ServiceUpdate::MovementBatch final : IServiceCohortPublication {
    using Implementation = NavigationService::Implementation;
    using Movement = Implementation::MovementStep;
    struct Item {
        const ServiceCohortInput* input;
        std::size_t index;
        Implementation::Agent* target{};
        NavigationMoveRequestId request{};
        std::uint64_t generation{}, nextGeneration{};
        std::size_t segment{};
        std::optional<motion_detail::ControllerTrackingState> tracking;
        std::optional<motion_detail::DrivenPreparedIntent> intent;
        MovementState observed;
        Movement::PreparedMovement candidate;
        NavigationServiceOutput output;
        ServiceCompletionEvidence evidence;
        Item(const ServiceCohortInput& source, std::size_t position)
            : input(&source), index(position) {}
    };
    Implementation& service;
    std::span<const ServiceCohortInput> inputs;
    float interval;
    std::span<NavigationServiceOutput> outputs;
    foundation_detail::BudgetVector<Item> items;
    foundation_detail::BudgetVector<std::size_t> order;
    foundation_detail::BudgetVector<ServiceCohortIntent> intents;
    foundation_detail::BudgetVector<ServiceCohortResponse> responses;
    bool published{};

    MovementBatch(Implementation& owner,
                  std::span<const ServiceCohortInput> source,
                  float dt,
                  std::span<NavigationServiceOutput> result)
        : service(owner), inputs(source), interval(dt), outputs(result),
          items(owner.agentMemory.get()), order(owner.agentMemory.get()),
          intents(owner.agentMemory.get()), responses(owner.agentMemory.get()) {}
    MovementBatch(const MovementBatch&) = delete;
    MovementBatch& operator=(const MovementBatch&) = delete;
    MovementBatch(MovementBatch&&) = delete;
    MovementBatch& operator=(MovementBatch&&) = delete;
    ~MovementBatch() override {
        if (published)
            return;
        for (auto& item : items)
            if (item.tracking && current(item))
                item.tracking->restore(item.target->controller);
    }
    ServiceCohortResult
    failure(ServiceCohortStatus status,
            std::optional<std::size_t> member = std::nullopt,
            ServiceCohortMemberStatus cause = ServiceCohortMemberStatus::accepted) const {
        return {status, member, cause, std::nullopt, std::nullopt};
    }
    bool current(const Item& item) const noexcept {
        const auto* target = service.resolve(item.input->agent);
        return target && target == item.target && target->request == item.request
               && target->completionGeneration == item.generation
               && target->segmentIndex == item.segment
               && target->state == NavigationServiceState::followingPath;
    }
    std::optional<ServiceCohortResult> shape() {
        if (inputs.empty() || inputs.size() != outputs.size()
            || inputs.size() > service.agents.size() || !std::isfinite(interval) || interval <= 0)
            return failure(ServiceCohortStatus::invalidRequest);
        try {
            items.reserve(inputs.size());
            order.reserve(inputs.size());
            intents.reserve(inputs.size());
            responses.resize(inputs.size());
            for (std::size_t i = 0; i < inputs.size(); ++i) {
                items.emplace_back(inputs[i], i);
                order.push_back(i);
            }
        } catch (const std::bad_alloc&) {
            return failure(ServiceCohortStatus::resourceRefused);
        }
        // Scalar index sorting avoids moving retained snapshots/checkpoints.
        // For N inputs: O(N log N) comparisons, O(N) admitted Item/index storage.
        // No source/model query in sorting. This establishes uniqueness only,
        // never a route priority or a callback/work refund policy.
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return std::less<const ServiceMovementCompletion*>{}(&inputs[a].completion,
                                                                 &inputs[b].completion);
        });
        for (std::size_t i = 1; i < order.size(); ++i)
            if (&inputs[order[i - 1]].completion == &inputs[order[i]].completion)
                return failure(ServiceCohortStatus::invalidRequest,
                               order[i],
                               ServiceCohortMemberStatus::invalidInput);
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            const auto x = inputs[a].agent, y = inputs[b].agent;
            return std::pair{x.index(), x.generation()} < std::pair{y.index(), y.generation()};
        });
        for (std::size_t i = 1; i < order.size(); ++i)
            if (inputs[order[i - 1]].agent == inputs[order[i]].agent)
                return failure(ServiceCohortStatus::duplicateAgent, order[i]);
        return std::nullopt;
    }
    std::optional<ServiceCohortResult> bind() {
        for (auto& item : items) {
            auto* target = service.resolve(item.input->agent);
            if (!target)
                return failure(ServiceCohortStatus::memberRefused,
                               item.index,
                               ServiceCohortMemberStatus::invalidAgent);
            if (item.input->completion.owner_ && item.input->completion.owner_ != &service)
                return failure(ServiceCohortStatus::memberRefused,
                               item.index,
                               ServiceCohortMemberStatus::wrongOwner);
            if (target->state != NavigationServiceState::followingPath || target->formationExecution
                || target->actionExecution || target->observation.noLocomotion
                || target->observation.replanOnDeviation || !target->plan
                || target->completionGeneration == 0)
                return failure(ServiceCohortStatus::memberRefused,
                               item.index,
                               ServiceCohortMemberStatus::unsupportedContext);
            item.target = target;
            item.request = target->request;
            item.generation = target->completionGeneration;
            item.segment = target->segmentIndex;
            item.nextGeneration = item.generation;
            if (!foundation_detail::retireSlotGeneration(item.nextGeneration))
                return failure(ServiceCohortStatus::memberRefused,
                               item.index,
                               ServiceCohortMemberStatus::unsupportedContext);
        }
        return std::nullopt;
    }
    std::optional<ServiceCohortResult> prepareIntent(Item& item) const {
        if (!current(item))
            return failure(ServiceCohortStatus::memberRefused,
                           item.index,
                           ServiceCohortMemberStatus::stalePublication);
        const auto& input = *item.input;
        const auto status = motion_detail::drivenResponseRequestStatus(
            item.target->controller, input.settings, input.observed, interval);
        if (status != NavigationDrivenStatus::advanced) {
            auto result = failure(ServiceCohortStatus::memberRefused,
                                  item.index,
                                  ServiceCohortMemberStatus::invalidInput);
            result.driven = status;
            return result;
        }
        if (!service.remainingRouteCurrent(*item.target, item.segment))
            return failure(ServiceCohortStatus::memberRefused,
                           item.index,
                           ServiceCohortMemberStatus::staleRoute);
        item.tracking.emplace(item.target->controller);
        item.observed = input.observed.movementState();
        item.intent = motion_detail::DrivenPreparedIntent::capture(
            item.target->controller, item.observed, interval);
        if (!item.intent) {
            auto result = failure(ServiceCohortStatus::memberRefused,
                                  item.index,
                                  ServiceCohortMemberStatus::movementRejected);
            result.driven = NavigationDrivenStatus::commandRejected;
            return result;
        }
        return std::nullopt;
    }
    struct ResponseSource {
        const ServiceCohortResponse& response;
        std::optional<NavigationDrivenState>
        operator()(const NavigationDrivenSettings&, const NavigationDrivenState&, float) const {
            return response.next;
        }
    };
    class ResponsePreparation final : public motion_detail::IDrivenMovementPreparation {
    public:
        ResponsePreparation(const motion_detail::DrivenPreparedIntent& intent,
                            const ServiceCohortResponse& response)
            : intent_(intent), response_(response) {}
        bool valid() const noexcept override {
            return !used_;
        }
        NavigationDrivenMovement
        prepare(MovementController& controller,
                const NavigationDrivenSettings& settings,
                const NavigationDrivenState& observed,
                float duration,
                std::optional<NavigationDrivenStepOrigin>& origin) const override {
            origin.reset();
            if (std::exchange(used_, true))
                return {};
            return motion_detail::prepareDrivenResponse(controller,
                                                        settings,
                                                        observed,
                                                        duration,
                                                        response_.modelSteps,
                                                        ResponseSource{response_},
                                                        origin,
                                                        &intent_);
        }

    private:
        const motion_detail::DrivenPreparedIntent& intent_;
        const ServiceCohortResponse& response_;
        mutable bool used_{};
    };
    std::optional<ServiceCohortResult> prepareMember(Item& item) {
        if (!current(item))
            return failure(ServiceCohortStatus::memberRefused,
                           item.index,
                           ServiceCohortMemberStatus::stalePublication);
        const auto& input = *item.input;
        ResponsePreparation producer{*item.intent, responses[item.index]};
        const Implementation::StepContext::DrivenInput binding{
            producer, input.settings, input.observed};
        std::optional<NavigationDrivenStepReceipt> receipt;
        Implementation::StepContext context{service,
                                            *item.target,
                                            item.input->agent,
                                            item.observed,
                                            interval,
                                            &binding,
                                            {},
                                            &receipt};
        item.candidate = Movement{context}.prepareMovement();
        if (!item.candidate.movement.valid || !item.candidate.driven) {
            auto result = failure(ServiceCohortStatus::memberRefused,
                                  item.index,
                                  ServiceCohortMemberStatus::movementRejected);
            if (item.candidate.driven)
                result.driven = item.candidate.driven->status;
            result.reservation = item.candidate.reservation;
            return result;
        }
        if (item.candidate.driven->status != NavigationDrivenStatus::advanced
            || !item.candidate.receipt
            || item.candidate.receipt->origin != NavigationDrivenStepOrigin::model)
            return failure(ServiceCohortStatus::memberRefused,
                           item.index,
                           ServiceCohortMemberStatus::unsupportedResponse);
        item.output = service.output(item.input->agent, item.target, item.candidate.movement);
        item.output.driven = item.candidate.driven;
        item.evidence = {item.input->agent,
                         item.request,
                         item.nextGeneration,
                         item.segment,
                         input.observed,
                         item.candidate.driven->next,
                         item.target->reservationExecution,
                         item.target->reservationExecution
                             ? item.target->reservationExecution->table->info().seconds
                             : 0,
                         interval};
        return std::nullopt;
    }
    bool publish() noexcept override {
        if (published)
            return false;
        for (const auto& item : items)
            if (!current(item))
                return false;
        // All native preparation is complete. Fixed assignments and nothrow
        // swaps only; old caller payloads/receipt pins remain in items through
        // the ENTIRE host admission/application. No query, callback, allocation
        // or reclamation can observe an installed prefix. O(N) own commit work.
        static_assert(std::is_nothrow_swappable_v<NavigationServiceOutput>);
        static_assert(std::is_nothrow_swappable_v<ServiceCompletionEvidence>);
        published = true;
        for (auto& item : items) {
            Implementation::StepContext context{
                service, *item.target, item.input->agent, item.observed, interval, nullptr, {}};
            Movement{context}.publishMovement(std::move(item.candidate));
            item.target->invalidateMovementCompletion();
            auto& receipt = item.input->completion;
            using std::swap;
            swap(receipt.evidence_, item.evidence);
            receipt.owner_ = &service;
            receipt.consumed_ = false;
        }
        for (auto& item : items) {
            using std::swap;
            swap(outputs[item.index], item.output);
        }
        return true;
    }
    ServiceCohortResult execute(IServiceCohortPreparation& preparation,
                                IServiceCohortAdmission& admission) {
        if (const auto result = shape())
            return *result;
        if (const auto result = bind())
            return *result;
        for (const auto index : order)
            if (const auto result = prepareIntent(items[index]))
                return *result;
        for (const auto& item : items)
            intents.push_back({item.input->agent,
                               item.target->controller.agent(),
                               item.intent->movement(),
                               item.input->settings,
                               item.input->observed});
        if (!preparation.prepare(intents, interval, responses))
            return failure(ServiceCohortStatus::preparationRefused);
        for (const auto index : order)
            if (const auto result = prepareMember(items[index]))
                return *result;
        admission.admit(*this);
        return {published ? ServiceCohortStatus::published : ServiceCohortStatus::admissionRefused,
                std::nullopt,
                ServiceCohortMemberStatus::accepted,
                std::nullopt,
                std::nullopt};
    }
};

engine_detail::ServiceCohortResult
engine_detail::ServiceUpdate::updateAll(NavigationService& service,
                                        std::span<const ServiceCohortInput> inputs,
                                        float interval,
                                        std::span<NavigationServiceOutput> outputs,
                                        IServiceCohortPreparation& preparation,
                                        IServiceCohortAdmission& admission) {
    if (!service.implementation_)
        return {};
    MovementBatch batch{*service.implementation_, inputs, interval, outputs};
    return batch.execute(preparation, admission);
}
} // namespace rgn

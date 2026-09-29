#include <beyond_the_stars/engine/agents/navigation_observation_settings.h>
#include <beyond_the_stars/engine/diagnostics/navigation_diagnostics.h>
#include <beyond_the_stars/engine/routing/navigation_kinematic_link_generator.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/slot_generation.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace beyond_the_stars {

bool NavigationServiceSettings::valid() const noexcept {
    return automaticTransitions.valid() && maximumDiagnosticRecords > 0;
}

NavigationService::NavigationService(NavigationServiceSettings settings,
                                     std::shared_ptr<RetainedMemoryBudget> retainedBudget) {
    if (settings.valid())
        implementation_ =
            std::make_unique<Implementation>(std::move(settings), std::move(retainedBudget));
}

NavigationService::~NavigationService() = default;
NavigationService::NavigationService(NavigationService&&) noexcept = default;
NavigationService& NavigationService::operator=(NavigationService&&) noexcept = default;

bool NavigationService::valid() const noexcept {
    return static_cast<bool>(implementation_);
}

std::optional<NavProviderId>
NavigationService::registerProvider(std::shared_ptr<const INavigationProvider> provider) {
    if (!implementation_)
        return std::nullopt;
    const auto id = implementation_->planner.registerProvider(std::move(provider));
    if (!id)
        implementation_->log(NavigationLogLevel::error, "provider registration rejected");
    return id;
}

bool NavigationService::replaceProvider(NavProviderId provider,
                                        std::shared_ptr<const INavigationProvider> replacement) {
    if (!implementation_ || !replacement)
        return false;
    if (!implementation_->planner.replaceProvider(provider, std::move(replacement))) {
        implementation_->log(NavigationLogLevel::error, "provider replacement rejected");
        return false;
    }
    implementation_->log(NavigationLogLevel::information, "provider replaced atomically");
    return true;
}

std::optional<NavProviderId>
NavigationService::registerVolume(std::shared_ptr<const Volume> volume) {
    return registerProvider(std::make_shared<VolumeNavigationProvider>(std::move(volume)));
}

bool NavigationService::unregisterProvider(NavProviderId provider) {
    if (!implementation_)
        return false;
    std::vector<NavTransitionId> removedTransitions;
    for (const NavDomainTransition& transition : implementation_->planner.transitions()) {
        if (transition.fromProvider == provider || transition.toProvider == provider)
            removedTransitions.push_back(transition.id);
    }
    if (!implementation_->planner.unregisterProvider(provider))
        return false;
    for (const NavTransitionId transition : removedTransitions)
        static_cast<void>(implementation_->actions.unregisterTransitionHandler(transition));
    for (auto& slot : implementation_->agents) {
        if (!slot.value)
            continue;
        const bool used =
            std::ranges::any_of(slot.value->route.segments, [=](const DomainSegment& segment) {
                return segment.provider == provider;
            });
        const bool active = slot.value->state == NavigationServiceState::followingPath
                            || slot.value->state == NavigationServiceState::executingTransition;
        if (used && active)
            implementation_->fail(
                *slot.value, PathStatus::staleVolume, "active route provider was removed");
    }
    return true;
}

std::optional<NavTransitionId> NavigationService::addTransition(NavDomainTransition transition) {
    return implementation_ ? implementation_->planner.addTransition(std::move(transition))
                           : std::nullopt;
}

std::optional<NavTransitionId> NavigationService::addGuidedTransition(
    NavDomainTransition transition, const TrajectoryConstraint& collision, float agentRadius) {
    return implementation_
               ? NavigationKinematicLinkGenerator::addGuided(
                     implementation_->planner, std::move(transition), collision, agentRadius)
               : std::nullopt;
}

bool NavigationService::updateTransition(NavDomainTransition transition) {
    return implementation_ && implementation_->planner.updateTransition(std::move(transition));
}

bool NavigationService::removeTransition(NavTransitionId transition) {
    if (!implementation_ || !implementation_->planner.removeTransition(transition))
        return false;
    static_cast<void>(implementation_->actions.unregisterTransitionHandler(transition));
    return true;
}

std::optional<NavigationAgentHandle>
NavigationService::registerAgent(NavigationAgentProfile profile,
                                 const MovementControllerSettings& movementSettings,
                                 NavigationObservationSettings observation) {
    if (!implementation_ || !profile.valid() || !movementSettings.valid() || !observation.valid())
        return std::nullopt;
    for (std::size_t index = 0; index < implementation_->agents.size(); ++index) {
        auto& slot = implementation_->agents[index];
        if (slot.value || slot.generation == 0)
            continue;
        slot.value = foundation_detail::makeBudgetUnique<Implementation::Agent>(
            implementation_->agentMemory.get(), std::move(profile), movementSettings, observation);
        ++implementation_->liveAgents;
        return NavigationAgentHandle{static_cast<std::uint32_t>(index), slot.generation};
    }
    if (implementation_->agents.size()
        >= static_cast<std::size_t>(NavigationAgentHandle::invalidIndex))
        return std::nullopt;
    Implementation::AgentSlot slot;
    slot.value = foundation_detail::makeBudgetUnique<Implementation::Agent>(
        implementation_->agentMemory.get(), std::move(profile), movementSettings, observation);
    implementation_->agents.push_back(std::move(slot));
    ++implementation_->liveAgents;
    const auto index = static_cast<std::uint32_t>(implementation_->agents.size() - 1);
    return NavigationAgentHandle{index, implementation_->agents.back().generation};
}

bool NavigationService::unregisterAgent(NavigationAgentHandle agent) {
    if (!implementation_ || !agent || agent.index() >= implementation_->agents.size())
        return false;
    auto& slot = implementation_->agents[agent.index()];
    if (slot.generation != agent.generation() || !slot.value)
        return false;
    implementation_->stopAction(*slot.value);
    slot.value.reset();
    static_cast<void>(foundation_detail::retireSlotGeneration(slot.generation));
    --implementation_->liveAgents;
    return true;
}

bool NavigationService::registerActionHandler(NavAction action,
                                              NavigationActionRegistration registration) {
    return implementation_
           && implementation_->actions.registerHandler(action, std::move(registration));
}

bool NavigationService::registerTransitionHandler(NavTransitionId transition,
                                                  NavigationActionRegistration registration) {
    return implementation_
           && implementation_->actions.registerTransitionHandler(transition,
                                                                 std::move(registration));
}

bool NavigationService::unregisterActionHandler(NavAction action) {
    return implementation_ && implementation_->actions.unregisterHandler(action);
}

bool NavigationService::unregisterTransitionHandler(NavTransitionId transition) {
    return implementation_ && implementation_->actions.unregisterTransitionHandler(transition);
}

bool NavigationService::registerProviderLinkHandler(NavDomain domain,
                                                    NavigationActionRegistration registration) {
    return implementation_
           && implementation_->actions.registerProviderLinkHandler(domain, std::move(registration));
}

bool NavigationService::unregisterProviderLinkHandler(NavDomain domain) {
    return implementation_ && implementation_->actions.unregisterProviderLinkHandler(domain);
}

bool NavigationService::cancel(NavigationAgentHandle agent) {
    if (!implementation_)
        return false;
    auto* selected = implementation_->resolve(agent);
    if (!selected)
        return false;
    std::scoped_lock lock(selected->requestMutex);
    if (selected->planningCancellation) {
        selected->planningCancellation->store(true, std::memory_order_relaxed);
    }
    implementation_->stopAction(*selected);
    selected->controller.clear();
    selected->plan.reset();
    selected->state = NavigationServiceState::cancelled;
    Implementation::setDiagnostic(selected->message, "navigation request cancelled");
    return true;
}

void NavigationService::cancelAll() {
    if (!implementation_)
        return;
    for (std::size_t index = 0; index < implementation_->agents.size(); ++index) {
        const auto& slot = implementation_->agents[index];
        if (slot.value)
            static_cast<void>(
                cancel(NavigationAgentHandle{static_cast<std::uint32_t>(index), slot.generation}));
    }
}

NavigationServiceOutput NavigationService::status(NavigationAgentHandle agent) const {
    return implementation_ ? implementation_->output(agent, implementation_->resolve(agent))
                           : NavigationServiceOutput{};
}

std::optional<MultiDomainPathResult> NavigationService::route(NavigationAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    const auto* selected = implementation_->resolve(agent);
    return selected && selected->route ? std::optional{selected->route} : std::nullopt;
}

std::optional<NavigationPendingAction>
NavigationService::pendingAction(NavigationAgentHandle agent) const {
    const auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    if (!selected || selected->state != NavigationServiceState::executingTransition
        || !selected->actionExecution || !selected->plan)
        return std::nullopt;
    auto execution = implementation_->actions.execution(*selected->actionExecution);
    if (!execution || execution->mode != NavigationActionExecutionMode::external
        || execution->status != NavigationActionStatus::running)
        return std::nullopt;
    const auto source = selected->plan->segmentRange(selected->segmentIndex);
    const auto destination = selected->plan->segmentRange(selected->segmentIndex + 1);
    if (!source || !destination)
        return std::nullopt;
    const auto& points = selected->plan->path().points;
    return NavigationPendingAction{std::move(*execution),
                                   points[source->lastPathPoint].position,
                                   points[destination->firstPathPoint].position,
                                   selected->segmentIndex,
                                   selected->controller.isBraking()};
}

bool NavigationService::completeAction(NavigationAgentHandle agent,
                                       NavigationActionExecutionId execution,
                                       NavigationMoveRequestId request,
                                       NavigationActionStatus outcome) {
    const auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    return outcome != NavigationActionStatus::interrupted && selected
           && selected->state == NavigationServiceState::executingTransition
           && selected->actionExecution == execution && selected->request == request
           && implementation_->actions.completeExternal(execution, request, outcome);
}

std::size_t NavigationService::providerCount() const {
    return implementation_ ? implementation_->planner.providerIds().size() : 0;
}

std::optional<MotionPlan> NavigationService::motionPlan(NavigationAgentHandle agent) const {
    const auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    return selected ? selected->plan : std::nullopt;
}

std::size_t NavigationService::agentCount() const noexcept {
    return implementation_ ? implementation_->liveAgents : 0;
}

NavigationTransitionGenerationReport NavigationService::automaticTransitionReport() const {
    return implementation_ ? implementation_->planner.lastAutomaticTransitionReport()
                           : NavigationTransitionGenerationReport{};
}

std::vector<NavigationLogRecord> NavigationService::diagnostics() const {
    return implementation_ ? implementation_->diagnostics.records()
                           : std::vector<NavigationLogRecord>{};
}

void NavigationService::clearDiagnostics() noexcept {
    if (implementation_)
        implementation_->diagnostics.clear();
}

} // namespace beyond_the_stars

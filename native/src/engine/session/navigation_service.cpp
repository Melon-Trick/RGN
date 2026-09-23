#include <beyond_the_stars/engine/agents/navigation_observation_settings.h>
#include <beyond_the_stars/engine/agents/navigation_reservation_execution.h>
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
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/foundation/slot_generation.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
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

void NavigationService::Implementation::observe(Agent& agent, Vec3 position, float deltaTime) {
    const auto& points = agent.route.query.path.points;
    if (points.empty()) {
        fail(agent, PathStatus::invalidRequest, "observed route is empty");
        return;
    }
    // Search only the unconsumed suffix; equal-distance crossings keep the earliest edge.
    // Double intermediates avoid overflow for finite world coordinates. No per-frame allocation.
    double nearest = std::numeric_limits<double>::infinity();
    double remaining = 0;
    double selectedRemaining = 0;
    std::size_t edge = agent.observedEdge;
    for (std::size_t i = points.size(); i-- > agent.observedEdge;) {
        const Vec3 a = points[i].position;
        const Vec3 b = points[std::min(i + 1, points.size() - 1)].position;
        const double dx = static_cast<double>(b.x) - static_cast<double>(a.x);
        const double dy = static_cast<double>(b.y) - static_cast<double>(a.y);
        const double dz = static_cast<double>(b.z) - static_cast<double>(a.z);
        const double px = static_cast<double>(position.x) - static_cast<double>(a.x);
        const double py = static_cast<double>(position.y) - static_cast<double>(a.y);
        const double pz = static_cast<double>(position.z) - static_cast<double>(a.z);
        const double squaredLength = dx * dx + dy * dy + dz * dz;
        const double fraction =
            squaredLength > 0 ? std::clamp((px * dx + py * dy + pz * dz) / squaredLength, 0.0, 1.0)
                              : 0;
        const double x = px - fraction * dx, y = py - fraction * dy, z = pz - fraction * dz;
        const double squaredDistance = x * x + y * y + z * z;
        const double length = std::sqrt(squaredLength);
        if (squaredDistance <= nearest) {
            nearest = squaredDistance;
            edge = fraction == 1.0 ? std::min(i + 1, points.size() - 1) : i;
            selectedRemaining = remaining + (1.0 - fraction) * length;
        }
        remaining += length;
    }
    agent.observationSeconds =
        std::min(agent.observationSeconds + deltaTime, agent.observation.replanIntervalSeconds);
    const double deviation = static_cast<double>(agent.observation.maximumDeviation);
    agent.replanRequired = agent.observation.replanOnDeviation && nearest > deviation * deviation
                           && agent.observationSeconds >= agent.observation.replanIntervalSeconds;
    // Off-route observations must not consume a distant future part of the route.
    if (nearest <= deviation * deviation) {
        agent.observedEdge = edge;
        if (agent.observation.noLocomotion) {
            while (agent.segmentIndex + 1 < agent.route.segments.size()
                   && edge >= agent.route.segments[agent.segmentIndex + 1].firstPathPoint)
                ++agent.segmentIndex;
        }
    }
    if (!agent.observation.noLocomotion)
        return;
    static_cast<void>(agent.observedProgress.observe(
        static_cast<float>(
            std::min(selectedRemaining, static_cast<double>(std::numeric_limits<float>::max()))),
        agent.observedEdge,
        deltaTime,
        false));
    const double tolerance = static_cast<double>(agent.arrivalTolerance);
    // Providers may project the requested goal onto navigable support. Match ordinary path
    // following: arrival means the resolved endpoint; pathStatus still reports partial routes.
    if (!agent.replanRequired && selectedRemaining <= tolerance && nearest <= tolerance * tolerance)
        agent.state = NavigationServiceState::succeeded;
}

bool NavigationService::setReservationExecution(
    NavigationAgentHandle agent, std::optional<NavigationReservationExecution> execution) {
    auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    if (!selected)
        return false;
    if (execution
        && (!execution->valid() || execution->radius < selected->profile.radius
            || selected->observation.noLocomotion || selected->actionExecution
            || (selected->plan
                && (selected->plan->segmentCount() != 1 || selected->plan->departure(0)))))
        return false;
    if (execution)
        for (const auto& slot : implementation_->agents) {
            const auto* other = slot.value.get();
            if (other && other != selected && other->reservationExecution
                && other->reservationExecution->table == execution->table
                && other->reservationExecution->identity == execution->identity)
                return false;
        }
    selected->reservationExecution = std::move(execution);
    selected->reservationResult.reset();
    return true;
}

std::optional<NavigationReservationConflict>
NavigationService::reservationExecutionStatus(NavigationAgentHandle agent) const {
    const auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    return selected && selected->reservationExecution ? selected->reservationResult : std::nullopt;
}

NavigationServiceOutput NavigationService::update(NavigationAgentHandle agent,
                                                  const MovementState& state,
                                                  float deltaTime) {
    if (!implementation_)
        return {};
    auto* selected = implementation_->resolve(agent);
    if (!selected)
        return implementation_->output(agent, nullptr);
    if (!state.valid() || !std::isfinite(deltaTime) || deltaTime <= 0.0F) {
        implementation_->fail(
            *selected, PathStatus::invalidRequest, "invalid navigation service update state");
        return implementation_->output(agent, selected);
    }

    // Reject unsupported physical execution before an action handler can be called. A binding
    // survives replanning, so every newly installed route must satisfy this contract too.
    if (selected->reservationExecution && selected->plan
        && (selected->plan->segmentCount() != 1 || selected->plan->departure(0))) {
        selected->reservationResult =
            NavigationReservationConflict{ReservationStatus::invalidRequest};
        implementation_->fail(*selected,
                              PathStatus::invalidRequest,
                              "reservation execution requires a single locomotion span");
        return implementation_->output(agent, selected);
    }
    if (selected->state == NavigationServiceState::executingTransition) {
        if (!selected->actionExecution || !selected->plan
            || !selected->plan->departure(selected->segmentIndex)) {
            implementation_->fail(*selected,
                                  PathStatus::invalidRequest,
                                  "transition execution state is inconsistent");
            return implementation_->output(agent, selected);
        }
        const NavigationActionStatus actionStatus = implementation_->actions.update(
            *selected->actionExecution, state.position, deltaTime, state.support);
        if (actionStatus == NavigationActionStatus::running)
            return implementation_->output(agent, selected);
        static_cast<void>(implementation_->actions.release(*selected->actionExecution));
        selected->actionExecution.reset();
        if (actionStatus != NavigationActionStatus::succeeded) {
            const bool timedOut = actionStatus == NavigationActionStatus::timedOut;
            // Preserve the execution failure: an expired physical action is not a missing route.
            implementation_->fail(*selected,
                                  timedOut ? PathStatus::timedOut : PathStatus::noPath,
                                  actionStatus == NavigationActionStatus::invalidLanding
                                      ? "action succeeded without required observed landing support"
                                  : timedOut ? "semantic transition execution timed out"
                                             : "semantic transition execution failed");
            return implementation_->output(agent, selected);
        }
        if (!implementation_->activateSegment(*selected, selected->segmentIndex + 1)) {
            implementation_->fail(
                *selected, PathStatus::invalidRequest, "next provider segment is not executable");
        } else if (const auto* plan = selected->controller.motionPlan();
                   plan && plan->constraint()
                   && (!plan->constraint()->contains(state.position)
                       || (plan->clearanceRadius() > 0.0F
                           && !plan->constraint()->permitsSegment(
                               state.position, state.position, plan->clearanceRadius())))) {
            // Host success confirms the physical action. It does not permit resuming motion on
            // a different floor or outside the destination's certified support surface.
            implementation_->fail(*selected,
                                  PathStatus::noPath,
                                  "action succeeded outside the destination certified support");
        } else if (!implementation_->remainingRouteCurrent(*selected, selected->segmentIndex)) {
            // Validate the acknowledged landing against the original contract first. A newer
            // mesh must not turn a wrong-floor acknowledgement into an automatic recovery.
            implementation_->fail(*selected,
                                  PathStatus::staleVolume,
                                  "remaining route publication changed during action execution");
        }
        return implementation_->output(agent, selected);
    }

    if (selected->state != NavigationServiceState::followingPath)
        return implementation_->output(agent, selected);

    if (selected->observation.noLocomotion || selected->observation.replanOnDeviation) {
        if (!implementation_->routeCurrent(selected->route)) {
            implementation_->fail(
                *selected, PathStatus::staleVolume, "observed route publication changed");
            return implementation_->output(agent, selected);
        }
        implementation_->observe(*selected, state.position, deltaTime);
        if (selected->observation.noLocomotion || selected->replanRequired)
            return implementation_->output(agent, selected);
    }
    if (!implementation_->remainingRouteCurrent(*selected, selected->segmentIndex)) {
        implementation_->fail(*selected,
                              PathStatus::staleVolume,
                              "active motion plan provider or transition publication changed");
        return implementation_->output(agent, selected);
    }

    MovementCommand movement = selected->controller.update(state, deltaTime);
    if (!movement.valid) {
        implementation_->fail(
            *selected, PathStatus::noPath, "movement controller rejected the active path segment");
        return implementation_->output(agent, selected);
    }
    if (selected->reservationExecution) {
        const auto& execution = *selected->reservationExecution;
        const auto clock = execution.table->info();
        selected->reservationResult = execution.table->checkStep(
            execution.revision,
            execution.identity,
            execution.radius,
            {state.position + execution.centerOffset, clock.seconds},
            {state.position + movement.desiredVelocity * deltaTime + execution.centerOffset,
             clock.seconds + static_cast<double>(deltaTime)});
        if (selected->reservationResult->status != ReservationStatus::success) {
            // No implicit release or geometric replan: neither operation makes the physical
            // agent disappear, nor authorizes a replacement space-time allocation.
            implementation_->fail(*selected,
                                  PathStatus::invalidRequest,
                                  "movement rejected by reservation execution gate");
            return implementation_->output(agent, selected);
        }
    }
    if (!movement.reachedPathEnd)
        return implementation_->output(agent, selected, std::move(movement));

    selected->controller.clear();
    const auto* departure =
        selected->plan ? selected->plan->departure(selected->segmentIndex) : nullptr;
    if (!departure) {
        selected->state = NavigationServiceState::succeeded;
        selected->message = "destination reached";
        return implementation_->output(agent, selected, std::move(movement));
    }

    const TransitionTraversal& transition = *departure;
    if (!transition.action.valid() && !transition.providerLink) {
        if (transition.constraint.motion != NavigationTransitionMotion::unconstrained) {
            implementation_->fail(*selected,
                                  PathStatus::invalidRequest,
                                  "constrained transition has no semantic action handler");
        } else if (!implementation_->activateSegment(*selected, selected->segmentIndex + 1)) {
            implementation_->fail(
                *selected, PathStatus::invalidRequest, "next provider segment is not executable");
        }
        return implementation_->output(agent, selected);
    }

    if (!selected->profile.supports(transition.action)) {
        implementation_->fail(*selected,
                              PathStatus::invalidRequest,
                              "agent does not support the selected traversal action");
        return implementation_->output(agent, selected);
    }
    try {
        selected->actionExecution =
            implementation_->actions.begin(selected->request, transition, state.position);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        implementation_->fail(*selected,
                              PathStatus::budgetExceeded,
                              "action execution retained-payload budget exceeded");
        return implementation_->output(agent, selected);
    }
    if (!selected->actionExecution) {
        implementation_->fail(
            *selected, PathStatus::noPath, "no available handler for semantic transition");
        return implementation_->output(agent, selected);
    }
    selected->state = NavigationServiceState::executingTransition;
    return implementation_->output(agent, selected);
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
                                   selected->segmentIndex};
}

bool NavigationService::completeAction(NavigationAgentHandle agent,
                                       NavigationActionExecutionId execution,
                                       NavigationMoveRequestId request,
                                       NavigationActionStatus outcome) {
    const auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    return selected && selected->state == NavigationServiceState::executingTransition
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

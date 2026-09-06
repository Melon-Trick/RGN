#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/observability/navigation_diagnostics.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/providers/multi_domain_planner.h>
#include <beyond_the_stars/navigation/providers/navigation_transition_generator.h>
#include <beyond_the_stars/navigation/runtime/agent_route_planner.h>
#include <beyond_the_stars/navigation/runtime/navigation_service.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <atomic>
#include <chrono>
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

struct NavigationService::Implementation {
    struct Agent {
        Agent(NavigationAgentProfile selectedProfile, MovementControllerSettings movementSettings)
            : profile(std::move(selectedProfile)), controller(profile, movementSettings),
              motionSettings(movementSettings.motionPlan) {}

        NavigationAgentProfile profile;
        /// Serializes request publication against the one operation explicitly allowed from a
        /// second thread: cooperative cancellation of an in-flight plan.
        std::mutex requestMutex;
        std::shared_ptr<std::atomic_bool> planningCancellation;
        MovementController controller;
        MotionPlanSettings motionSettings;
        NavigationServiceState state{NavigationServiceState::idle};
        NavigationMoveRequestId request{};
        Vec3 destination{};
        PathStatus pathStatus{PathStatus::invalidRequest};
        MultiDomainPathResult route;
        std::optional<MotionPlan> plan;
        std::size_t segmentIndex{};
        std::optional<NavigationActionExecutionId> actionExecution;
        std::string message;
    };

    struct AgentSlot {
        std::uint32_t generation{1};
        std::unique_ptr<Agent> value;
    };

    explicit Implementation(NavigationServiceSettings selected)
        : settings(std::move(selected)), planner(settings.automaticTransitions),
          diagnostics(settings.maximumDiagnosticRecords) {}

    [[nodiscard]] Agent* resolve(NavigationAgentHandle handle) {
        if (!handle || handle.index() >= agents.size())
            return nullptr;
        AgentSlot& slot = agents[handle.index()];
        return slot.generation == handle.generation() ? slot.value.get() : nullptr;
    }

    [[nodiscard]] const Agent* resolve(NavigationAgentHandle handle) const {
        if (!handle || handle.index() >= agents.size())
            return nullptr;
        const AgentSlot& slot = agents[handle.index()];
        return slot.generation == handle.generation() ? slot.value.get() : nullptr;
    }

    void log(NavigationLogLevel level, const std::string& message) {
        diagnostics.log(level, "navigation-service", message);
    }

    void stopAction(Agent& agent) {
        if (!agent.actionExecution)
            return;
        static_cast<void>(actions.cancel(*agent.actionExecution));
        static_cast<void>(actions.release(*agent.actionExecution));
        agent.actionExecution.reset();
    }

    void resetRequest(Agent& agent) {
        stopAction(agent);
        agent.controller.clear();
        agent.route = {};
        agent.plan.reset();
        agent.segmentIndex = 0;
        agent.message.clear();
    }

    bool activateSegment(Agent& agent, std::size_t index) {
        auto segment = agent.plan ? agent.plan->segment(index) : std::nullopt;
        if (!segment || !agent.controller.setMotionPlan(std::move(*segment)))
            return false;
        agent.segmentIndex = index;
        agent.state = NavigationServiceState::followingPath;
        return true;
    }

    void fail(Agent& agent, PathStatus pathStatus, std::string message) {
        stopAction(agent);
        agent.controller.clear();
        agent.state = NavigationServiceState::failed;
        agent.pathStatus = pathStatus;
        agent.message = std::move(message);
        log(NavigationLogLevel::error, agent.message);
    }

    NavigationServiceOutput
    output(NavigationAgentHandle handle, const Agent* agent, MovementCommand movement = {}) const {
        NavigationServiceOutput result;
        result.agent = handle;
        result.movement = std::move(movement);
        if (!agent) {
            result.state = NavigationServiceState::failed;
            result.message = "unknown or stale navigation agent";
            return result;
        }
        result.request = agent->request;
        result.state = agent->state;
        result.progress = agent->controller.progress();
        result.pathStatus = agent->pathStatus;
        result.destination = agent->destination;
        result.segmentIndex = agent->segmentIndex;
        result.segmentCount = agent->plan ? agent->plan->segmentCount() : 0;
        result.message = agent->message;
        if (agent->state == NavigationServiceState::executingTransition && agent->plan)
            if (const auto* departure = agent->plan->departure(agent->segmentIndex))
                result.transition = *departure;
        return result;
    }

    NavigationServiceSettings settings;
    MultiDomainPlanner planner;
    NavigationActionSystem actions;
    NavigationDiagnostics diagnostics;
    std::vector<AgentSlot> agents;
    NavigationMoveRequestId nextRequest{1};
    std::size_t liveAgents{};
};

NavigationService::NavigationService(NavigationServiceSettings settings) {
    if (settings.valid())
        implementation_ = std::make_unique<Implementation>(std::move(settings));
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
                                 MovementControllerSettings movementSettings) {
    if (!implementation_ || !profile.valid() || !movementSettings.valid())
        return std::nullopt;
    for (std::size_t index = 0; index < implementation_->agents.size(); ++index) {
        auto& slot = implementation_->agents[index];
        if (slot.value)
            continue;
        slot.value = std::make_unique<Implementation::Agent>(profile, movementSettings);
        ++implementation_->liveAgents;
        return NavigationAgentHandle{static_cast<std::uint32_t>(index), slot.generation};
    }
    if (implementation_->agents.size()
        >= static_cast<std::size_t>(NavigationAgentHandle::invalidIndex))
        return std::nullopt;
    Implementation::AgentSlot slot;
    slot.value = std::make_unique<Implementation::Agent>(std::move(profile), movementSettings);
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
    slot.generation =
        slot.generation == std::numeric_limits<std::uint32_t>::max() ? 1 : slot.generation + 1;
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

std::optional<NavigationMoveRequestId>
NavigationService::navigate(NavigationAgentHandle agent,
                            Vec3 currentPosition,
                            Vec3 destination,
                            NavigationServiceRequestSettings settings) {
    if (!implementation_ || !currentPosition.finite() || !destination.finite() || !settings.valid())
        return std::nullopt;
    auto* selected = implementation_->resolve(agent);
    if (!selected || implementation_->nextRequest == 0
        || implementation_->nextRequest == std::numeric_limits<NavigationMoveRequestId>::max())
        return std::nullopt;

    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    NavigationMoveRequestId request{};
    NavigationAgentProfile profile;
    {
        std::scoped_lock lock(selected->requestMutex);
        implementation_->resetRequest(*selected);
        selected->request = implementation_->nextRequest++;
        selected->destination = destination;
        selected->planningCancellation = cancellation;
        request = selected->request;
        profile = selected->profile;
    }
    AgentRouteQuery query;
    query.start = currentPosition;
    query.goal = destination;
    query.agent = std::move(profile);
    query.pathfinding = std::move(settings.pathfinding);
    query.pathfinding.execution.addRuntimeCancellationFlag(cancellation);
    query.routing = std::move(settings.routing);
    MultiDomainPathResult route = AgentRoutePlanner(implementation_->planner).findPath(query);

    // Fitting may be expensive. Do not hold requestMutex: cancellation must remain callable while
    // preparing a plan, and the cancellation check below prevents publishing abandoned work.
    std::optional<MotionPlan> prepared;
    if (route && !route.segments.empty() && !cancellation->load(std::memory_order_relaxed))
        prepared = MotionPlan::buildRoute(
            route,
            std::max(selected->profile.radius, query.pathfinding.traversal.agentRadius),
            selected->profile.height,
            selected->motionSettings,
            query.pathfinding.execution,
            [&](NavProviderId providerId, const Path& path) {
                const auto provider = implementation_->planner.provider(providerId);
                return provider ? provider->captureMotionConstraint(path) : nullptr;
            });

    std::scoped_lock lock(selected->requestMutex);
    selected->planningCancellation.reset();
    if (query.pathfinding.execution.cancellationRequested()
        || route.query.status == PathStatus::cancelled) {
        selected->route = {};
        selected->pathStatus = PathStatus::cancelled;
        selected->state = NavigationServiceState::cancelled;
        selected->message = "navigation request cancelled during planning";
        return request;
    }
    if (std::chrono::steady_clock::now() >= query.pathfinding.execution.deadline) {
        implementation_->fail(*selected,
                              PathStatus::timedOut,
                              "navigation deadline expired during motion preparation");
        return request;
    }
    selected->route = std::move(route);
    selected->plan = std::move(prepared);
    selected->pathStatus = selected->route.query.status;
    if (!selected->route) {
        implementation_->fail(*selected,
                              selected->route.query.status,
                              selected->route.query.message.empty()
                                  ? "navigation route failed"
                                  : selected->route.query.message);
        return request;
    }
    if (selected->route.segments.empty() || !implementation_->activateSegment(*selected, 0)) {
        implementation_->fail(
            *selected, PathStatus::invalidRequest, "route contains no executable provider segment");
        return request;
    }
    selected->message.clear();
    implementation_->log(NavigationLogLevel::information, "navigation route accepted");
    return request;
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
        selected->message = "navigation cancellation requested";
        return true;
    }
    implementation_->stopAction(*selected);
    selected->controller.clear();
    selected->plan.reset();
    selected->state = NavigationServiceState::cancelled;
    selected->message = "navigation request cancelled";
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

    if (selected->state == NavigationServiceState::executingTransition) {
        if (!selected->actionExecution || !selected->plan
            || !selected->plan->departure(selected->segmentIndex)) {
            implementation_->fail(*selected,
                                  PathStatus::invalidRequest,
                                  "transition execution state is inconsistent");
            return implementation_->output(agent, selected);
        }
        const NavigationActionStatus actionStatus =
            implementation_->actions.update(*selected->actionExecution, state.position, deltaTime);
        if (actionStatus == NavigationActionStatus::running)
            return implementation_->output(agent, selected);
        static_cast<void>(implementation_->actions.release(*selected->actionExecution));
        selected->actionExecution.reset();
        if (actionStatus != NavigationActionStatus::succeeded) {
            implementation_->fail(
                *selected, PathStatus::noPath, "semantic transition execution failed");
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
        }
        return implementation_->output(agent, selected);
    }

    if (selected->state != NavigationServiceState::followingPath)
        return implementation_->output(agent, selected);

    MovementCommand movement = selected->controller.update(state, deltaTime);
    if (!movement.valid) {
        implementation_->fail(
            *selected, PathStatus::noPath, "movement controller rejected the active path segment");
        return implementation_->output(agent, selected);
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
    selected->actionExecution =
        implementation_->actions.begin(selected->request, transition, state.position);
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

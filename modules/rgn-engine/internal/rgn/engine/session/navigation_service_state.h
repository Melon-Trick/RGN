#pragma once

#include <rgn/engine/agents/navigation_observation_settings.h>
#include <rgn/engine/diagnostics/navigation_diagnostics.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/framework/memory/budget_allocator.h>
#include <rgn/framework/memory/owned_budget_memory_resource.h>
#include <rgn/framework/registry/slot_generation.h>
#include <rgn/motion/actions/navigation_action_prediction.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace rgn {

// Private session ownership and state transitions shared by request planning and agent execution.
// Mutation remains serialized by NavigationService's caller, except cooperative request
// cancellation.
struct NavigationService::Implementation {
    struct StepContext;
    struct ActionStep;
    struct MovementStep;
    struct Agent {
        Agent(NavigationAgentProfile selectedProfile,
              const MovementControllerSettings& movementSettings,
              NavigationObservationSettings selectedObservation)
            : profile(std::move(selectedProfile)), controller(profile, movementSettings),
              controllerSettings(movementSettings), observation(selectedObservation),
              observedProgress(movementSettings.progress),
              arrivalTolerance(movementSettings.effectiveArrivalTolerance()) {}

        NavigationAgentProfile profile;
        /// Serializes request publication against the one operation explicitly allowed from a
        /// second thread: cooperative cancellation of an in-flight plan.
        std::mutex requestMutex;
        std::shared_ptr<std::atomic_bool> planningCancellation;
        MovementController controller;
        std::shared_ptr<NavigationDomainRoutes> retainedRouting;
        std::optional<NavigationReservationExecution> reservationExecution;
        std::optional<NavigationReservationConflict> reservationResult;
        bool reservationRecoverable{};
        std::shared_ptr<const void> formationExecution;
        MovementControllerSettings controllerSettings;
        NavigationObservationSettings observation;
        NavigationProgressMonitor observedProgress;
        float arrivalTolerance{};
        float observationSeconds{};
        std::size_t observedEdge{};
        bool replanRequired{};
        NavigationServiceState state{NavigationServiceState::idle};
        NavigationMoveRequestId request{};
        // Structural publication identity, never a work/time budget. One fixed
        // uint64 per agent, included in its existing sizeof(Agent) admission.
        // Reuse the shared nonwrapping generation contract; zero retires receipts
        // permanently while ordinary public execution can continue unchanged.
        std::uint64_t completionGeneration{1};
        void invalidateMovementCompletion() noexcept {
            static_cast<void>(foundation_detail::retireSlotGeneration(completionGeneration));
        }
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
        foundation_detail::BudgetUniquePtr<Agent> value;
    };

    explicit Implementation(NavigationServiceSettings selected,
                            std::shared_ptr<RetainedMemoryBudget> budget)
        : settings(std::move(selected)), planner(settings.automaticTransitions, budget),
          actions(budget), diagnostics(settings.maximumDiagnosticRecords),
          retainedBudget(std::move(budget)), agentMemory(retainedBudget),
          agents(agentMemory.get()) {}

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

    void log(NavigationLogLevel level, std::string_view message) noexcept {
        diagnostics.log(level, "navigation-service", message);
    }

    // Diagnostics are optional under heap pressure; the terminal state is not. In particular,
    // never let copying a provider's error message interrupt request publication or cancellation.
    static void setDiagnostic(std::string& target, std::string_view message) noexcept {
        try {
            target.assign(message);
        } catch (...) {
            target.clear();
        }
    }

    void stopAction(Agent& agent) {
        if (!agent.actionExecution)
            return;
        static_cast<void>(actions.cancel(*agent.actionExecution));
        static_cast<void>(actions.release(*agent.actionExecution));
        agent.actionExecution.reset();
    }

    void resetRequest(Agent& agent) {
        agent.invalidateMovementCompletion();
        stopAction(agent);
        agent.formationExecution.reset();
        agent.controller.clear();
        agent.reservationResult.reset();
        agent.reservationRecoverable = false;
        agent.route = {};
        agent.plan.reset();
        agent.segmentIndex = 0;
        agent.observedEdge = 0;
        agent.observationSeconds = 0;
        agent.replanRequired = false;
        agent.observedProgress.reset();
        agent.message.clear();
    }

    /// Publication after candidate validation/admission. Preserve request identity and host state.
    static void installPreparedRoute(Agent& agent,
                                     MovementController controller,
                                     MultiDomainPathResult route,
                                     std::optional<MotionPlan> plan) noexcept {
        static_assert(std::is_nothrow_move_assignable_v<MovementController>);
        static_assert(std::is_nothrow_move_assignable_v<MultiDomainPathResult>);
        static_assert(std::is_nothrow_move_assignable_v<std::optional<MotionPlan>>);
        agent.invalidateMovementCompletion();
        agent.controller = std::move(controller);
        agent.route = std::move(route);
        agent.plan = std::move(plan);
        agent.segmentIndex = agent.observedEdge = 0;
        agent.observationSeconds = 0;
        agent.observedProgress.reset();
        agent.replanRequired = false;
        agent.state = NavigationServiceState::followingPath;
        agent.pathStatus = PathStatus::success;
        agent.message.clear();
    }

    bool activateSegment(Agent& agent, std::size_t index) {
        const bool braking = agent.controller.isBraking();
        auto segment = agent.plan ? agent.plan->segment(index) : std::nullopt;
        if (!segment
            || !agent.controller.setMotionPlan(std::move(*segment),
                                               index + 1 == agent.plan->segmentCount()))
            return false;
        agent.controller.braking(braking);
        agent.invalidateMovementCompletion();
        agent.segmentIndex = index;
        agent.state = NavigationServiceState::followingPath;
        return true;
    }

    /// Capture either the live cursor or an uncommitted candidate route. Candidate controllers
    /// start on their first segment; no live action, route or reservation is changed.
    /// Shared isolated playback with optional per-edge query provenance for traffic scoring.
    [[nodiscard]] static NavigationDrivenSchedule
    forecastDrivenPlayback(const NavigationService& source,
                           NavigationAgentHandle handle,
                           const NavigationDrivenForecast& initial,
                           const NavigationMotionScheduleSettings& settings,
                           std::vector<TrajectoryConstraintStamp>* stamps = nullptr,
                           const QueryControl& execution = {});

    [[nodiscard]] static NavigationMotionSchedule
    forecastPlayback(const NavigationService& source,
                     NavigationAgentHandle handle,
                     const MovementState& initial,
                     const NavigationMotionScheduleSettings& settings,
                     const NavigationActionPredictor& actions,
                     std::vector<TrajectoryConstraintStamp>* stamps = nullptr,
                     const QueryControl& execution = {});

    [[nodiscard]] std::unique_ptr<NavigationService>
    snapshotPlayback(NavigationAgentHandle handle,
                     const MultiDomainPathResult* route = nullptr,
                     const MotionPlan* plan = nullptr,
                     NavigationMoveRequestId request = 0) const;

    // Only not-yet-consumed provider ranges matter. An action already handed to the host keeps
    // its request/execution identity; this guard runs before walking or after action completion.
    [[nodiscard]] bool routeProvidersCurrent(const MultiDomainPathResult& route,
                                             std::size_t firstPoint = 0,
                                             NavProviderId firstProvider = 0) const {
        for (const auto& segment : route.segments) {
            if (segment.lastPathPoint < firstPoint
                || (firstProvider != 0 && segment.lastPathPoint == firstPoint
                    && segment.provider != firstProvider))
                continue;
            const auto source = segment.providerSnapshot.lock();
            const auto current = playbackSnapshot ? source : planner.provider(segment.provider);
            if (!source || source != current
                || current->queryRevision() != segment.providerRevision)
                return false;
        }
        return true;
    }

    [[nodiscard]] bool routeCurrent(const MultiDomainPathResult& route) const {
        if (!routeProvidersCurrent(route))
            return false;
        for (const auto& transition : route.transitions)
            if (!playbackSnapshot && !planner.transitionCurrent(transition))
                return false;
        return true;
    }

    [[nodiscard]] bool remainingRouteCurrent(const Agent& agent, std::size_t index) const {
        const auto range = agent.plan ? agent.plan->segmentRange(index) : std::nullopt;
        if (!range || !routeProvidersCurrent(agent.route, range->firstPathPoint, range->provider))
            return false;
        // Explicit inter-provider departures survive MotionPlan fitting. Walk the execution
        // order, not geometric indices: coincident endpoints and repeated providers are legal.
        // Completed/engaged departures are excluded once the destination segment is activated.
        for (std::size_t current = index; current < agent.plan->segmentCount(); ++current) {
            const auto* departure = agent.plan->departure(current);
            if (departure && departure->transition != 0 && !playbackSnapshot
                && !planner.transitionCurrent(*departure))
                return false;
        }
        return true;
    }

    void observe(Agent& agent, Vec3 position, float deltaTime);

    void fail(Agent& agent, PathStatus pathStatus, std::string_view message) {
        agent.reservationRecoverable = false;
        stopAction(agent);
        agent.formationExecution.reset();
        agent.controller.clear();
        agent.state = NavigationServiceState::failed;
        agent.pathStatus = pathStatus;
        setDiagnostic(agent.message, message);
        log(NavigationLogLevel::error, agent.message);
    }

    NavigationServiceOutput
    output(NavigationAgentHandle handle, const Agent* agent, MovementCommand movement = {}) const {
        NavigationServiceOutput result;
        result.agent = handle;
        result.movement = std::move(movement);
        if (!agent) {
            result.state = NavigationServiceState::failed;
            setDiagnostic(result.message, "unknown or stale navigation agent");
            return result;
        }
        result.request = agent->request;
        result.state = agent->state;
        result.progress = agent->observation.noLocomotion ? agent->observedProgress.snapshot()
                                                          : agent->controller.progress();
        result.replanRequired =
            agent->replanRequired && agent->state == NavigationServiceState::followingPath;
        result.pathStatus = agent->pathStatus;
        result.destination = agent->destination;
        result.segmentIndex = agent->segmentIndex;
        result.segmentCount = agent->observation.noLocomotion ? agent->route.segments.size()
                              : agent->plan                   ? agent->plan->segmentCount()
                                                              : 0;
        setDiagnostic(result.message, agent->message);
        if (agent->state == NavigationServiceState::executingTransition && agent->plan)
            if (const auto* departure = agent->plan->departure(agent->segmentIndex))
                result.transition = *departure;
        return result;
    }

    NavigationServiceSettings settings;
    MultiDomainPlanner planner;
    NavigationActionSystem actions;
    NavigationDiagnostics diagnostics;
    std::shared_ptr<RetainedMemoryBudget> retainedBudget;
    // Single-owner mutation contract covers allocation and destruction; cancel does not touch
    // these buffers. Declare the resource before all borrowers so it outlives their deallocation.
    foundation_detail::OwnedBudgetMemoryResource agentMemory;
    foundation_detail::BudgetVector<AgentSlot> agents;
    NavigationMoveRequestId nextRequest{1};
    std::size_t liveAgents{};
    bool playbackSnapshot{};
    std::vector<std::shared_ptr<const INavigationProvider>> playbackProviders;
};

} // namespace rgn

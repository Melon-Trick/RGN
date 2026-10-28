#include <rgn/engine/agents/destination_queue.h>
#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_frame.h>
#include <rgn/engine/navigation_engine_runtime.h>
#include <rgn/engine/navigation_engine_scheduler.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_state.h>
#include <rgn/engine/navigation_engine_traffic.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/engine/navigation_playback.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/framework/memory/reserve_capacity.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <atomic>
#include <cmath>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "rgn/planning/incremental/navigation_domain_routes.h"

namespace rgn {
namespace {

NavigationEngineFrame failedFrame(NavigationEngineAgentHandle agent, std::string message) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    frame.message = std::move(message);
    return frame;
}

NavigationEngineFrame requestFrame(NavigationEngineAgentHandle agent,
                                   const engine_detail::AgentRuntime& runtime,
                                   const engine_detail::AsyncRequestState& request) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    const auto* destination = runtime.destinations.current();
    frame.destination = destination ? *destination : Vec3{};
    frame.state = NavigationEngineAgentState::awaitingPath;
    frame.message = "navigation request queued or planning";
    if (request.ready()) {
        const auto result = request.result();
        frame.state = request.state() == NavigationEngineRequestState::cancelled
                          ? NavigationEngineAgentState::cancelled
                          : NavigationEngineAgentState::failed;
        frame.pathStatus = result ? result->pathStatus : PathStatus::cancelled;
        frame.request = result ? result->request : 0;
        frame.message = result ? result->message : "navigation request cancelled before planning";
        if (frame.pathStatus == PathStatus::staleVolume)
            frame.state = NavigationEngineAgentState::awaitingPath;
    }
    return frame;
}

// Called under operationMutex before recovery dispatch. Observing a request updates
// only its existing runtime; late stale completion retires the token and retains intent.
std::optional<NavigationEngineFrame> observeRequest(NavigationEngineAgentHandle agent,
                                                    engine_detail::AgentRuntime* runtime,
                                                    Vec3 position) {
    if (!runtime)
        return {};
    runtime->lastPosition = position;
    runtime->hasObservation = true;
    const auto request = runtime->asyncRequest.load();
    if (!request)
        return {};
    if (request->ready() && request->state() == NavigationEngineRequestState::succeeded) {
        runtime->asyncRequest.store({});
        return {};
    }
    auto frame = requestFrame(agent, *runtime, *request);
    if (request->ready() && frame.pathStatus == PathStatus::staleVolume) {
        runtime->pendingRepath = true;
        runtime->asyncRequest.store({});
    }
    return frame;
}

// Called under operationMutex after the session has consumed the current observation.
// An invalidation is only a pending intent: a terminal execution refusal supersedes
// it. Only the existing stale-source/deviation policy or a completed destination
// may arm recovery here; a physical/action failure cannot authorize another query.
NavigationEngineFrame executionFrame(NavigationEngineAgentHandle agent,
                                     engine_detail::AgentRuntime* runtime,
                                     NavigationServiceOutput output) {
    if (!runtime)
        return engine_detail::playbackFrame(agent, std::move(output));
    if (output.state == NavigationServiceState::failed)
        runtime->pendingRepath = false;
    if ((output.replanRequired
         || (output.state == NavigationServiceState::failed
             && output.pathStatus == PathStatus::staleVolume))
        && runtime->destinations.current()) {
        runtime->pendingRepath = true;
        auto frame = engine_detail::playbackFrame(agent, std::move(output));
        frame.state = NavigationEngineAgentState::awaitingPath;
        return frame;
    }
    if (output.state == NavigationServiceState::succeeded && runtime->destinations.advance()) {
        const auto* next = runtime->destinations.current();
        if (!next)
            return failedFrame(agent, "destination queue advanced without a next destination");
        runtime->pendingRepath = true;
        auto frame = engine_detail::playbackFrame(agent, std::move(output));
        frame.state = NavigationEngineAgentState::awaitingPath;
        frame.movement = {};
        frame.destination = *next;
        return frame;
    }
    return engine_detail::playbackFrame(agent, std::move(output));
}

} // namespace

bool NavigationEngine::setRetainedRouting(NavigationEngineAgentHandle agent,
                                          std::shared_ptr<NavigationDomainRoutes> routing) {
    if (!implementation_)
        return false;
    std::scoped_lock lock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding
           && implementation_->service.setRetainedRouting(binding->serviceAgent,
                                                          std::move(routing));
}

bool NavigationEngine::setBraking(NavigationEngineAgentHandle agent, bool braking) {
    if (!implementation_)
        return false;
    std::scoped_lock lock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding && binding->runtime && !binding->runtime->pendingRepath
           && !binding->runtime->asyncRequest.load()
           && implementation_->service.setBraking(binding->serviceAgent, braking);
}

bool NavigationEngine::setReservationExecution(
    NavigationEngineAgentHandle agent, std::optional<NavigationReservationExecution> execution) {
    if (!implementation_)
        return false;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding
        || !implementation_->service.setReservationExecution(binding->serviceAgent,
                                                             std::move(execution)))
        return false;
    if (binding->runtime)
        binding->runtime->groupTrafficClock.reset();
    return true;
}

std::optional<NavigationReservationConflict>
NavigationEngine::reservationExecutionStatus(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding ? implementation_->service.reservationExecutionStatus(binding->serviceAgent)
                   : std::nullopt;
}

std::optional<NavigationEngineAgentHandle>
NavigationEngine::createAgent(const NavigationAgentSettings& settings) {
    if (!implementation_ || !settings.valid())
        return std::nullopt;
    // Prepare every fallible Engine allocation before publishing the Service agent. The same
    // staged registry contract used for regions makes the remaining handle commit non-allocating.
    auto runtime = std::allocate_shared<engine_detail::AgentRuntime>(
        foundation_detail::SharedBudgetAllocator<engine_detail::AgentRuntime>(
            implementation_->retention->retainedBudget.get()),
        implementation_->retention->retainedBudget.get());
    runtime->settings = settings;
    runtime->movementSettings = settings.tracking;
    std::scoped_lock operationLock(implementation_->operationMutex);
    foundation_detail::reserveGeometrically(implementation_->liveAgents,
                                            implementation_->liveAgents.size() + 1);
    auto slots = implementation_->agents.beginInsertion(1);
    if (!slots.valid())
        return std::nullopt;
    const auto serviceAgent = implementation_->service.registerAgent(
        settings.profile(), settings.tracking, settings.observation);
    if (!serviceAgent)
        return std::nullopt;
    const auto agent = slots.insert({*serviceAgent, std::move(runtime)});
    if (!agent) {
        static_cast<void>(implementation_->service.unregisterAgent(*serviceAgent));
        return std::nullopt;
    }
    implementation_->liveAgents.push_back(*agent);
    slots.commit();
    return agent;
}

bool NavigationEngine::destroyAgent(NavigationEngineAgentHandle agent) {
    if (!implementation_)
        return false;
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return false;
    if (binding->runtime) {
        const auto request = binding->runtime->asyncRequest.load();
        if (request && !request->ready()) {
            static_cast<void>(request->cancel());
            request->wait();
        }
    }
    std::scoped_lock operationLock(implementation_->operationMutex);
    if (!implementation_->service.unregisterAgent(binding->serviceAgent)
        || !implementation_->agents.erase(agent))
        return false;
    std::erase(implementation_->liveAgents, agent);
    return true;
}

NavigationStartResult NavigationEngine::navigate(NavigationEngineAgentHandle agent,
                                                 Vec3 currentPosition,
                                                 Vec3 destination) {
    return navigate(agent, currentPosition, destination, {});
}

NavigationStartResult NavigationEngine::navigate(NavigationEngineAgentHandle agent,
                                                 Vec3 currentPosition,
                                                 Vec3 destination,
                                                 const NavigationRequestSettings& settings) {
    return navigateThrough(
        agent, currentPosition, std::span<const Vec3>{&destination, 1}, settings);
}

NavigationStartResult NavigationEngine::navigateThrough(NavigationEngineAgentHandle agent,
                                                        Vec3 currentPosition,
                                                        std::span<const Vec3> destinations,
                                                        const NavigationRequestSettings& settings) {
    if (!implementation_ || !currentPosition.finite() || !settings.valid())
        return {NavigationEngineStatus::invalidInput,
                {},
                PathStatus::invalidRequest,
                "agent, positions or request settings are invalid"};
    runtime_detail::DestinationQueue preparedDestinations(
        implementation_->retention->retainedBudget.get());
    if (!preparedDestinations.reset(destinations))
        return {NavigationEngineStatus::invalidInput,
                0,
                PathStatus::invalidRequest,
                "multi-waypoint request is empty or contains a non-finite destination"};
    NavigationRequestSettings preparedSettings = settings;
    static_assert(std::is_nothrow_move_assignable_v<NavigationRequestSettings>);
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return {NavigationEngineStatus::notFound,
                {},
                PathStatus::invalidRequest,
                "unknown or stale navigation agent"};
    auto work = engine_detail::ServicePlanning::begin(
        implementation_->service,
        binding->serviceAgent,
        currentPosition,
        *preparedDestinations.current(),
        engine_detail::captureRequestSettings(*implementation_, settings));
    if (!work) {
        NavigationServiceOutput output = implementation_->service.status(binding->serviceAgent);
        return {NavigationEngineStatus::noRoute, {}, output.pathStatus, std::move(output.message)};
    }
    // Service accepted the prepared request. Commit the complete host intent before search;
    // neither a late queue allocation nor an unaccepted replacement can discard the old request.
    const auto request = work->request;
    if (binding->runtime) {
        const auto previous = binding->runtime->asyncRequest.load();
        if (previous && !previous->ready())
            static_cast<void>(previous->cancel());
        binding->runtime->asyncRequest.store({});
        binding->runtime->lastPosition = currentPosition;
        binding->runtime->hasObservation = true;
        binding->runtime->requestSettings = std::move(preparedSettings);
        binding->runtime->pendingRepath = false;
        binding->runtime->formationSlot = 0;
        binding->runtime->destinations.swap(preparedDestinations);
    }
    engine_detail::ServicePlanning::prepare(implementation_->service, *work);
    static_cast<void>(
        engine_detail::ServicePlanning::publish(implementation_->service, std::move(*work)));
    NavigationServiceOutput output = implementation_->service.status(binding->serviceAgent);
    if (output.state == NavigationServiceState::failed)
        return {output.pathStatus == PathStatus::budgetExceeded
                    ? NavigationEngineStatus::budgetExceeded
                    : NavigationEngineStatus::noRoute,
                request,
                output.pathStatus,
                std::move(output.message)};
    if (output.state == NavigationServiceState::cancelled)
        return {NavigationEngineStatus::cancelled,
                request,
                output.pathStatus,
                std::move(output.message)};
    return {NavigationEngineStatus::success, request, output.pathStatus, std::move(output.message)};
}

NavigationEngineRequest NavigationEngine::navigateAsync(NavigationEngineAgentHandle agent,
                                                        Vec3 currentPosition,
                                                        Vec3 destination,
                                                        const NavigationRequestSettings& settings) {
    return navigateThroughAsync(
        agent, currentPosition, std::span<const Vec3>{&destination, 1}, settings);
}

NavigationEngineRequest
NavigationEngine::navigateThroughAsync(NavigationEngineAgentHandle agent,
                                       Vec3 currentPosition,
                                       std::span<const Vec3> destinations,
                                       const NavigationRequestSettings& settings) {
    if (!implementation_ || !currentPosition.finite() || !settings.valid())
        return {};
    // All potentially allocating input preparation precedes publication. The same path handles
    // single and multiple destinations; no intermediate one-waypoint request becomes visible.
    runtime_detail::DestinationQueue preparedDestinations(
        implementation_->retention->retainedBudget.get());
    if (!preparedDestinations.reset(destinations))
        return {};
    NavigationRequestSettings preparedSettings = settings;
    static_assert(std::is_nothrow_move_assignable_v<NavigationRequestSettings>);
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding || !binding->runtime)
        return {};
    const auto previous = binding->runtime->asyncRequest.load();
    auto request = engine_detail::scheduleAgentRequest(*implementation_,
                                                       agent,
                                                       currentPosition,
                                                       *preparedDestinations.current(),
                                                       preparedSettings);
    if (!request)
        return {};
    // The worker cannot enter the agent until operationMutex is released. Commit is non-allocating.
    binding->runtime->requestSettings = std::move(preparedSettings);
    binding->runtime->destinations.swap(preparedDestinations);
    binding->runtime->lastPosition = currentPosition;
    binding->runtime->hasObservation = true;
    binding->runtime->pendingRepath = false;
    binding->runtime->formationSlot = 0;
    if (previous && !previous->ready())
        static_cast<void>(previous->cancel());
    return NavigationEngineRequest(std::move(request));
}

bool NavigationEngine::appendDestination(NavigationEngineAgentHandle agent, Vec3 destination) {
    if (!implementation_ || !destination.finite())
        return false;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding || !binding->runtime)
        return false;
    return binding->runtime->destinations.append(destination);
}

bool NavigationEngine::cancel(NavigationEngineAgentHandle agent) {
    if (!implementation_)
        return false;
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return false;
    if (binding->runtime) {
        const auto request = binding->runtime->asyncRequest.load();
        if (request && !request->ready())
            static_cast<void>(request->cancel());
    }
    std::scoped_lock operationLock(implementation_->operationMutex);
    if (binding->runtime) {
        binding->runtime->pendingRepath = false;
        binding->runtime->formationSlot = 0;
        binding->runtime->destinations.clear();
        binding->runtime->asyncRequest.store({});
    }
    return implementation_->service.cancel(binding->serviceAgent);
}

void NavigationEngine::cancelAll() {
    if (implementation_) {
        implementation_->scheduler.cancelRequests();
        std::scoped_lock operationLock(implementation_->operationMutex);
        implementation_->service.cancelAll();
        for (const auto handle : implementation_->liveAgents)
            if (const auto binding = implementation_->agents.resolve(handle);
                binding && binding->runtime) {
                binding->runtime->pendingRepath = false;
                binding->runtime->formationSlot = 0;
                binding->runtime->destinations.clear();
                binding->runtime->asyncRequest.store({});
            }
    }
}

NavigationEngineFrame NavigationEngine::updateAction(NavigationEngineAgentHandle agent,
                                                     NavigationActionExecutionId execution,
                                                     NavigationMoveRequestId request,
                                                     const MovementState& observed,
                                                     const MovementState& proposed,
                                                     float deltaTime) {
    return updateImpl(agent, observed, deltaTime, nullptr, &proposed, execution, request);
}

NavigationEngineFrame NavigationEngine::update(NavigationEngineAgentHandle agent,
                                               const MovementState& state,
                                               float deltaTime) {
    return updateImpl(agent, state, deltaTime, nullptr);
}
NavigationEngineFrame NavigationEngine::drive(NavigationEngineAgentHandle agent,
                                              const NavigationDrivenForecast& observed,
                                              float deltaTime) {
    return updateImpl(agent, observed.observed.movementState(), deltaTime, &observed);
}
NavigationEngineFrame NavigationEngine::updateImpl(NavigationEngineAgentHandle agent,
                                                   const MovementState& state,
                                                   float deltaTime,
                                                   const NavigationDrivenForecast* dynamics,
                                                   const MovementState* actionProposal,
                                                   NavigationActionExecutionId execution,
                                                   NavigationMoveRequestId actionRequest) {
    if (!implementation_)
        return failedFrame(agent, "navigation engine is invalid");
    if ((dynamics && !dynamics->valid()) || (actionProposal && !actionProposal->valid())
        || !state.valid() || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return failedFrame(agent, "invalid observed state or update interval");
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return failedFrame(agent, "unknown or stale navigation agent");
    if (actionProposal) {
        const auto pending = implementation_->service.pendingAction(binding->serviceAgent);
        if (!pending || pending->execution.id != execution
            || pending->execution.request != actionRequest)
            return failedFrame(agent, "invalid or stale external action proposal");
    }
    if (auto waiting = observeRequest(agent, binding->runtime.get(), state.position))
        return std::move(*waiting);
    if (binding->runtime && binding->runtime->pendingRepath
        && binding->runtime->destinations.current()
        && implementation_->service.status(binding->serviceAgent).state
               != NavigationServiceState::executingTransition) {
        if (engine_detail::ServicePlanning::usesReservations(implementation_->service,
                                                             binding->serviceAgent)) {
            auto frame = engine_detail::playbackFrame(
                agent, implementation_->service.status(binding->serviceAgent));
            frame.state = NavigationEngineAgentState::awaitingPath;
            frame.movement = {};
            frame.message = "reserved group requires observed-state replanning";
            return frame;
        }
        const auto request =
            engine_detail::scheduleAgentRequest(*implementation_,
                                                agent,
                                                state.position,
                                                *binding->runtime->destinations.current(),
                                                binding->runtime->requestSettings);
        if (request) {
            binding->runtime->pendingRepath = false;
            if (implementation_->service.status(binding->serviceAgent).state
                != NavigationServiceState::succeeded)
                implementation_->automaticRepaths.fetch_add(1, std::memory_order_relaxed);
            return requestFrame(agent, *binding->runtime, *request);
        }
        auto frame = engine_detail::playbackFrame(
            agent, implementation_->service.status(binding->serviceAgent));
        frame.state = NavigationEngineAgentState::awaitingPath;
        frame.message = "navigation scheduler at capacity; recovery pending";
        return frame;
    }
    engine_detail::updateTraffic(*implementation_, *binding, state, deltaTime, dynamics);
    NavigationServiceOutput output =
        actionProposal ? implementation_->service.updateAction(binding->serviceAgent,
                                                               execution,
                                                               actionRequest,
                                                               state,
                                                               *actionProposal,
                                                               deltaTime)
        : dynamics     ? implementation_->service.drive(binding->serviceAgent, *dynamics, deltaTime)
                       : implementation_->service.update(binding->serviceAgent, state, deltaTime);
    return executionFrame(agent, binding->runtime.get(), std::move(output));
}

NavigationEngineFrame NavigationEngine::status(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return failedFrame(agent, "navigation engine is invalid");
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return failedFrame(agent, "unknown or stale navigation agent");
    const auto request = binding->runtime ? binding->runtime->asyncRequest.load()
                                          : std::shared_ptr<engine_detail::AsyncRequestState>{};
    if (request
        && (!request->ready() || request->state() != NavigationEngineRequestState::succeeded))
        return requestFrame(agent, *binding->runtime, *request);
    auto frame =
        engine_detail::playbackFrame(agent, implementation_->service.status(binding->serviceAgent));
    if (binding->runtime && binding->runtime->pendingRepath
        && frame.state != NavigationEngineAgentState::traversing)
        frame.state = NavigationEngineAgentState::awaitingPath;
    return frame;
}

std::optional<NavigationRouteView>
NavigationEngine::route(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return std::nullopt;
    auto result = implementation_->service.route(binding->serviceAgent);
    if (!result)
        return std::nullopt;
    NavigationRouteView view;
    view.status = result->query.status;
    view.path = std::move(result->query.path);
    view.segmentCount = result->segments.size();
    view.transitionCount = result->transitions.size();
    view.highLevelExpansions = result->highLevelExpansions;
    view.message = std::move(result->query.message);
    return view;
}

std::optional<MotionPlan> NavigationEngine::motionPlan(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding ? implementation_->service.motionPlan(binding->serviceAgent) : std::nullopt;
}

NavigationDrivenSchedule NavigationEngine::drivenReservationTrajectory(
    NavigationEngineAgentHandle agent,
    const NavigationDrivenForecast& observed,
    const NavigationMotionScheduleSettings& settings) const {
    if (!implementation_ || !observed.valid())
        return {};
    std::scoped_lock lock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding || !binding->runtime || binding->runtime->pendingRepath
        || binding->runtime->asyncRequest.load())
        return {};
    return implementation_->service.drivenReservationTrajectory(
        binding->serviceAgent, observed, settings);
}

NavigationMotionSchedule
NavigationEngine::reservationTrajectory(NavigationEngineAgentHandle agent,
                                        const MovementState& initial,
                                        const NavigationMotionScheduleSettings& settings) const {
    if (!implementation_)
        return {};
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding ? implementation_->service.reservationTrajectory(
                         binding->serviceAgent, initial, settings)
                   : NavigationMotionSchedule{};
}

std::optional<NavigationPendingAction>
NavigationEngine::pendingAction(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding ? implementation_->service.pendingAction(binding->serviceAgent) : std::nullopt;
}

std::unique_ptr<NavigationPlayback>
NavigationEngine::snapshotPlayback(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return {};
    std::scoped_lock lock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding || !binding->runtime || binding->runtime->pendingRepath
        || binding->runtime->asyncRequest.load())
        return {};
    auto service = implementation_->service.snapshotPlayback(binding->serviceAgent);
    return service ? std::unique_ptr<NavigationPlayback>{new NavigationPlayback(
                         std::move(service), binding->serviceAgent, agent)}
                   : nullptr;
}

bool NavigationEngine::completeAction(NavigationEngineAgentHandle agent,
                                      NavigationActionExecutionId execution,
                                      NavigationMoveRequestId request,
                                      NavigationActionStatus outcome) {
    if (!implementation_)
        return false;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding
           && implementation_->service.completeAction(
               binding->serviceAgent, execution, request, outcome);
}

} // namespace rgn

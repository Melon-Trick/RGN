#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_scheduler.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

NavigationEngineAgentState facadeState(NavigationServiceState state) noexcept {
    switch (state) {
        case NavigationServiceState::idle:
            return NavigationEngineAgentState::idle;
        case NavigationServiceState::followingPath:
            return NavigationEngineAgentState::moving;
        case NavigationServiceState::executingTransition:
            return NavigationEngineAgentState::traversing;
        case NavigationServiceState::succeeded:
            return NavigationEngineAgentState::succeeded;
        case NavigationServiceState::failed:
            return NavigationEngineAgentState::failed;
        case NavigationServiceState::cancelled:
            return NavigationEngineAgentState::cancelled;
    }
    return NavigationEngineAgentState::unknown;
}

NavigationEngineFrame facadeFrame(NavigationEngineAgentHandle agent,
                                  NavigationServiceOutput output) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    frame.request = output.request;
    frame.state = facadeState(output.state);
    frame.movement = std::move(output.movement);
    frame.progress = output.progress;
    frame.traversal = std::move(output.transition);
    frame.pathStatus = output.pathStatus;
    frame.destination = output.destination;
    frame.segmentIndex = output.segmentIndex;
    frame.segmentCount = output.segmentCount;
    frame.message = std::move(output.message);
    return frame;
}

NavigationEngineFrame failedFrame(NavigationEngineAgentHandle agent, std::string message) {
    NavigationEngineFrame frame;
    frame.agent = agent;
    frame.message = std::move(message);
    return frame;
}

} // namespace

std::optional<NavigationEngineAgentHandle>
NavigationEngine::createAgent(const NavigationAgentSettings& settings) {
    if (!implementation_ || !settings.valid())
        return std::nullopt;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto serviceAgent =
        implementation_->service.registerAgent(settings.profile(), settings.tracking);
    if (!serviceAgent)
        return std::nullopt;
    auto runtime = std::make_shared<engine_detail::AgentRuntime>();
    runtime->settings = settings;
    runtime->movementSettings = settings.tracking;
    const auto agent = implementation_->agents.insert({*serviceAgent, std::move(runtime)});
    if (!agent) {
        static_cast<void>(implementation_->service.unregisterAgent(*serviceAgent));
        return std::nullopt;
    }
    implementation_->liveAgents.push_back(*agent);
    return agent;
}

bool NavigationEngine::destroyAgent(NavigationEngineAgentHandle agent) {
    if (!implementation_)
        return false;
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return false;
    if (binding->runtime) {
        const auto request = binding->runtime->asyncRequest.load(std::memory_order_acquire);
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
    if (!implementation_ || !currentPosition.finite() || !destination.finite() || !settings.valid())
        return {NavigationEngineStatus::invalidInput,
                {},
                PathStatus::invalidRequest,
                "agent, positions or request settings are invalid"};
    const auto priorBinding = implementation_->agents.resolve(agent);
    if (priorBinding && priorBinding->runtime) {
        const auto request = priorBinding->runtime->asyncRequest.load(std::memory_order_acquire);
        if (request && !request->ready())
            static_cast<void>(request->cancel());
    }
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return {NavigationEngineStatus::notFound,
                {},
                PathStatus::invalidRequest,
                "unknown or stale navigation agent"};
    NavigationServiceRequestSettings requestSettings{settings.pathfinding, settings.routing};
    const auto request = implementation_->service.navigate(
        binding->serviceAgent, currentPosition, destination, std::move(requestSettings));
    if (!request) {
        const NavigationServiceOutput output =
            implementation_->service.status(binding->serviceAgent);
        return {NavigationEngineStatus::noRoute, {}, output.pathStatus, output.message};
    }
    const NavigationServiceOutput output = implementation_->service.status(binding->serviceAgent);
    if (binding->runtime) {
        binding->runtime->lastPosition = currentPosition;
        binding->runtime->requestSettings = settings;
        binding->runtime->pendingRepath = false;
        static_cast<void>(binding->runtime->destinations.reset(destination));
    }
    if (output.state == NavigationServiceState::failed)
        return {output.pathStatus == PathStatus::budgetExceeded
                    ? NavigationEngineStatus::budgetExceeded
                    : NavigationEngineStatus::noRoute,
                *request,
                output.pathStatus,
                output.message};
    if (output.state == NavigationServiceState::cancelled)
        return {NavigationEngineStatus::cancelled, *request, output.pathStatus, output.message};
    return {NavigationEngineStatus::success, *request, output.pathStatus, output.message};
}

NavigationEngineRequest NavigationEngine::navigateAsync(NavigationEngineAgentHandle agent,
                                                        Vec3 currentPosition,
                                                        Vec3 destination,
                                                        const NavigationRequestSettings& settings) {
    if (!implementation_ || !currentPosition.finite() || !destination.finite() || !settings.valid())
        return {};
    auto* state = implementation_.get();
    const auto priorBinding = implementation_->agents.resolve(agent);
    if (priorBinding && priorBinding->runtime) {
        const auto previousRequest =
            priorBinding->runtime->asyncRequest.load(std::memory_order_acquire);
        if (previousRequest && !previousRequest->ready())
            static_cast<void>(previousRequest->cancel());
    }
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding || !binding->runtime)
        return {};
    binding->runtime->lastPosition = currentPosition;
    binding->runtime->requestSettings = settings;
    binding->runtime->pendingRepath = false;
    static_cast<void>(binding->runtime->destinations.reset(destination));
    auto request = implementation_->scheduler.submit(
        settings.priority,
        [state, agent, currentPosition, destination, requestSettings = settings](
            const std::shared_ptr<engine_detail::AsyncRequestState>& async) mutable {
            if (async->cancelled()) {
                async->reject({NavigationEngineStatus::cancelled,
                               0,
                               PathStatus::cancelled,
                               "navigation request cancelled before planning"});
                return;
            }
            std::scoped_lock workerLock(state->operationMutex);
            const auto currentBinding = state->agents.resolve(agent);
            if (!currentBinding) {
                async->reject({NavigationEngineStatus::notFound,
                               0,
                               PathStatus::invalidRequest,
                               "navigation agent became stale before planning"});
                return;
            }
            requestSettings.pathfinding.execution.addRuntimeCancellationFlag(
                async->cancellationFlag());
            NavigationServiceRequestSettings serviceSettings{requestSettings.pathfinding,
                                                             requestSettings.routing};
            const auto serviceRequest = state->service.navigate(currentBinding->serviceAgent,
                                                                currentPosition,
                                                                destination,
                                                                std::move(serviceSettings));
            const NavigationServiceOutput output =
                state->service.status(currentBinding->serviceAgent);
            if (!serviceRequest || output.state == NavigationServiceState::failed) {
                async->reject({output.pathStatus == PathStatus::budgetExceeded
                                   ? NavigationEngineStatus::budgetExceeded
                                   : NavigationEngineStatus::noRoute,
                               serviceRequest.value_or(0),
                               output.pathStatus,
                               output.message});
            } else if (output.state == NavigationServiceState::cancelled || async->cancelled()) {
                async->reject({NavigationEngineStatus::cancelled,
                               *serviceRequest,
                               PathStatus::cancelled,
                               output.message});
            } else {
                async->complete({NavigationEngineStatus::success,
                                 *serviceRequest,
                                 output.pathStatus,
                                 output.message});
            }
        });
    if (!request)
        return {};
    binding->runtime->asyncRequest.store(request, std::memory_order_release);
    return NavigationEngineRequest(std::move(request));
}

NavigationStartResult NavigationEngine::navigateThrough(NavigationEngineAgentHandle agent,
                                                        Vec3 currentPosition,
                                                        std::span<const Vec3> destinations,
                                                        const NavigationRequestSettings& settings) {
    if (destinations.empty()
        || std::ranges::any_of(destinations, [](Vec3 point) { return !point.finite(); }))
        return {NavigationEngineStatus::invalidInput,
                0,
                PathStatus::invalidRequest,
                "multi-waypoint request is empty or contains a non-finite destination"};
    NavigationStartResult result = navigate(agent, currentPosition, destinations.front(), settings);
    if (!result)
        return result;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (binding && binding->runtime)
        static_cast<void>(binding->runtime->destinations.reset(destinations));
    return result;
}

NavigationEngineRequest
NavigationEngine::navigateThroughAsync(NavigationEngineAgentHandle agent,
                                       Vec3 currentPosition,
                                       std::span<const Vec3> destinations,
                                       const NavigationRequestSettings& settings) {
    if (destinations.empty()
        || std::ranges::any_of(destinations, [](Vec3 point) { return !point.finite(); }))
        return {};
    std::vector<Vec3> owned(destinations.begin(), destinations.end());
    NavigationEngineRequest request =
        navigateAsync(agent, currentPosition, owned.front(), settings);
    if (!request.valid())
        return request;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (binding && binding->runtime)
        static_cast<void>(binding->runtime->destinations.reset(owned));
    return request;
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
        const auto request = binding->runtime->asyncRequest.load(std::memory_order_acquire);
        if (request && !request->ready())
            return request->cancel();
    }
    std::scoped_lock operationLock(implementation_->operationMutex);
    if (binding->runtime)
        binding->runtime->pendingRepath = false;
    return implementation_->service.cancel(binding->serviceAgent);
}

void NavigationEngine::cancelAll() {
    if (implementation_) {
        implementation_->scheduler.cancelAll();
        std::scoped_lock operationLock(implementation_->operationMutex);
        implementation_->service.cancelAll();
        for (const auto handle : implementation_->liveAgents)
            if (const auto binding = implementation_->agents.resolve(handle);
                binding && binding->runtime)
                binding->runtime->pendingRepath = false;
    }
}

NavigationEngineFrame NavigationEngine::update(NavigationEngineAgentHandle agent,
                                               const MovementState& state,
                                               float deltaTime) {
    if (!implementation_)
        return failedFrame(agent, "navigation engine is invalid");
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return failedFrame(agent, "unknown or stale navigation agent");
    if (binding->runtime) {
        binding->runtime->lastPosition = state.position;
        const auto request = binding->runtime->asyncRequest.load(std::memory_order_acquire);
        if (request && !request->ready()) {
            NavigationEngineFrame frame;
            frame.agent = agent;
            frame.state = NavigationEngineAgentState::awaitingPath;
            const Vec3* destination = binding->runtime->destinations.current();
            frame.destination = destination ? *destination : Vec3{};
            frame.message = "navigation request queued or planning";
            return frame;
        }
    }
    if (binding->runtime && binding->runtime->pendingRepath
        && binding->runtime->destinations.current()
        && implementation_->service.status(binding->serviceAgent).state
               != NavigationServiceState::executingTransition) {
        NavigationServiceRequestSettings requestSettings{
            binding->runtime->requestSettings.pathfinding,
            binding->runtime->requestSettings.routing};
        static_cast<void>(
            implementation_->service.navigate(binding->serviceAgent,
                                              state.position,
                                              *binding->runtime->destinations.current(),
                                              std::move(requestSettings)));
        binding->runtime->pendingRepath = false;
        implementation_->automaticRepaths.fetch_add(1, std::memory_order_relaxed);
    }
    NavigationServiceOutput output =
        implementation_->service.update(binding->serviceAgent, state, deltaTime);
    if (output.state == NavigationServiceState::failed
        && output.pathStatus == PathStatus::staleVolume && binding->runtime
        && binding->runtime->destinations.current()) {
        binding->runtime->pendingRepath = true;
        auto frame = facadeFrame(agent, std::move(output));
        frame.state = NavigationEngineAgentState::awaitingPath;
        return frame;
    }
    if (output.state == NavigationServiceState::succeeded && binding->runtime
        && binding->runtime->destinations.advance()) {
        const Vec3 next = *binding->runtime->destinations.current();
        NavigationServiceRequestSettings requestSettings{
            binding->runtime->requestSettings.pathfinding,
            binding->runtime->requestSettings.routing};
        static_cast<void>(implementation_->service.navigate(
            binding->serviceAgent, state.position, next, std::move(requestSettings)));
        output = implementation_->service.status(binding->serviceAgent);
    }
    return facadeFrame(agent, std::move(output));
}

NavigationEngineFrame NavigationEngine::status(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return failedFrame(agent, "navigation engine is invalid");
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding)
        return failedFrame(agent, "unknown or stale navigation agent");
    const auto request = binding->runtime
                             ? binding->runtime->asyncRequest.load(std::memory_order_acquire)
                             : std::shared_ptr<engine_detail::AsyncRequestState>{};
    if (request && !request->ready()) {
        NavigationEngineFrame frame;
        frame.agent = agent;
        frame.state = NavigationEngineAgentState::awaitingPath;
        const Vec3* destination = binding->runtime->destinations.current();
        frame.destination = destination ? *destination : Vec3{};
        frame.message = "navigation request queued or planning";
        return frame;
    }
    auto frame = facadeFrame(agent, implementation_->service.status(binding->serviceAgent));
    if (binding->runtime && binding->runtime->pendingRepath
        && frame.state == NavigationEngineAgentState::failed
        && frame.pathStatus == PathStatus::staleVolume)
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

std::optional<NavigationPendingAction>
NavigationEngine::pendingAction(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    std::scoped_lock operationLock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding ? implementation_->service.pendingAction(binding->serviceAgent) : std::nullopt;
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

} // namespace beyond_the_stars

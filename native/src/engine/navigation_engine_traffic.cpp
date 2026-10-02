#include <rgn/engine/navigation_engine_traffic.h>
#include <rgn/engine/session/service_planning.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/planning/coordination/navigation_congestion.h>

#include <algorithm>
#include <exception>
#include <mutex>
#include <new>
#include <optional>

#include "rgn/engine/navigation_engine.h"
#include "rgn/engine/navigation_engine_state.h"
#include "rgn/engine/navigation_engine_types.h"
#include "rgn/engine/session/navigation_service.h"
#include "rgn/motion/control/movement_controller.h"
#include "rgn/motion/control/navigation_traffic_arbitration.h"
#include "rgn/planning/core/navigation_pathing_types.h"

namespace rgn {
bool NavigationEngine::setTrafficSettings(NavigationEngineAgentHandle agent,
                                          const NavigationTrafficSettings& settings) {
    if (!implementation_ || !settings.valid())
        return false;
    std::scoped_lock lock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    if (!binding || !binding->runtime)
        return false;
    auto& runtime = *binding->runtime;
    runtime.trafficSettings = settings;
    runtime.trafficElapsed = runtime.trafficSinceSwitch = 0;
    runtime.trafficRequest = 0;
    runtime.trafficResult = {};
    return true;
}
std::optional<NavigationTrafficResult>
NavigationEngine::trafficStatus(NavigationEngineAgentHandle agent) const {
    if (!implementation_)
        return std::nullopt;
    std::scoped_lock lock(implementation_->operationMutex);
    const auto binding = implementation_->agents.resolve(agent);
    return binding && binding->runtime ? std::optional{binding->runtime->trafficResult}
                                       : std::nullopt;
}
namespace engine_detail {
void updateTraffic(NavigationEngineState& engine,
                   const AgentBinding& binding,
                   const MovementState& observed,
                   float deltaTime,
                   const NavigationDrivenForecast* dynamics) {
    if (!binding.runtime || !binding.runtime->trafficSettings.enabled || !engine.congestion)
        return;
    auto& runtime = *binding.runtime;
    const auto current = engine.service.status(binding.serviceAgent);
    if (current.request != runtime.trafficRequest) {
        runtime.trafficRequest = current.request;
        runtime.trafficElapsed = 0;
        runtime.trafficSinceSwitch = runtime.trafficSettings.cooldownSeconds;
        runtime.trafficResult = {};
    }
    const auto& settings = runtime.trafficSettings;
    runtime.trafficElapsed =
        std::min(settings.intervalSeconds, runtime.trafficElapsed + static_cast<double>(deltaTime));
    runtime.trafficSinceSwitch = std::min(
        settings.cooldownSeconds, runtime.trafficSinceSwitch + static_cast<double>(deltaTime));
    if (current.state != NavigationServiceState::followingPath || current.replanRequired
        || runtime.trafficElapsed < settings.intervalSeconds
        || runtime.trafficSinceSwitch < settings.cooldownSeconds)
        return;
    runtime.trafficElapsed = 0;
    // An empty capture is also meaningful: the old congested detour may now be avoidable.
    try {
        const NavigationCongestion& source = *engine.congestion;
        const auto capture = source.capture();
        if (!capture)
            return;
        runtime.trafficResult = ServicePlanning::reconsiderTraffic(
            engine.service,
            binding.serviceAgent,
            observed,
            settings,
            {runtime.requestSettings.pathfinding, runtime.requestSettings.routing},
            capture,
            dynamics);
    } catch (const std::bad_alloc&) {
        runtime.trafficResult = {NavigationTrafficDecision::failed, PathStatus::budgetExceeded};
    } catch (const std::exception&) {
        runtime.trafficResult = {NavigationTrafficDecision::failed, PathStatus::invalidRequest};
    }
    if (runtime.trafficResult.decision == NavigationTrafficDecision::replaced)
        runtime.trafficSinceSwitch = 0;
}
} // namespace engine_detail
} // namespace rgn

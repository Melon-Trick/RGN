#pragma once
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/navigation_service.h>

#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {
/// Isolated execution cursor for a captured route. The host supplies observations and pure
/// action proposals; updates/acknowledgements cannot affect the originating Engine agent.
/// No route search, destination queue, automatic replan or live action callback runs here.
/// Serialize access to a playback. Payloads survive destruction of the originating engine.
class NavigationPlayback final {
public:
    [[nodiscard]] NavigationEngineFrame update(const MovementState& state, float deltaTime);
    [[nodiscard]] NavigationEngineFrame status() const;
    [[nodiscard]] std::optional<NavigationPendingAction> pendingAction() const {
        return service_->pendingAction(agent_);
    }
    bool completeAction(NavigationActionExecutionId execution,
                        NavigationMoveRequestId request,
                        NavigationActionStatus outcome) {
        return service_->completeAction(agent_, execution, request, outcome);
    }
    [[nodiscard]] std::optional<MotionPlan> motionPlan() const {
        return service_->motionPlan(agent_);
    }

private:
    friend class NavigationEngine;
    NavigationPlayback(std::unique_ptr<NavigationService> service,
                       NavigationAgentHandle agent,
                       NavigationEngineAgentHandle origin)
        : service_(std::move(service)), agent_(agent), origin_(origin) {}
    std::unique_ptr<NavigationService> service_;
    NavigationAgentHandle agent_;
    NavigationEngineAgentHandle origin_;
};
} // namespace beyond_the_stars

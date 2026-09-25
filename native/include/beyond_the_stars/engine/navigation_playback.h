#pragma once
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/navigation_service.h>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {
/// Pure action prediction, including the host's collision/contact policy. No live body changes.
struct NavigationActionPrediction {
    MovementState state;
    bool complete{};
};
/// Called before the isolated action clock advances. Return no value when the swept body or
/// action cannot be predicted. Completion is acknowledged on the next observed landing tick.
using NavigationActionPredictor = std::function<std::optional<NavigationActionPrediction>(
    const NavigationPendingAction&, const MovementState&, float)>;
/// Isolated execution cursor for a captured route. The host supplies observations and pure
/// action proposals; updates/acknowledgements cannot affect the originating Engine agent.
/// No route search, destination queue, automatic replan or live action callback runs here.
/// Serialize access to a playback. Payloads survive destruction of the originating engine.
class NavigationPlayback final {
public:
    [[nodiscard]] NavigationEngineFrame update(const MovementState& state, float deltaTime);
    [[nodiscard]] NavigationEngineFrame status() const;
    /// Forecast a complete captured route on a second isolated cursor. Continuous motion uses
    /// the native kinematic integrator; actions require a pure host predictor. The source cursor
    /// is unchanged even on failure. Uses the observed support, never invents a landing impulse.
    /// Serialize with world edits; caller revalidates the live route before schedule publication.
    /// Braking across actions is unsupported. Callback exceptions propagate without publication.
    [[nodiscard]] NavigationMotionSchedule
    schedule(const MovementState& initial,
             const NavigationMotionScheduleSettings& settings,
             const NavigationActionPredictor& actions = {}) const;
    [[nodiscard]] NavigationMotionSchedule
    schedule(const MovementState& initial,
             const std::function<void(NavigationMotionScheduleSettings&)>& configure,
             const NavigationActionPredictor& actions = {}) const {
        NavigationMotionScheduleSettings settings;
        if (configure)
            configure(settings);
        return schedule(initial, settings, actions);
    }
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

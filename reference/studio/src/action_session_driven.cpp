#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <optional>
#include <vector>

#include <rgn_editor/action_session.h>
#include <rgn_editor/body_audit.h>

namespace rgn_editor {
using namespace rgn;
NavigationDrivenActionPredictor ActionSession::drivenPredictor() const {
    return [actor = actor_, trajectories = drivenTrajectories_, collision = &collision_](
               const NavigationPendingAction& pending,
               const NavigationDrivenState& observed,
               float dt) -> std::optional<NavigationDrivenActionPrediction> {
        // Curves are captured with the immutable route/terrain in plan(), never rebuilt
        // per tick or shared through mutable caches. Native playback checks route stamps.
        if (!trajectories || pending.segmentIndex >= trajectories->size())
            return {};
        const auto& trajectory = (*trajectories)[pending.segmentIndex];
        if (!trajectory || trajectory->position(0) != pending.takeoff
            || trajectory->position(trajectory->duration()) != pending.landing)
            return {};
        const auto step = trajectory->advance(pending.execution.elapsedSeconds, dt);
        if (!step
            || collision->terrain(
                actor, observed.motion.state.transform.translation, step->state.position))
            return {};
        auto next = observed;
        next.motion.state.transform.translation = step->state.position;
        next.motion.state.linearVelocity = step->state.velocity;
        next.motion.linearAcceleration = step->state.acceleration;
        next.observedAcceleration = step->state.acceleration;
        // Explicit Studio rail policy: orientation is constrained, rotation stops, and
        // the landing is inelastic. Gear and actuator state remain the observed values.
        next.motion.state.angularVelocity = {};
        next.motion.angularAcceleration = {};
        const bool complete = step->elapsedSeconds == trajectory->duration();
        next.support =
            complete ? NavigationSupportState::supported : NavigationSupportState::unsupported;
        if (complete) {
            next.motion.state.linearVelocity = {};
            next.motion.linearAcceleration = {};
            next.observedAcceleration = {};
        }
        return NavigationDrivenActionPrediction{next, complete};
    };
}
ActionFrame ActionSession::drive(const NavigationDrivenForecast& observed, float dt) {
    auto physical = observed;
    physical.settings.actions(drivenPredictor());
    const auto before = service_.pendingAction(agent_);
    std::optional<NavigationDrivenStepReceipt> receipt;
    const auto frame = service_.drive(agent_, physical, dt, receipt);
    ActionFrame result;
    result.message = frame.message;
    result.movement = frame.movement;
    result.movement.reachedPathEnd = frame.state == NavigationServiceState::succeeded;
    if (frame.state == NavigationServiceState::failed
        || frame.state == NavigationServiceState::cancelled || !frame.driven
        || !frame.movement.valid) {
        result.failure = "driven_action_execution_failed";
        return result;
    }
    result.dynamics = frame.driven->next;
    result.modelSteps = frame.driven->modelSteps;
    result.receipt = receipt;
    if (plan_)
        result.support = plan_->segment(frame.segmentIndex);
    pending_ = service_.pendingAction(agent_);
    if (before) {
        result.position = frame.driven->next.motion.state.transform.translation;
        if (!pending_) {
            ++completedActions_;
            result.landed = true;
        }
    }
    return result;
}
NavigationDrivenSchedule
ActionSession::drivenSchedule(const NavigationDrivenForecast& observed,
                              const NavigationMotionScheduleSettings& settings,
                              std::vector<TrajectoryConstraintStamp>* stamps,
                              const QueryControl& execution) const {
    auto physical = observed;
    physical.settings.actions(drivenPredictor());
    return service_.drivenReservationTrajectory(agent_, physical, settings, stamps, execution);
}
} // namespace rgn_editor

#include <beyond_the_stars/engine/navigation_playback.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/control/command_application.h>
#include <beyond_the_stars/motion/control/schedule_hold.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "beyond_the_stars/engine/session/navigation_service.h"
#include "beyond_the_stars/motion/actions/navigation_action_prediction.h"
#include "beyond_the_stars/motion/actions/navigation_action_system.h"
#include "beyond_the_stars/motion/control/movement_controller.h"
#include "beyond_the_stars/motion/control/navigation_motion_schedule.h"
#include "beyond_the_stars/planning/coordination/navigation_reservations.h"
#include "beyond_the_stars/planning/core/navigation_pathing_types.h"
#include "beyond_the_stars/world/geometry/trajectory_constraint.h"

namespace beyond_the_stars {
NavigationMotionSchedule
NavigationPlayback::schedule(const MovementState& initial,
                             const NavigationMotionScheduleSettings& settings,
                             const NavigationActionPredictor& actions) const {
    return service_->playbackSchedule(agent_, initial, settings, actions);
}
NavigationMotionSchedule
NavigationService::playbackSchedule(NavigationAgentHandle handle,
                                    const MovementState& initial,
                                    const NavigationMotionScheduleSettings& settings,
                                    const NavigationActionPredictor& actions) const {
    return Implementation::forecastPlayback(*this, handle, initial, settings, actions);
}
NavigationMotionSchedule NavigationService::Implementation::forecastPlayback(
    const NavigationService& source,
    NavigationAgentHandle handle,
    const MovementState& initial,
    const NavigationMotionScheduleSettings& settings,
    const NavigationActionPredictor& actions,
    std::vector<TrajectoryConstraintStamp>* stamps,
    const QueryControl& execution) {
    if (stamps)
        stamps->clear();
    std::vector<TrajectoryConstraintStamp> provenance;
    NavigationMotionSchedule result;
    if (!initial.valid() || !settings.valid())
        return result;
    auto copy = source.snapshotPlayback(handle);
    if (!copy)
        return result;
    const auto plan = copy->motionPlan(handle);
    if (!plan)
        return result;
    copy->implementation_->resolve(handle)->controller.braking(settings.braking);
    auto state = initial;
    std::vector<NavigationTimedPoint> points{
        {initial.position + settings.centerOffset, settings.startSeconds}};
    if (!points.front().position.finite())
        return result;
    for (std::size_t i = 0; i < settings.maximumSteps; ++i) {
        const auto interrupted = query_detail::interruptionStatus(execution);
        if (interrupted != PathStatus::success) {
            result.status = interrupted;
            return result;
        }
        const auto leaf = stamps ? plan->segment(copy->status(handle).segmentIndex) : std::nullopt;
        const auto stamp = leaf ? leaf->constraintStamp() : std::nullopt;
        if (stamps && !stamp)
            return result;
        NavigationServiceOutput frame;
        auto next = state;
        if (const auto pending = copy->pendingAction(handle)) {
            bool complete{};
            // A captured queued acknowledgement consumes an unchanged observation. Never
            // call the host predictor again or advance an action twice in the same tick.
            if (copy->implementation_->actions.acceptsExternalProposal(pending->execution.id,
                                                                       false)) {
                if (!actions)
                    return result;
                const auto prediction = actions(*pending, state, settings.timeStep);
                if (!prediction || !prediction->state.valid())
                    return result;
                next = prediction->state;
                complete = prediction->complete;
            }
            frame = copy->updateAction(handle,
                                       pending->execution.id,
                                       pending->execution.request,
                                       state,
                                       next,
                                       settings.timeStep);
            if (frame.state != NavigationServiceState::failed && !frame.movement.valid)
                return result;
            if (complete && frame.state == NavigationServiceState::executingTransition
                && !copy->completeAction(handle,
                                         pending->execution.id,
                                         pending->execution.request,
                                         NavigationActionStatus::succeeded))
                return result;
        } else {
            frame = copy->update(handle, state, settings.timeStep);
            if (frame.movement.valid)
                motion_detail::applyCommand(next, frame.movement, settings.timeStep);
            else if (frame.state == NavigationServiceState::followingPath
                     && (state.velocity != Vec3{} || state.acceleration != Vec3{})) {
                result.status = PathStatus::noPath;
                return result;
            }
            if (frame.state == NavigationServiceState::followingPath
                || frame.state == NavigationServiceState::succeeded) {
                const auto support = plan->segment(frame.segmentIndex);
                if (!support || !support->constraint()
                    || !support->constraint()->permitsSegment(
                        state.position, next.position, support->clearanceRadius())) {
                    result.status = PathStatus::noPath;
                    return result;
                }
            }
        }
        result.steps = i + 1;
        if (frame.state == NavigationServiceState::failed
            || frame.state == NavigationServiceState::cancelled) {
            result.status =
                frame.pathStatus == PathStatus::success ? PathStatus::noPath : frame.pathStatus;
            return result;
        }
        state = next;
        const double seconds =
            settings.startSeconds
            + static_cast<double>(result.steps) * static_cast<double>(settings.timeStep);
        if (!state.valid() || !std::isfinite(seconds) || seconds <= points.back().seconds
            || !(state.position + settings.centerOffset).finite())
            return result;
        points.push_back({state.position + settings.centerOffset, seconds});
        if (stamps)
            provenance.push_back(*stamp);
        if (frame.state == NavigationServiceState::succeeded
            || (settings.braking && frame.state == NavigationServiceState::followingPath
                && state.velocity == Vec3{} && state.acceleration == Vec3{})) {
            if (state.velocity != Vec3{} || state.acceleration != Vec3{}
                || !motion_detail::appendScheduleHold(points, settings.goalHoldSeconds))
                return result;
            if (stamps) {
                if (settings.goalHoldSeconds > 0)
                    provenance.push_back(*stamp);
                *stamps = std::move(provenance);
            }
            result.status = PathStatus::success;
            result.terminal = state;
            result.points = std::move(points);
            return result;
        }
    }
    result.status = PathStatus::budgetExceeded;
    return result;
}
} // namespace beyond_the_stars

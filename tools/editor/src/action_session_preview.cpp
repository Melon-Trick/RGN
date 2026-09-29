#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include <bts_editor/action_session.h>
#include <bts_editor/body_audit.h>

namespace bts_editor {
using namespace beyond_the_stars;
ActionSession::ActionSession(NavigationService service, const ActionSession& source)
    : service_(std::move(service)), agent_(source.agent_), actor_(source.actor_),
      limits_(source.limits_), collision_(source.collision_), route_(source.route_),
      plan_(source.plan_), trajectory_(source.trajectory_),
      drivenTrajectories_(source.drivenTrajectories_), pending_(source.pending_),
      guides_(source.guides_), approachFrom_(source.approachFrom_), elapsed_(source.elapsed_),
      approachDuration_(source.approachDuration_), trajectoryElapsed_(source.trajectoryElapsed_),
      completed_(source.completed_), completedActions_(source.completedActions_),
      failure_(source.failure_), message_(source.message_),
      linkDiagnostic_(source.linkDiagnostic_) {}

std::unique_ptr<ActionSession> ActionSession::snapshot() const {
    auto service = service_.snapshotPlayback(agent_);
    return service ? std::unique_ptr<ActionSession>{new ActionSession(std::move(*service), *this)}
                   : nullptr;
}

ActionFrame ActionSession::wait(const MovementState& observed) const {
    ActionFrame frame;
    if (!canWait() || !observed.valid() || observed.velocity != Vec3{}
        || observed.acceleration != Vec3{}) {
        frame.failure = "action_wait_unsupported";
        return frame;
    }
    frame.movement.valid = true;
    frame.movement.target = observed.position;
    frame.movement.desiredForward = observed.forward;
    frame.movement.desiredUp = observed.up;
    if (plan_)
        frame.support = plan_->segment(service_.status(agent_).segmentIndex);
    return frame;
}

std::optional<MovementState> ActionFrame::apply(const MovementState& observed, float dt) const {
    if (!failure.empty() || !movement.valid || !observed.valid() || !std::isfinite(dt) || dt <= 0)
        return {};
    auto next = observed;
    next.position = position.value_or(observed.position + movement.desiredVelocity * dt);
    next.velocity = position ? (next.position - observed.position) / dt : movement.desiredVelocity;
    next.acceleration =
        position ? (next.velocity - observed.velocity) / dt : movement.desiredAcceleration;
    if (movement.desiredForward.lengthSquared() > 1.e-8F)
        next.forward = movement.desiredForward;
    if (movement.desiredUp.lengthSquared() > 1.e-8F)
        next.up = movement.desiredUp;
    // Studio's existing inelastic landing policy, shared by prediction and playback.
    // This is an explicit host policy, not a native contact-physics certificate.
    if (landed)
        next.velocity = next.acceleration = {};
    return next.valid() ? std::optional{next} : std::nullopt;
}

NavigationMotionSchedule ActionSession::schedule(const MovementState& observed,
                                                 const NavigationMotionScheduleSettings& settings,
                                                 std::string* diagnostic,
                                                 std::vector<TrajectoryConstraintStamp>* stamps,
                                                 const QueryControl& execution) const {
    NavigationMotionSchedule result;
    if (stamps)
        stamps->clear();
    std::vector<TrajectoryConstraintStamp> provenance;
    if (diagnostic)
        diagnostic->clear();
    const auto reject = [&](const std::string& message) {
        if (diagnostic)
            *diagnostic = message;
        return result;
    };
    if (!settings.valid() || !observed.valid())
        return reject("Configuration de prevision invalide");
    auto copy = snapshot();
    if (!copy)
        return reject("Capture de lecture indisponible");
    if (copy->service_.status(copy->agent_).state != NavigationServiceState::succeeded
        && !copy->braking(settings.braking))
        return reject("Freinage de lecture indisponible");
    if (!(observed.position + settings.centerOffset).finite())
        return reject("Position de prevision invalide");
    auto state = observed;
    std::vector<NavigationTimedPoint> points{
        {state.position + settings.centerOffset, settings.startSeconds}};
    for (std::size_t i = 0; i < settings.maximumSteps; ++i) {
        const auto interrupted = execution.cancellationRequested() ? PathStatus::cancelled
                                 : std::chrono::steady_clock::now() >= execution.deadline
                                     ? PathStatus::timedOut
                                     : PathStatus::success;
        if (interrupted != PathStatus::success) {
            result.status = interrupted;
            return reject("Prevision interrompue");
        }
        const auto leaf =
            stamps && copy->plan_
                ? copy->plan_->segment(copy->service_.status(copy->agent_).segmentIndex)
                : std::nullopt;
        const auto stamp = leaf ? leaf->constraintStamp() : std::nullopt;
        if (stamps && !stamp)
            return reject("Provenance de prevision indisponible");
        const auto frame =
            copy->step(state.position, state.velocity, state.acceleration, settings.timeStep);
        const auto next = frame.apply(state, settings.timeStep);
        if (!next)
            return reject(frame.failure.empty() ? "Etat predit invalide" : frame.failure);
        if (frame.position) {
            if (collision_.terrain(actor_, state.position, next->position))
                return reject("Collision terrain predite");
        } else if (!frame.support || !frame.support->constraint()
                   || !frame.support->constraint()->permitsSegment(
                       state.position, next->position, frame.support->clearanceRadius()))
            return reject("Sortie de support predite");
        const double seconds =
            settings.startSeconds
            + static_cast<double>(i + 1) * static_cast<double>(settings.timeStep);
        if (!std::isfinite(seconds) || seconds <= points.back().seconds)
            return reject("Horloge de prevision invalide");
        if (!(next->position + settings.centerOffset).finite())
            return reject("Position de prevision invalide");
        state = *next;
        points.push_back({state.position + settings.centerOffset, seconds});
        result.steps = i + 1;
        if (stamps)
            provenance.push_back(*stamp);
        if (frame.movement.reachedPathEnd
            || (settings.braking && copy->canWait() && state.velocity == Vec3{}
                && state.acceleration == Vec3{})) {
            if (state.velocity != Vec3{} || state.acceleration != Vec3{})
                return reject("Mouvement residuel a destination");
            if (settings.goalHoldSeconds > 0) {
                const double end = seconds + settings.goalHoldSeconds;
                if (!std::isfinite(end) || end <= seconds)
                    return reject("Attente finale invalide");
                points.push_back({points.back().position, end});
                if (stamps)
                    provenance.push_back(*stamp);
            }
            result.status = PathStatus::success;
            result.terminal = state;
            result.points = std::move(points);
            if (stamps)
                *stamps = std::move(provenance);
            return result;
        }
    }
    result.status = PathStatus::budgetExceeded;
    return result;
}
} // namespace bts_editor

#include <beyond_the_stars/engine/agents/navigation_observation_settings.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/control/navigation_reservation_execution.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars {
void NavigationService::Implementation::observe(Agent& agent, Vec3 position, float deltaTime) {
    const auto& points = agent.route.query.path.points;
    if (points.empty()) {
        fail(agent, PathStatus::invalidRequest, "observed route is empty");
        return;
    }
    // Search only the unconsumed suffix; equal-distance crossings keep the earliest edge.
    // Double intermediates avoid overflow for finite world coordinates. No per-frame allocation.
    double nearest = std::numeric_limits<double>::infinity();
    double remaining = 0;
    double selectedRemaining = 0;
    std::size_t edge = agent.observedEdge;
    for (std::size_t i = points.size(); i-- > agent.observedEdge;) {
        const Vec3 a = points[i].position;
        const Vec3 b = points[std::min(i + 1, points.size() - 1)].position;
        const double dx = static_cast<double>(b.x) - static_cast<double>(a.x);
        const double dy = static_cast<double>(b.y) - static_cast<double>(a.y);
        const double dz = static_cast<double>(b.z) - static_cast<double>(a.z);
        const double px = static_cast<double>(position.x) - static_cast<double>(a.x);
        const double py = static_cast<double>(position.y) - static_cast<double>(a.y);
        const double pz = static_cast<double>(position.z) - static_cast<double>(a.z);
        const double squaredLength = dx * dx + dy * dy + dz * dz;
        const double fraction =
            squaredLength > 0 ? std::clamp((px * dx + py * dy + pz * dz) / squaredLength, 0.0, 1.0)
                              : 0;
        const double x = px - fraction * dx, y = py - fraction * dy, z = pz - fraction * dz;
        const double squaredDistance = x * x + y * y + z * z;
        const double length = std::sqrt(squaredLength);
        if (squaredDistance <= nearest) {
            nearest = squaredDistance;
            edge = fraction == 1.0 ? std::min(i + 1, points.size() - 1) : i;
            selectedRemaining = remaining + (1.0 - fraction) * length;
        }
        remaining += length;
    }
    agent.observationSeconds =
        std::min(agent.observationSeconds + deltaTime, agent.observation.replanIntervalSeconds);
    const double deviation = static_cast<double>(agent.observation.maximumDeviation);
    agent.replanRequired = agent.observation.replanOnDeviation && nearest > deviation * deviation
                           && agent.observationSeconds >= agent.observation.replanIntervalSeconds;
    // Off-route observations must not consume a distant future part of the route.
    if (nearest <= deviation * deviation) {
        agent.observedEdge = edge;
        if (agent.observation.noLocomotion) {
            while (agent.segmentIndex + 1 < agent.route.segments.size()
                   && edge >= agent.route.segments[agent.segmentIndex + 1].firstPathPoint)
                ++agent.segmentIndex;
        }
    }
    if (!agent.observation.noLocomotion)
        return;
    static_cast<void>(agent.observedProgress.observe(
        static_cast<float>(
            std::min(selectedRemaining, static_cast<double>(std::numeric_limits<float>::max()))),
        agent.observedEdge,
        deltaTime,
        false));
    const double tolerance = static_cast<double>(agent.arrivalTolerance);
    // Providers may project the requested goal onto navigable support. Match ordinary path
    // following: arrival means the resolved endpoint; pathStatus still reports partial routes.
    if (!agent.replanRequired && selectedRemaining <= tolerance && nearest <= tolerance * tolerance)
        agent.state = NavigationServiceState::succeeded;
}

bool NavigationService::setReservationExecution(
    NavigationAgentHandle agent, std::optional<NavigationReservationExecution> execution) {
    auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    if (!selected)
        return false;
    if (execution
        && (!execution->valid() || execution->radius < selected->profile.radius
            || selected->observation.noLocomotion || selected->actionExecution
            || (selected->plan
                && (selected->plan->segmentCount() != 1 || selected->plan->departure(0)))))
        return false;
    if (execution)
        for (const auto& slot : implementation_->agents) {
            const auto* other = slot.value.get();
            if (other && other != selected && other->reservationExecution
                && other->reservationExecution->table == execution->table
                && other->reservationExecution->identity == execution->identity)
                return false;
        }
    selected->reservationExecution = std::move(execution);
    selected->reservationResult.reset();
    return true;
}

std::optional<NavigationReservationConflict>
NavigationService::reservationExecutionStatus(NavigationAgentHandle agent) const {
    const auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    return selected && selected->reservationExecution ? selected->reservationResult : std::nullopt;
}

NavigationServiceOutput NavigationService::update(NavigationAgentHandle agent,
                                                  const MovementState& state,
                                                  float deltaTime) {
    return updateImpl(agent, state, deltaTime, nullptr);
}
NavigationServiceOutput NavigationService::drive(NavigationAgentHandle agent,
                                                 const NavigationDrivenForecast& observed,
                                                 float deltaTime) {
    return updateImpl(agent, observed.observed.movementState(), deltaTime, &observed);
}
NavigationServiceOutput NavigationService::updateImpl(NavigationAgentHandle agent,
                                                      const MovementState& state,
                                                      float deltaTime,
                                                      const NavigationDrivenForecast* dynamics) {
    if (!implementation_)
        return {};
    auto* selected = implementation_->resolve(agent);
    if (!selected)
        return implementation_->output(agent, nullptr);
    if ((dynamics && !dynamics->valid()) || !state.valid() || !std::isfinite(deltaTime)
        || deltaTime <= 0.0F) {
        implementation_->fail(
            *selected, PathStatus::invalidRequest, "invalid navigation service update state");
        return implementation_->output(agent, selected);
    }

    if (dynamics
        && (selected->observation.noLocomotion || selected->actionExecution
            || (selected->plan
                && (selected->plan->segmentCount() != 1 || selected->plan->departure(0))))) {
        implementation_->fail(*selected,
                              PathStatus::invalidRequest,
                              "physical model requires a continuous locomotion plan");
        return implementation_->output(agent, selected);
    }
    std::optional<NavigationDrivenMovement> driven;
    const auto finish = [&](MovementCommand command = MovementCommand{}) {
        auto output = implementation_->output(agent, selected, std::move(command));
        output.driven = driven;
        return output;
    };
    // Reject unsupported physical execution before an action handler can be called. A binding
    // survives replanning, so every newly installed route must satisfy this contract too.
    if (selected->reservationExecution && selected->plan
        && (selected->plan->segmentCount() != 1 || selected->plan->departure(0))) {
        selected->reservationResult =
            NavigationReservationConflict{ReservationStatus::invalidRequest};
        implementation_->fail(*selected,
                              PathStatus::invalidRequest,
                              "reservation execution requires a single locomotion span");
        return finish();
    }
    if (selected->state == NavigationServiceState::executingTransition) {
        if (!selected->actionExecution || !selected->plan
            || !selected->plan->departure(selected->segmentIndex)) {
            implementation_->fail(*selected,
                                  PathStatus::invalidRequest,
                                  "transition execution state is inconsistent");
            return finish();
        }
        const NavigationActionStatus actionStatus = implementation_->actions.update(
            *selected->actionExecution, state.position, deltaTime, state.support);
        if (actionStatus == NavigationActionStatus::running)
            return finish();
        static_cast<void>(implementation_->actions.release(*selected->actionExecution));
        selected->actionExecution.reset();
        if (actionStatus != NavigationActionStatus::succeeded) {
            const bool timedOut = actionStatus == NavigationActionStatus::timedOut;
            // Preserve the execution failure: an expired physical action is not a missing route.
            implementation_->fail(*selected,
                                  timedOut ? PathStatus::timedOut : PathStatus::noPath,
                                  actionStatus == NavigationActionStatus::invalidLanding
                                      ? "action succeeded without required observed landing support"
                                  : timedOut ? "semantic transition execution timed out"
                                             : "semantic transition execution failed");
            return finish();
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
        } else if (!implementation_->remainingRouteCurrent(*selected, selected->segmentIndex)) {
            // Validate the acknowledged landing against the original contract first. A newer
            // mesh must not turn a wrong-floor acknowledgement into an automatic recovery.
            implementation_->fail(*selected,
                                  PathStatus::staleVolume,
                                  "remaining route publication changed during action execution");
        }
        return finish();
    }

    if (selected->state != NavigationServiceState::followingPath)
        return finish();

    if (selected->observation.noLocomotion || selected->observation.replanOnDeviation) {
        if (!implementation_->routeCurrent(selected->route)) {
            implementation_->fail(
                *selected, PathStatus::staleVolume, "observed route publication changed");
            return finish();
        }
        implementation_->observe(*selected, state.position, deltaTime);
        if (selected->observation.noLocomotion || selected->replanRequired)
            return finish();
    }
    if (!implementation_->remainingRouteCurrent(*selected, selected->segmentIndex)) {
        implementation_->fail(*selected,
                              PathStatus::staleVolume,
                              "active motion plan provider or transition publication changed");
        return finish();
    }

    MovementCommand movement;
    if (dynamics) {
        if (selected->reservationExecution) {
            auto reserved = executeReservedDrivenMovement(selected->controller,
                                                          *dynamics->model,
                                                          dynamics->settings,
                                                          dynamics->observed,
                                                          *selected->reservationExecution,
                                                          deltaTime);
            selected->reservationResult = reserved.reservation;
            driven = std::move(reserved.driven);
        } else {
            driven = driveMovement(selected->controller,
                                   *dynamics->model,
                                   dynamics->settings,
                                   dynamics->observed,
                                   deltaTime);
        }
        movement = driven->movement;
        if (selected->reservationExecution && driven->status != NavigationDrivenStatus::parked)
            movement.reachedPathEnd = false;
        driven->movement = movement;
    } else if (selected->reservationExecution) {
        const auto reserved = executeReservedMovement(
            selected->controller, *selected->reservationExecution, state, deltaTime);
        selected->reservationResult = reserved.reservation;
        movement = reserved.movement;
    } else {
        movement = selected->controller.update(state, deltaTime);
    }
    if (!movement.valid) {
        // Keep occupied reservations after rejection; neither a replan nor a logical stop
        // makes the physical body disappear or authorizes a replacement schedule.
        if (selected->reservationExecution) {
            selected->reservationRecoverable = true;
            selected->state = NavigationServiceState::failed;
            selected->pathStatus = PathStatus::invalidRequest;
            Implementation::setDiagnostic(
                selected->message, "movement rejected; coordinated reservation recovery required");
        } else {
            implementation_->fail(*selected,
                                  PathStatus::noPath,
                                  "movement controller rejected the active path segment");
        }
        return finish();
    }
    if (!movement.reachedPathEnd)
        return finish(std::move(movement));

    const auto* departure =
        selected->plan ? selected->plan->departure(selected->segmentIndex) : nullptr;
    // A geometric endpoint is not yet a resting body. Keep the final controller alive
    // until its ordinary acceleration/jerk-limited stop completes; goal dwell must not
    // fabricate a zero-velocity observation or discard the final braking tick.
    if (!departure && !dynamics
        && (movement.desiredVelocity != Vec3{} || movement.desiredAcceleration != Vec3{})) {
        movement.reachedPathEnd = false;
        return finish(std::move(movement));
    }
    selected->controller.clear();
    if (!departure) {
        selected->state = NavigationServiceState::succeeded;
        selected->message = "destination reached";
        return finish(std::move(movement));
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
        return finish();
    }

    if (!selected->profile.supports(transition.action)) {
        implementation_->fail(*selected,
                              PathStatus::invalidRequest,
                              "agent does not support the selected traversal action");
        return finish();
    }
    try {
        selected->actionExecution =
            implementation_->actions.begin(selected->request, transition, state.position);
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        implementation_->fail(*selected,
                              PathStatus::budgetExceeded,
                              "action execution retained-payload budget exceeded");
        return finish();
    }
    if (!selected->actionExecution) {
        implementation_->fail(
            *selected, PathStatus::noPath, "no available handler for semantic transition");
        return finish();
    }
    selected->state = NavigationServiceState::executingTransition;
    return finish();
}

} // namespace beyond_the_stars

#include <rgn/engine/agents/navigation_observation_settings.h>
#include <rgn/engine/session/execution/action_step.h>
#include <rgn/engine/session/execution/movement_step.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/framework/memory/budget_allocator.h>
#include <rgn/motion/actions/navigation_action_system.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/driven_preparation.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace rgn {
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

bool NavigationService::setBraking(NavigationAgentHandle agent, bool braking) {
    auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    if (!selected)
        return false;
    std::scoped_lock lock(selected->requestMutex);
    if (selected->observation.noLocomotion || selected->reservationExecution
        || selected->planningCancellation || !selected->plan
        || (selected->state != NavigationServiceState::followingPath
            && selected->state != NavigationServiceState::executingTransition))
        return false;
    selected->controller.braking(braking);
    return true;
}

bool NavigationService::setRetainedRouting(NavigationAgentHandle agent,
                                           std::shared_ptr<NavigationDomainRoutes> routing) {
    auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    if (!selected || implementation_->playbackSnapshot)
        return false;
    std::scoped_lock lock(selected->requestMutex);
    selected->retainedRouting = std::move(routing);
    return true;
}

bool NavigationService::setReservationExecution(
    NavigationAgentHandle agent, std::optional<NavigationReservationExecution> execution) {
    auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    if (!selected)
        return false;
    if (execution
        && (!execution->valid() || execution->radius < selected->profile.radius
            || selected->observation.noLocomotion
            || (selected->actionExecution
                && !implementation_->actions.acceptsExternalProposal(*selected->actionExecution,
                                                                     true))))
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

NavigationServiceOutput NavigationService::updateAction(NavigationAgentHandle agent,
                                                        NavigationActionExecutionId execution,
                                                        NavigationMoveRequestId request,
                                                        const MovementState& observed,
                                                        const MovementState& proposed,
                                                        float deltaTime) {
    auto* selected = implementation_ ? implementation_->resolve(agent) : nullptr;
    if (!selected || selected->state != NavigationServiceState::executingTransition
        || selected->actionExecution != execution || selected->request != request
        || !observed.valid() || !proposed.valid() || !std::isfinite(deltaTime) || deltaTime <= 0
        || !std::isfinite(proposed.velocity.length())
        || !((proposed.acceleration - observed.acceleration) / deltaTime).finite()) {
        auto result = status(agent);
        result.movement = {};
        result.message = "invalid or stale external action proposal";
        return result;
    }
    return updateImpl(agent, observed, deltaTime, nullptr, &proposed);
}

NavigationServiceOutput NavigationService::update(NavigationAgentHandle agent,
                                                  const MovementState& state,
                                                  float deltaTime) {
    return updateImpl(agent, state, deltaTime, nullptr);
}
NavigationServiceOutput
NavigationService::updateImpl(NavigationAgentHandle agent,
                              const MovementState& state,
                              float deltaTime,
                              const NavigationDrivenForecast* dynamics,
                              const MovementState* actionProposal,
                              std::optional<NavigationDrivenStepReceipt>* drivenReceipt) {
    if (drivenReceipt)
        drivenReceipt->reset();
    if (!implementation_)
        return {};
    auto* selected = implementation_->resolve(agent);
    if (!selected)
        return implementation_->output(agent, nullptr);
    if (selected->formationExecution) {
        auto result = implementation_->output(agent, selected);
        result.movement = {};
        result.message = "synchronized formation requires a complete group update";
        return result;
    }
    if ((dynamics && !dynamics->valid()) || !state.valid() || !std::isfinite(deltaTime)
        || deltaTime <= 0.0F) {
        implementation_->fail(
            *selected, PathStatus::invalidRequest, "invalid navigation service update state");
        return implementation_->output(agent, selected);
    }

    if (dynamics
        && (selected->observation.noLocomotion || (selected->actionExecution && !actionProposal))) {
        implementation_->fail(*selected,
                              PathStatus::invalidRequest,
                              "physical action routes require a full-state predictor");
        return implementation_->output(agent, selected);
    }
    // Composition selects the historical producer once, AFTER the same input
    // and action-capability gates. The execution stages see its contract only.
    // O(1) own stack/binding work, no allocation, model call or retained state;
    // existing preparation/admission/callback/reclamation costs stay separate.
    // Declare the producer first so the borrowed view dies before its provider.
    std::optional<motion_detail::ModelDrivenMovementPreparation> preparation;
    std::optional<Implementation::StepContext::DrivenInput> drivenInput;
    if (dynamics) {
        preparation.emplace(*dynamics->model);
        drivenInput.emplace(Implementation::StepContext::DrivenInput{
            *preparation, dynamics->settings, dynamics->observed});
    }
    Implementation::StepContext context{*implementation_,
                                        *selected,
                                        agent,
                                        state,
                                        deltaTime,
                                        drivenInput ? &*drivenInput : nullptr,
                                        {},
                                        drivenReceipt};
    if (selected->state == NavigationServiceState::executingTransition) {
        Implementation::ActionStep step{context, actionProposal};
        if (auto result = step.advance())
            return std::move(*result);
    }

    return Implementation::MovementStep{context}.advance();
}

} // namespace rgn

#include <rgn/engine/session/execution/movement_step.h>
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/service_update.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/coordination/navigation_reservations.h>

#include <optional>

namespace rgn {
namespace {
using engine_detail::ServiceCompletionEvidence;
using engine_detail::ServiceCompletionStatus;

// Exact finite physical values, not binary observation identity. Signed zeros
// are equivalent, nonfinite data refuses through valid(). Model force estimates,
// contact hints, gear and actuator metadata are not host pose/derivative facts.
ServiceCompletionStatus observedCompletion(const ServiceCompletionEvidence& evidence,
                                           const NavigationDrivenState& observed) {
    const auto& actual = observed.motion.state;
    const auto& expected = evidence.expected.motion.state;
    if (!observed.valid() || actual.transform != expected.transform
        || actual.linearVelocity != expected.linearVelocity
        || actual.angularVelocity != expected.angularVelocity
        || observed.observedAcceleration != evidence.expected.observedAcceleration)
        return ServiceCompletionStatus::invalidObservation;
    if (actual.linearVelocity != Vec3{} || actual.angularVelocity != Vec3{}
        || observed.observedAcceleration != Vec3{}
        || evidence.source.motion.state.linearVelocity != Vec3{}
        || evidence.source.motion.state.angularVelocity != Vec3{})
        return ServiceCompletionStatus::unsettled;
    return ServiceCompletionStatus::accepted;
}
} // namespace

engine_detail::ServiceCompletionStatus
NavigationService::Implementation::MovementStep::admitCompletion(
    Implementation& service,
    const Agent& target,
    const engine_detail::ServiceCompletionEvidence& evidence,
    const NavigationDrivenState& observed,
    std::optional<NavigationReservationConflict>& reservation) {
    if (target.request != evidence.request || target.completionGeneration != evidence.generation
        || target.segmentIndex != evidence.segment
        || target.state != NavigationServiceState::followingPath)
        return ServiceCompletionStatus::stalePublication;
    // Bound formations cannot finish through this individual owner. Their only
    // detach paths reset the request (generation) or fail it (state); an old
    // individual receipt therefore cannot revive after group ownership ends.
    if (target.observation.noLocomotion || target.formationExecution || target.actionExecution
        || !target.plan || target.plan->segmentCount() != 1 || target.plan->departure(0)
        || target.controller.isBraking())
        return ServiceCompletionStatus::unsupportedContext;
    const auto physical = observedCompletion(evidence, observed);
    if (physical != ServiceCompletionStatus::accepted)
        return physical;
    const auto* plan = target.controller.motionPlan();
    if (!plan || plan->path().points.empty()
        || distance(observed.motion.state.transform.translation,
                    plan->path().points.back().position)
               > target.arrivalTolerance
        || !motion_detail::ControllerIntentAccess::arrivalPrefixConsumed(
            target.controller,
            observed.motion.state.transform.translation,
            target.arrivalTolerance))
        return ServiceCompletionStatus::incompleteRoute;
    if (!service.remainingRouteCurrent(target, target.segmentIndex))
        return ServiceCompletionStatus::staleRoute;
    if (!plan->constraint()
        || !plan->constraint()->permitsSegment(observed.motion.state.transform.translation,
                                               observed.motion.state.transform.translation,
                                               plan->clearanceRadius()))
        return ServiceCompletionStatus::supportRejected;
    if (evidence.reservation) {
        const auto& execution = *evidence.reservation;
        reservation = execution.table->checkStep(
            execution.revision,
            execution.identity,
            execution.radius,
            {evidence.source.motion.state.transform.translation + execution.centerOffset,
             evidence.reservationSeconds},
            {observed.motion.state.transform.translation + execution.centerOffset,
             evidence.reservationSeconds + double(evidence.interval)});
        if (reservation->status != ReservationStatus::success)
            return ServiceCompletionStatus::reservationRejected;
    }
    return ServiceCompletionStatus::accepted;
}

engine_detail::ServiceMovementAcknowledgement
engine_detail::ServiceUpdate::acknowledge(NavigationService& service,
                                          ServiceMovementCompletion& completion,
                                          const NavigationDrivenState& observed) {
    using Implementation = NavigationService::Implementation;
    ServiceMovementAcknowledgement result;
    auto* implementation = service.implementation_.get();
    if (!completion.owner_)
        return result;
    if (completion.owner_ != implementation) {
        result.status = ServiceCompletionStatus::wrongOwner;
        return result;
    }
    if (completion.consumed_) {
        result.status = ServiceCompletionStatus::consumed;
        result.output = implementation->output(completion.evidence_.agent,
                                               implementation->resolve(completion.evidence_.agent));
        return result;
    }
    completion.consumed_ = true; // Claim before every query; no implicit retry on refusal/throw.
    auto* target = implementation->resolve(completion.evidence_.agent);
    if (!target) {
        result.status = ServiceCompletionStatus::stalePublication;
        result.output = implementation->output(completion.evidence_.agent, nullptr);
        return result;
    }
    result.status = Implementation::MovementStep::admitCompletion(
        *implementation, *target, completion.evidence_, observed, result.reservation);
    if (result.status == ServiceCompletionStatus::accepted)
        Implementation::MovementStep::completeDestination(*target);
    result.output = implementation->output(completion.evidence_.agent, target);
    return result;
}
} // namespace rgn

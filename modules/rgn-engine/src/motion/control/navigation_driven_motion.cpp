#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/prediction/driven_preview.h>
#include <rgn/motion/control/velocity_intent.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>

#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn {
bool NavigationDrivenState::valid() const noexcept {
    return motion.valid() && control.valid() && observedAcceleration.finite()
           && validSupportState(support);
}
MovementState NavigationDrivenState::movementState() const noexcept {
    return {motion.state.transform.translation,
            motion.state.linearVelocity,
            observedAcceleration,
            motion.state.transform.forward,
            motion.state.transform.up,
            support};
}
bool NavigationDrivenSettings::valid() const noexcept {
    return driver.valid() && environment.valid() && std::isfinite(parkingSpeed) && parkingSpeed >= 0
           && std::isfinite(parkingAngularSpeed) && parkingAngularSpeed >= 0;
}
namespace {
// Computational provenance, not completion or physical authority. In particular,
// a host parking capture can still report advanced while removing linear motion.
// A returned refusal has no candidate; its measured model work is still retained.
struct DrivenBodyCandidate {
    NavigationDrivenState next;
    NavigationDrivenStepOrigin source;
};
struct DrivenBodyPreparation {
    std::optional<DrivenBodyCandidate> candidate;
    std::size_t modelSteps{};
};

// Movement supplies its retained swept-support oracle, not geometry ownership
// or body authority. The fitter calls this port only after its native dynamic
// gate has admitted a sample, so no duplicated dynamic assessment is needed.
// A refusal records only that sampled fact; it does not prove infeasibility.
// Final response support is checked independently before tracking publication.
// For F native-admissible samples: F swept queries/O(F) scalar bookkeeping,
// O(1) own stack/retained state. Oracle/backend/callback, integration,
// allocation/reclamation costs remain excluded. No CPU gain assumed; see
// test/benchmarks/reports/driven-support-selection-20261031 for attribution.
class DrivenCandidateSupport final : public motion_detail::IMotionDriverConstraint {
public:
    DrivenCandidateSupport(const TrajectoryConstraint& support, float clearance)
        : support_(support), clearance_(clearance) {}
    double violation(const NavigationMotionState& source,
                     const NavigationMotionStep& candidate,
                     float) const override {
        const bool supported = support_.permitsSegment(
            source.transform.translation, candidate.state.transform.translation, clearance_);
        spatialRefusal_ = spatialRefusal_ || !supported;
        return supported ? 0 : std::numeric_limits<double>::infinity();
    }
    [[nodiscard]] NavigationDrivenStatus refusal() const noexcept {
        return spatialRefusal_ ? NavigationDrivenStatus::supportRejected
                               : NavigationDrivenStatus::commandRejected;
    }

private:
    const TrajectoryConstraint& support_;
    float clearance_;
    mutable bool spatialRefusal_{};
};

// Borrow already validated intent/settings/profile/observation for this call.
// The rollout contract permits isolated forecasts, never live-body writes.
// Composition owns its serialized source/clock/workspace and attempt validity.
// No controller cursor, lifecycle or publication authority is accessible here.
// Composition supplies only the candidate-assessment port, not terrain ownership. A hostParking
// source records the caller's explicit promise, not an observed hold or a new
// capability/certificate. The caller separately validates the full result, support and
// transactional controller publication. D-dimensional fixed state work uses
// O(D) time/stack; fitting keeps its configured search and cumulative-work bounds.
// Joint support assessment may change the sampled decisions and actual work.
// Model/callback time, allocations, support queries, rollback and host effects
// retain their owners/costs. No performance or asymptotic gain is claimed.
DrivenBodyPreparation prepareDrivenBody(const NavigationAgentProfile& agent,
                                        const motion_detail::IMotionDriverRollout& rollout,
                                        const NavigationDrivenSettings& settings,
                                        const NavigationDrivenState& observed,
                                        const MovementCommand& command,
                                        bool braking,
                                        float deltaTime,
                                        const motion_detail::IMotionDriverConstraint& support) {
    DrivenBodyPreparation result;
    const auto state = observed.movementState();
    auto next = observed;
    const bool parked =
        settings.parkingEnabled && (command.reachedPathEnd || braking)
        && observed.motion.state.linearVelocity.length() <= settings.parkingSpeed
        && observed.motion.state.angularVelocity.length() <= settings.parkingAngularSpeed
        && motion_detail::permitsDrivenVelocity(
            agent, state.velocity, state.acceleration, {}, deltaTime);
    if (parked) {
        next.motion.state.linearVelocity = {};
        next.motion.state.angularVelocity = {};
        next.observedAcceleration = -observed.motion.state.linearVelocity / deltaTime;
        next.motion.linearAcceleration = next.observedAcceleration;
        next.motion.angularAcceleration = -observed.motion.state.angularVelocity / deltaTime;
    } else {
        auto forward = observed.motion.state.transform.forward;
        Vec3 angular;
        const auto delta = command.target - observed.motion.state.transform.translation;
        if (!command.reachedPathEnd && !braking && delta.lengthSquared() > 0) {
            forward = delta.normalized(0);
            const auto axis = cross(observed.motion.state.transform.forward, forward);
            const float angle =
                std::atan2(axis.length(), dot(observed.motion.state.transform.forward, forward));
            const auto direction =
                axis.lengthSquared() > 0 ? axis.normalized(0) : observed.motion.state.transform.up;
            angular = direction * (angle / settings.driver.horizon);
        }
        // The geometric bearing is independent of the jerk-limited one-tick velocity.
        // Track the angular rate needed to close it, rather than penalizing every turn.
        const auto reference =
            motion_detail::shapeVelocityIntent(agent,
                                               state,
                                               command.desiredVelocity,
                                               deltaTime,
                                               0,
                                               true,
                                               braking || command.reachedPathEnd);
        auto driven = motion_detail::driveMotionTarget(
            rollout,
            settings.driver,
            settings.environment,
            observed.motion.state,
            observed.control,
            motion_detail::MotionDriverTarget{
                reference.desiredVelocity, forward, angular, &agent, observed.observedAcceleration},
            deltaTime,
            support);
        result.modelSteps = driven.result.modelSteps;
        if (!driven.admissible) {
            return result;
        }
        next.motion = driven.result.motion;
        next.control = driven.result.control;
        next.observedAcceleration =
            (next.motion.state.linearVelocity - observed.motion.state.linearVelocity) / deltaTime;
    }
    result.candidate = DrivenBodyCandidate{
        next, parked ? NavigationDrivenStepOrigin::hostParking : NavigationDrivenStepOrigin::model};
    return result;
}

} // namespace

NavigationDrivenMovement
motion_detail::completeDrivenStep(MovementController& controller,
                                  const NavigationDrivenState& observed,
                                  const MovementCommand& intent,
                                  const NavigationDrivenState& next,
                                  NavigationDrivenStepOrigin source,
                                  std::size_t modelSteps,
                                  float deltaTime,
                                  std::optional<NavigationDrivenStepOrigin>* origin) {
    if (origin)
        origin->reset();
    NavigationDrivenMovement result;
    result.modelSteps = modelSteps;
    const auto* plan = controller.motionPlan();
    const auto state = observed.movementState();
    auto command = intent;
    if (!next.valid())
        return result;
    if (!plan->constraint()->permitsSegment(
            state.position, next.motion.state.transform.translation, plan->clearanceRadius())) {
        result.status = NavigationDrivenStatus::supportRejected;
        return result;
    }
    motion_detail::ControllerIntentAccess::record(controller, state, intent, deltaTime);
    result.next = next;
    command.desiredVelocity = next.motion.state.linearVelocity;
    command.desiredAcceleration = next.observedAcceleration;
    command.desiredJerk = (next.observedAcceleration - state.acceleration) / deltaTime;
    command.desiredForward = next.motion.state.transform.forward;
    command.desiredUp = next.motion.state.transform.up;
    command.desiredSpeed = command.desiredVelocity.length();
    command.desiredDirection = command.desiredVelocity.normalized(0);
    result.movement = command;
    result.status =
        source == NavigationDrivenStepOrigin::hostParking && next.observedAcceleration == Vec3{}
            ? NavigationDrivenStatus::parked
            : NavigationDrivenStatus::advanced;
    if (origin)
        *origin = source;
    return result;
}

motion_detail::DrivenStepPreparation
motion_detail::prepareDrivenStep(MovementController& controller,
                                 const IMotionDriverRollout& rollout,
                                 const NavigationDrivenSettings& settings,
                                 const NavigationDrivenState& observed,
                                 float deltaTime,
                                 bool prefixRefused,
                                 std::optional<NavigationDrivenStepOrigin>* origin,
                                 const IDrivenIntentSelection* selection) {
    if (origin)
        origin->reset();
    DrivenStepPreparation preparation;
    auto& result = preparation.movement;
    if (!movementPredictionSupportsDriven(controller.predictionMode())) {
        result.status = NavigationDrivenStatus::unsupportedPlan;
        return preparation;
    }
    if (!controller.valid() || !rollout.valid() || !settings.valid() || !observed.valid()
        || !std::isfinite(deltaTime) || deltaTime <= 0)
        return preparation;
    const auto* plan = controller.motionPlan();
    if (!plan || plan->segmentCount() != 1 || plan->departure(0) || !plan->constraint()) {
        result.status = NavigationDrivenStatus::unsupportedPlan;
        return preparation;
    }
    motion_detail::ControllerStepTransaction transaction(controller);
    const auto state = observed.movementState();
    // A factual physical-prefix refusal requests braking regardless of the
    // retained path representation. Curve anticipation shapes a tracking target;
    // it does not express a stop after the model has already rejected that
    // continuation. Reuse the existing transient support-brake intent for both
    // discrete and fitted plans. The SAME model, native limits, swept support
    // and independent final response still decide acceptance; this is no
    // stopping/continuation certificate or permission to apply. It neither
    // changes caller braking mode nor synthesizes ordered progress/arrival.
    const bool supportBrake = prefixRefused && !controller.isBraking();
    const auto intent =
        supportBrake
            ? motion_detail::ControllerIntentAccess::supportBrake(controller, state, deltaTime)
            : motion_detail::ControllerIntentAccess::follow(controller, state, deltaTime, false);
    if (!intent.valid) {
        result.status = NavigationDrivenStatus::commandRejected;
        return preparation;
    }
    if (selection) {
        const auto selected = selection->select(intent);
        if (selected == DrivenIntentSelection::deferBody) {
            preparation.deferredIntent = intent;
            return preparation;
        }
        if (selected == DrivenIntentSelection::unsupported) {
            result.status = NavigationDrivenStatus::unsupportedPlan;
            return preparation;
        }
        if (selected != DrivenIntentSelection::prepareBody)
            return preparation;
    }
    const DrivenCandidateSupport support{*plan->constraint(), plan->clearanceRadius()};
    const auto body = prepareDrivenBody(controller.agent(),
                                        rollout,
                                        settings,
                                        observed,
                                        intent,
                                        controller.isBraking() || supportBrake,
                                        deltaTime,
                                        support);
    result.modelSteps = body.modelSteps;
    if (!body.candidate) {
        result.status = support.refusal();
        return preparation;
    }
    const auto& candidate = *body.candidate;
    const auto& next = candidate.next;
    result = motion_detail::completeDrivenStep(
        controller, observed, intent, next, candidate.source, result.modelSteps, deltaTime, origin);
    if (!result.movement.valid)
        return preparation;
    transaction.commit();
    return preparation;
}
NavigationDrivenMovement
motion_detail::driveMovementStep(MovementController& controller,
                                 const IMotionDriverRollout& rollout,
                                 const NavigationDrivenSettings& settings,
                                 const NavigationDrivenState& observed,
                                 float deltaTime,
                                 bool prefixRefused,
                                 std::optional<NavigationDrivenStepOrigin>* origin) {
    return prepareDrivenStep(
               controller, rollout, settings, observed, deltaTime, prefixRefused, origin, nullptr)
        .movement;
}
NavigationDrivenMovement driveMovement(MovementController& controller,
                                       const INavigationMotionModel& model,
                                       const NavigationDrivenSettings& settings,
                                       const NavigationDrivenState& observed,
                                       float deltaTime,
                                       std::optional<NavigationDrivenStepOrigin>& origin) {
    origin.reset();
    if (!movementPredictionSupportsDriven(controller.predictionMode())) {
        NavigationDrivenMovement unsupported;
        unsupported.status = NavigationDrivenStatus::unsupportedPlan;
        return unsupported;
    }
    const motion_detail::StatelessMotionDriverRollout rollout{model};
    return motion_detail::preparePredictedDrivenMovement(
               controller,
               observed,
               motion_detail::requiresDrivenPreview(
                   controller, rollout, settings, observed, deltaTime),
               [&](MovementController& owner, const NavigationDrivenState& state) {
                   return motion_detail::DrivenStepPreparation{
                       motion_detail::driveMovementStep(
                           owner, rollout, settings, state, deltaTime, false, nullptr),
                       std::nullopt};
               },
               [&](MovementController& owner,
                   const NavigationDrivenState& state,
                   bool prefixRefused,
                   std::optional<NavigationDrivenStepOrigin>* selected) {
                   return motion_detail::DrivenStepPreparation{
                       motion_detail::driveMovementStep(
                           owner, rollout, settings, state, deltaTime, prefixRefused, selected),
                       std::nullopt};
               },
               &origin)
        .movement;
}
NavigationDrivenMovement driveMovement(MovementController& controller,
                                       const INavigationMotionModel& model,
                                       const NavigationDrivenSettings& settings,
                                       const NavigationDrivenState& observed,
                                       float deltaTime) {
    std::optional<NavigationDrivenStepOrigin> origin;
    return driveMovement(controller, model, settings, observed, deltaTime, origin);
}
} // namespace rgn

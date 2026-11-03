#pragma once

#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/motion/trajectory/motion_plan.h>

#include <cmath>
#include <concepts>
#include <cstddef>
#include <optional>

namespace rgn::motion_detail {
// Intrinsic single-plan gate shared by already prepared response producers.
// No source read, rollout, controller mutation, callback or execution grant.
[[nodiscard]] inline NavigationDrivenStatus
drivenResponseRequestStatus(const MovementController& controller,
                            const NavigationDrivenSettings& settings,
                            const NavigationDrivenState& observed,
                            float interval) {
    const auto* plan = controller.motionPlan();
    if (!movementPredictionSupportsDriven(controller.predictionMode()) || !controller.valid()
        || !plan || plan->segmentCount() != 1 || plan->departure(0) || !plan->constraint())
        return NavigationDrivenStatus::unsupportedPlan;
    return settings.valid() && observed.valid() && std::isfinite(interval) && interval > 0
               ? NavigationDrivenStatus::advanced
               : NavigationDrivenStatus::invalidRequest;
}
// Borrowed response source for one serialized call. Returns the already
// certified SAME observation/frame/interval response, or no response. It owns
// provenance, capabilities, closed-physics validation and work accounting.
// Never mutates live physics, reenters, refreshes a source or retries; original
// exceptions propagate. It may be called once, after intrinsic request gates.
template <class Source>
concept DrivenResponsePreparation = requires(const Source& source,
                                             const NavigationDrivenSettings& settings,
                                             const NavigationDrivenState& observed,
                                             float interval) {
    { source(settings, observed, interval) } -> std::same_as<std::optional<NavigationDrivenState>>;
};
// One native geometric proposal, borrowed from the SAME unmoved controller and
// observation during a serialized attempt. Capture restores all provisional
// tracking before returning; applying the token only restores that captured
// tracking, never queries geometry again or grants physical/publication rights.
// Route, settings, mode and controller ownership must remain unchanged through
// response admission. No token may survive that attempt or renew its work.
// O(1) own value/checkpoint storage and capture/restore work, excluding the one
// existing follow/oracle/callback operation. No allocation, extra prediction or
// claimed CPU gain. This permits one joint host prediction after ALL intents.
class DrivenPreparedIntent final {
public:
    [[nodiscard]] static std::optional<DrivenPreparedIntent>
    capture(MovementController& controller, const MovementState& source, float interval) {
        if (!controller.valid() || !source.valid() || !std::isfinite(interval) || interval <= 0)
            return std::nullopt;
        ControllerStepTransaction restore{controller};
        const auto command = ControllerIntentAccess::follow(controller, source, interval, false);
        if (!command.valid)
            return std::nullopt;
        return DrivenPreparedIntent{controller, source, interval, command};
    }
    [[nodiscard]] const MovementCommand& movement() const noexcept {
        return command_;
    }
    [[nodiscard]] bool apply(MovementController& controller,
                             const MovementState& source,
                             float interval) const noexcept {
        if (&controller != owner_ || controller.motionPlan() != plan_ || interval != interval_
            || source.position != source_.position || source.velocity != source_.velocity
            || source.acceleration != source_.acceleration || source.forward != source_.forward
            || source.up != source_.up || source.support != source_.support)
            return false;
        tracking_.restore(controller);
        return true;
    }

private:
    DrivenPreparedIntent(const MovementController& controller,
                         const MovementState& source,
                         float interval,
                         const MovementCommand& command)
        : owner_(&controller), plan_(controller.motionPlan()), source_(source), interval_(interval),
          command_(command), tracking_(controller) {}
    const MovementController* owner_;
    const MotionPlan* plan_;
    MovementState source_;
    float interval_;
    MovementCommand command_;
    ControllerTrackingState tracking_;
};
// Shared native admission of an already prepared body: limits, geometric
// intent, swept retained support, progress recording and origin. The consumer
// owns an OUTER transaction when scene/cohort/source admission follows; this
// inner transaction commits only a complete native response. No World/grant,
// parking promise, fit or extra integration is manufactured here. modelSteps
// is the producer's factual work, retained on refusal; no work reset/refund.
// O(1) own value/checkpoint space and ordering work; source/native geometry,
// oracle callbacks, allocation/refcounts/reclamation retain their costs. This
// extraction preserves admission order, without a CPU/asymptotic gain claim.
// A supplied prepared intent belongs to this exact controller/source/interval;
// it restores its captured tracking instead of calling follow a second time.
// The ordinary null-token path keeps its existing response-before-intent order.
// Either path retains response work on binding/limit/support refusal. An outer
// owner still admits live source, permission and the complete cohort afterwards.
template <DrivenResponsePreparation Source>
[[nodiscard]] NavigationDrivenMovement
prepareDrivenResponse(MovementController& controller,
                      const NavigationDrivenSettings& settings,
                      const NavigationDrivenState& observed,
                      float interval,
                      std::size_t modelSteps,
                      const Source& source,
                      std::optional<NavigationDrivenStepOrigin>& origin,
                      const DrivenPreparedIntent* preparedIntent = nullptr) {
    origin.reset();
    NavigationDrivenMovement result;
    result.modelSteps = modelSteps;
    result.status = drivenResponseRequestStatus(controller, settings, observed, interval);
    if (result.status != NavigationDrivenStatus::advanced)
        return result;
    const auto next = source(settings, observed, interval);
    if (!next
        || !permitsDrivenVelocity(controller.agent(),
                                  observed.motion.state.linearVelocity,
                                  observed.observedAcceleration,
                                  next->motion.state.linearVelocity,
                                  interval)) {
        result.status = NavigationDrivenStatus::commandRejected;
        return result;
    }
    ControllerStepTransaction rollback{controller};
    const auto state = observed.movementState();
    if (preparedIntent && !preparedIntent->apply(controller, state, interval)) {
        result.status = NavigationDrivenStatus::commandRejected;
        return result;
    }
    const auto intent = preparedIntent
                            ? preparedIntent->movement()
                            : ControllerIntentAccess::follow(controller, state, interval, false);
    if (!intent.valid) {
        result.status = NavigationDrivenStatus::commandRejected;
        return result;
    }
    result = completeDrivenStep(controller,
                                observed,
                                intent,
                                *next,
                                NavigationDrivenStepOrigin::model,
                                modelSteps,
                                interval,
                                &origin);
    if (result.movement.valid)
        rollback.commit();
    return result;
}
// Synchronous candidate producer, not admission or body authority. Composition
// borrows one model/captured source whose lifetime and serialized validity cover
// this call. Settings, observation, controller and origin never escape. No live
// host mutation, controller replacement, reentry, retry or work-credit renewal.
// A complete candidate carries its computational origin and actual work count;
// this is not a new terrain/contact/host certificate. Failure clears origin and
// preserves its spent work; exceptions retain their original type/effects.
// Preparation may commit provisional tracking on success. A consumer with later
// admission owns an OUTER ControllerStepTransaction, including producer throws.
// valid() observes intrinsic producer validity only, with no model integration.
// Each implementation retains its fitting/capture/callback/resource costs.
class IDrivenMovementPreparation {
public:
    IDrivenMovementPreparation() = default;
    virtual ~IDrivenMovementPreparation() = default;
    IDrivenMovementPreparation(const IDrivenMovementPreparation&) = delete;
    IDrivenMovementPreparation& operator=(const IDrivenMovementPreparation&) = delete;
    IDrivenMovementPreparation(IDrivenMovementPreparation&&) = delete;
    IDrivenMovementPreparation& operator=(IDrivenMovementPreparation&&) = delete;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    [[nodiscard]] virtual NavigationDrivenMovement
    prepare(MovementController&,
            const NavigationDrivenSettings&,
            const NavigationDrivenState&,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const = 0;
};

// Existing public model behavior, selected by composition. Stack-only borrow;
// no captured World, allocation, new model call or per-agent retained state.
// O(1) own dispatch/storage; existing driver/preview/geometry/model/callback,
// allocation/reclamation costs remain unchanged and excluded. No CPU gain.
class ModelDrivenMovementPreparation final : public IDrivenMovementPreparation {
public:
    explicit ModelDrivenMovementPreparation(const INavigationMotionModel& model) noexcept
        : model_(model) {}
    [[nodiscard]] bool valid() const noexcept override {
        return model_.valid();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        return driveMovement(controller, model_, settings, observed, interval, origin);
    }

private:
    const INavigationMotionModel& model_;
};

// Same reserved hold, complete-candidate admission and rollback as the public
// model entry point. The producer is called at most once, only outside an
// eligible explicit host hold. Reservation refusal never retries production or
// refunds its work. This commits internal tracking, never external host physics.
// O(1) own dispatch/retained space in addition to existing producer, controller,
// reservation-query/callback/allocation/reclamation costs. No new public mode.
[[nodiscard]] NavigationReservedDrivenMovement
executeReservedDrivenPreparation(MovementController& controller,
                                 const IDrivenMovementPreparation& preparation,
                                 const NavigationDrivenSettings& dynamics,
                                 const NavigationDrivenState& observed,
                                 const NavigationReservationExecution& execution,
                                 float deltaTime,
                                 std::optional<NavigationDrivenStepOrigin>& origin);
} // namespace rgn::motion_detail

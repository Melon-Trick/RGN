#pragma once

#include <rgn/motion/control/preparation/driven_response.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <tuple>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "../../src/physics/world_attempt.h"
#include "ground_terminal_driven.h"
#include "ground_tracking_continuation.h"
#include "ground_tracking_contract.h"
#include "ground_tracking_source.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::ground {
// Private candidate producer for the actual Service controller. Composition
// keeps source/attempt/map/continuation and output facts alive until later host
// application/acknowledgement, serializing all mutations. No World borrow or
// effect. The source-only view is copied with THIS call's actual dynamics;
// observation/interval must match the captured source and preceding receipt.
// Tracking retains the complete stop certificate and the preparer's own origin.
// A typed stopping choice prepares its already owned suffix in the SAME call,
// before native admission. Deferred/refused choices stay typed without another
// strategy, publication or acknowledgement. No retry after native refusal.
// O(1) own storage/dispatch plus the existing continuation/fit/replay costs;
// no own heap, new algorithm, budget default or authority. Callback/backend,
// support/allocation/reclamation costs retain their owners. One use per frame.
template <GroundStoppingFamily Family>
class GroundStoppingServicePreparation;

template <GroundStoppingFamily Family>
class GroundTrackingServicePreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    GroundTrackingServicePreparation(GroundTrackingContinuation<Family>& continuation,
                                     const GroundCapturedTrackingSource& source,
                                     physics_detail::PhysicsWorldAttempt& attempt,
                                     const physics_detail::VelocityControlMap& map,
                                     const PhysicsState& observed,
                                     Vec3 goal,
                                     std::size_t leg,
                                     std::size_t tick,
                                     std::size_t remaining,
                                     GroundTrackingPreparation& selected,
                                     typename GroundTrackingContinuation<Family>::StopSlot& slot,
                                     GroundTrackingStopPreparation& prepared)
        : continuation_(continuation), source_(source), attempt_(attempt), map_(map),
          observed_(observed), goal_(goal), leg_(leg), tick_(tick), remaining_(remaining),
          selected_(selected), slot_(slot), prepared_(prepared) {}
    [[nodiscard]] bool valid() const noexcept override {
        return !used_ && !slot_ && map_.valid() && source_.offset.finite();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        origin.reset();
        if (!valid())
            return {};
        used_ = true;
        // A new claimed frame owns fresh facts even when intrinsic capability
        // validation refuses before selection. Never dispatch a prior frame.
        selected_ = {};
        const auto status =
            motion_detail::drivenResponseRequestStatus(controller, settings, observed, interval);
        if (status != NavigationDrivenStatus::advanced) {
            NavigationDrivenMovement refused;
            refused.status = status;
            return refused;
        }
        validate(settings, observed, interval);
        auto source = source_;
        source.settings = settings;
        selected_ = continuation_.prepare(
            source, controller, attempt_, map_, observed_, goal_, leg_, tick_, remaining_);
        if (selected_.choice == GroundTrackingChoice::stopping)
            return stopping(controller, settings, observed, interval, origin);
        if (selected_.choice != GroundTrackingChoice::tracking) {
            auto refused = selected_.step.movement;
            refused.movement.valid = false;
            refused.status = NavigationDrivenStatus::commandRejected;
            return refused;
        }
        origin = source.origin;
        return selected_.step.movement;
    }

private:
    // Complete an already selected continuation INSIDE this candidate callback,
    // before the single enclosing native admission. The failed/unavailable
    // ordinary body is not published or retried. Its typed cause and paid work
    // remain in selected/the same cumulative ledger; only the existing stop
    // owner prepares its independently certified suffix, once. Caller owns the
    // returned lease through later host apply/rejection. No World or grant here.
    // O(1) own dispatch/count arithmetic and value origin, no own allocation;
    // existing O(H) stop replay for H commands, callbacks/backend/support and
    // allocation/reclamation costs stay separate. This is composition, no CPU
    // optimization. Overflow throws before origin publication/physical effects.
    NavigationDrivenMovement stopping(MovementController& controller,
                                      const NavigationDrivenSettings& settings,
                                      const NavigationDrivenState& observed,
                                      float interval,
                                      std::optional<NavigationDrivenStepOrigin>& origin) const {
        GroundStoppingServicePreparation<Family> producer{continuation_,
                                                          attempt_,
                                                          slot_,
                                                          map_,
                                                          observed_,
                                                          observed.observedAcceleration,
                                                          source_.offset,
                                                          remaining_,
                                                          prepared_};
        std::optional<NavigationDrivenStepOrigin> selectedOrigin;
        auto result = producer.prepare(controller, settings, observed, interval, selectedOrigin);
        const auto spent = selected_.step.movement.modelSteps;
        if (spent > std::numeric_limits<std::size_t>::max() - result.modelSteps)
            throw std::overflow_error("selected stopping model-work count extent");
        result.modelSteps += spent;
        if (result.movement.valid)
            origin = selectedOrigin;
        return result;
    }
    void validate(const NavigationDrivenSettings& settings,
                  const NavigationDrivenState& observed,
                  float interval) const {
        const auto closed = attempt_.preview().linearSource();
        if (!closed)
            throw physics_detail::PhysicsRolloutError{
                physics_detail::PhysicsBranchFailure::unsupportedSource, std::nullopt};
        physics_detail::validateLinearMotionRequest(
            *closed,
            physics_detail::linearMotionState(*closed, source_.offset),
            {settings.driver, settings.environment, observed.motion.state, interval},
            observed.control);
        if (interval != source_.scenario.timeStep || !sameInputState(closed->observation, observed_)
            || observed.observedAcceleration
                   != (observed_.velocity - source_.previousVelocity) / interval
            || components(observed.control) != components(source_.control))
            throw std::invalid_argument("tracking Service frame differs from captured inputs");
    }
    static auto components(const NavigationMotionControl& control) {
        return std::tie(control.throttle,
                        control.brake,
                        control.steering,
                        control.pitch,
                        control.yaw,
                        control.roll,
                        control.lift);
    }
    GroundTrackingContinuation<Family>& continuation_;
    GroundCapturedTrackingSource source_;
    physics_detail::PhysicsWorldAttempt& attempt_;
    const physics_detail::VelocityControlMap& map_;
    const PhysicsState observed_;
    Vec3 goal_;
    std::size_t leg_, tick_, remaining_;
    GroundTrackingPreparation& selected_;
    typename GroundTrackingContinuation<Family>::StopSlot& slot_;
    GroundTrackingStopPreparation& prepared_;
    mutable bool used_{};
};

// The owning orchestration explicitly chooses its already retained stop. This
// producer only splits prepareAdvance from applyAdvance at Service publication;
// it does not silently turn any refusal into that choice. Same nonmovable slot,
// source/controller/map lifetime and no World contract as terminal preparation.
// Initial independent check and whole suffix replay are retained. O(H) existing
// replay work for H commands plus O(1) wrapper state; no additional evaluation,
// allocation or authority. Backend/policy/callback/reclamation costs excluded.
template <GroundStoppingFamily Family>
class GroundStoppingServicePreparation final : public motion_detail::IDrivenMovementPreparation {
    using Continuation = GroundTrackingContinuation<Family>;

public:
    GroundStoppingServicePreparation(Continuation& continuation,
                                     physics_detail::PhysicsWorldAttempt& attempt,
                                     typename Continuation::StopSlot& slot,
                                     const physics_detail::VelocityControlMap& map,
                                     PhysicsState source,
                                     Vec3 acceleration,
                                     Vec3 offset,
                                     std::size_t remaining,
                                     GroundTrackingStopPreparation& prepared)
        : continuation_(continuation), attempt_(attempt), slot_(slot), map_(map), source_(source),
          acceleration_(acceleration), offset_(offset), remaining_(remaining), prepared_(prepared) {
    }
    [[nodiscard]] bool valid() const noexcept override {
        return !used_ && !slot_ && map_.valid() && offset_.finite() && acceleration_.finite();
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        origin.reset();
        if (!valid())
            return {};
        used_ = true;
        NavigationDrivenMovement result;
        result.status =
            motion_detail::drivenResponseRequestStatus(controller, settings, observed, interval);
        if (result.status != NavigationDrivenStatus::advanced)
            return result;
        prepared_ = continuation_.prepareAdvance(
            controller, attempt_, source_, acceleration_, offset_, remaining_, slot_);
        if (!prepared_.prepared()) {
            result.status = NavigationDrivenStatus::commandRejected;
            result.modelSteps = prepared_.replayedSteps;
            return result;
        }
        GroundTerminalDrivenPreparation captured{*slot_, map_, offset_};
        return captured.prepare(controller, settings, observed, interval, origin);
    }

private:
    Continuation& continuation_;
    physics_detail::PhysicsWorldAttempt& attempt_;
    typename Continuation::StopSlot& slot_;
    const physics_detail::VelocityControlMap& map_;
    PhysicsState source_;
    Vec3 acceleration_, offset_;
    std::size_t remaining_;
    GroundTrackingStopPreparation& prepared_;
    mutable bool used_{};
};
} // namespace rgn::test_lab::test::ground

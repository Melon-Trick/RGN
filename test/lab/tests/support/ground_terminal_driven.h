#pragma once

#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/driven_preparation.h>
#include <rgn/motion/control/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <concepts>
#include <optional>
#include <stdexcept>

#include "../../src/physics/context.h"
#include "../../src/physics/motion_driver_rollout.h"
#include "../../src/physics/velocity_control_map.h"
#include "ground_terminal_execution.h"

namespace rgn::test_lab::test::ground {
// Same intrinsic single-plan capability gate for captured and Service-prepared
// terminal producers. No controller mutation, source read or backend operation.
[[nodiscard]] inline NavigationDrivenStatus
terminalDrivenRequestStatus(const MovementController& controller,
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
template <class Step>
concept PreparedGroundTerminalStep = requires(const Step& step) {
    { step.prepared() } -> std::same_as<bool>;
    { step.result() } -> std::same_as<const GroundTerminalStepResult&>;
    {
        step.source()
    } -> std::same_as<const std::optional<physics_detail::PhysicsLinearBranchSource>&>;
    { step.command() } -> std::same_as<const std::optional<GroundPreparedTerminalCommand>&>;
};

// Private synchronous producer of an ALREADY fully certified sequence response.
// The lease, executor, attempt, same immutable profile/support and explicit map
// outlive this adapter and the enclosing Service call. Composition prepares
// against that Service leaf, serializes all mutations, and separately owns the
// later actual application/acknowledgement. No World/worker pointer is borrowed.
// One call consumes this producer before callbacks; no implicit retry, fit,
// capture, work refund, new parking promise or authority transfer. The original
// lease alone applies its exact command. We require an exactly representable
// normalized control: an inverse that changes the raw request refuses, without
// clipping or a second evaluation. Source derivative/interval are bound facts.
// Native limits, final swept support and tracking recording retain their owners;
// the consumer's outer admission transaction still owns later rollback.
// Every response is model-origin advanced, including the last resting receipt.
// A finite observed rest is NOT the public indefinite hostParking contract.
// O(1) own arithmetic/stack/retained references, no heap or backend call. The
// fixed-size inverse, native intent/support/recording, callbacks, allocations,
// exception diagnostics and reclamation retain their declared separate costs.
// Model work is the lease's already paid replay count, not another integration.
template <PreparedGroundTerminalStep Step>
class GroundTerminalDrivenPreparation final : public motion_detail::IDrivenMovementPreparation {
public:
    GroundTerminalDrivenPreparation(const Step& step,
                                    const physics_detail::VelocityControlMap& map,
                                    Vec3 offset) noexcept
        : step_(step), map_(map), offset_(offset) {}
    [[nodiscard]] bool valid() const noexcept override {
        return !used_ && step_.prepared() && step_.source() && step_.command()
               && step_.result().certificate.accepted() && step_.result().certificate.first
               && offset_.finite() && map_.valid()
               && physics_detail::validLinearMotionSource(
                   *step_.source(), physics_detail::linearMotionState(*step_.source(), offset_));
    }
    [[nodiscard]] NavigationDrivenMovement
    prepare(MovementController& controller,
            const NavigationDrivenSettings& settings,
            const NavigationDrivenState& observed,
            float interval,
            std::optional<NavigationDrivenStepOrigin>& origin) const override {
        origin.reset();
        NavigationDrivenMovement result;
        if (!valid())
            return result;
        used_ = true;
        result.modelSteps = step_.result().certificate.replay.written;
        result.status = terminalDrivenRequestStatus(controller, settings, observed, interval);
        if (result.status != NavigationDrivenStatus::advanced)
            return result;
        const auto next = body(settings, observed, interval);
        if (!next
            || !motion_detail::permitsDrivenVelocity(controller.agent(),
                                                     observed.motion.state.linearVelocity,
                                                     observed.observedAcceleration,
                                                     next->motion.state.linearVelocity,
                                                     interval)) {
            result.status = NavigationDrivenStatus::commandRejected;
            return result;
        }
        motion_detail::ControllerStepTransaction rollback{controller};
        const auto intent = motion_detail::ControllerIntentAccess::follow(
            controller, observed.movementState(), interval, false);
        if (!intent.valid) {
            result.status = NavigationDrivenStatus::commandRejected;
            return result;
        }
        result = motion_detail::completeDrivenStep(controller,
                                                   observed,
                                                   intent,
                                                   *next,
                                                   NavigationDrivenStepOrigin::model,
                                                   result.modelSteps,
                                                   interval,
                                                   &origin);
        if (result.movement.valid)
            rollback.commit();
        return result;
    }

private:
    std::optional<NavigationDrivenState> body(const NavigationDrivenSettings& settings,
                                              const NavigationDrivenState& observed,
                                              float interval) const {
        const auto& command = *step_.command();
        if (interval != command.interval
            || observed.observedAcceleration != command.sourceAcceleration)
            throw std::invalid_argument(
                "terminal driver observation differs from certified source derivative/grid");
        const auto control = map_.controlFor(command.velocity);
        if (!control || map_.request(*control) != command.velocity)
            return std::nullopt;
        const auto source = physics_detail::linearMotionState(*step_.source(), offset_);
        physics_detail::validateLinearMotionRequest(
            *step_.source(),
            source,
            {settings.driver, settings.environment, observed.motion.state, interval},
            *control);
        auto next = observed;
        next.motion = physics_detail::linearMotionResponse(
            source, offset_, *step_.result().certificate.first, source.linearVelocity, interval);
        next.control = *control;
        next.observedAcceleration = next.motion.linearAcceleration;
        return next;
    }
    const Step& step_;
    const physics_detail::VelocityControlMap& map_;
    Vec3 offset_;
    mutable bool used_{};
};
} // namespace rgn::test_lab::test::ground

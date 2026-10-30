#pragma once

#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/control/navigation_reservation_execution.h>
#include <rgn/motion/models/navigation_motion_driver.h>

#include <functional>
#include <optional>
#include <utility>

namespace rgn {
struct NavigationPendingAction;
/// Complete physical observation, without a mutable live model or body owner.
struct NavigationDrivenState {
    NavigationMotionStep motion;
    NavigationMotionControl control;
    /// Difference of host-observed velocities, which may differ from the model's force estimate.
    Vec3 observedAcceleration{};
    NavigationSupportState support{NavigationSupportState::unknown};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] MovementState movementState() const noexcept;
};
/// Pure full-body action proposal, including orientation, angular motion, controls and contact.
/// A refusal publishes no movement. Completion is consumed on the next observed tick.
struct NavigationDrivenActionPrediction {
    NavigationDrivenState state;
    bool complete{};
    /// End at an explicitly held resting body while braking, before the action destination.
    /// Mutually exclusive with complete. Acknowledged on the next fresh observed tick;
    /// the movement request becomes cancelled and retains its goal for a reserved replan.
    bool interrupted{};
};
using NavigationDrivenActionPredictor =
    std::function<std::optional<NavigationDrivenActionPrediction>(
        const NavigationPendingAction&, const NavigationDrivenState&, float)>;
struct NavigationDrivenSettings {
    NavigationMotionDriverSettings driver;
    NavigationMotionEnvironment environment;
    /// Explicit host promise to hold a settled body at the destination. Never inferred from
    /// the model kind, contact, or absence of actuator input. Required for finite goal holds.
    bool parkingEnabled{configuration::defaults::motion::driven::parkingEnabled};
    float parkingSpeed{configuration::defaults::motion::driven::parkingSpeed};
    float parkingAngularSpeed{configuration::defaults::motion::driven::parkingAngularSpeed};
    /// Stateless host action physics; may be called concurrently by formation workers.
    /// No live body/world/Engine mutation. Exceptions propagate before advancing the action.
    NavigationDrivenActionPredictor actionPrediction;

    NavigationDrivenSettings& actions(NavigationDrivenActionPredictor value) {
        actionPrediction = std::move(value);
        return *this;
    }

    NavigationDrivenSettings& actuators(NavigationMotionDriverSettings value) noexcept {
        driver = value;
        return *this;
    }
    NavigationDrivenSettings& medium(NavigationMotionEnvironment value) noexcept {
        environment = value;
        return *this;
    }
    NavigationDrivenSettings& parking(bool value = true) noexcept {
        parkingEnabled = value;
        return *this;
    }
    NavigationDrivenSettings& parkingThresholds(float linear, float angular) noexcept {
        parkingSpeed = linear;
        parkingAngularSpeed = angular;
        return *this;
    }

    [[nodiscard]] bool valid() const noexcept;
};
enum class NavigationDrivenStatus {
    advanced,
    parked,
    invalidRequest,
    unsupportedPlan,
    commandRejected,
    supportRejected,
};
struct NavigationDrivenMovement {
    NavigationDrivenStatus status{NavigationDrivenStatus::invalidRequest};
    NavigationDrivenState next;
    MovementCommand movement;
    std::size_t modelSteps{};
};
/// Fit actuators, integrate the actual model and certify the resulting swept anchor against
/// retained terrain support. Failure preserves the controller's progress and caller's state.
/// Model exceptions propagate without committing progress. One continuous MotionPlan is
/// required; the caller still checks shape contacts, neighbours and space-time reservations
/// before applying next. A parked result requires the host to hold that pose explicitly.
/// A controller prediction policy lacking driven support returns unsupportedPlan before
/// invoking the model; no ordinary-controller approximation or policy fallback is performed.
[[nodiscard]] NavigationDrivenMovement driveMovement(MovementController& controller,
                                                     const INavigationMotionModel& model,
                                                     const NavigationDrivenSettings& settings,
                                                     const NavigationDrivenState& observed,
                                                     float deltaTime);

struct NavigationDrivenSchedule {
    NavigationMotionSchedule schedule;
    NavigationDrivenState terminal;
    std::size_t modelSteps{};
};
/// Owned model/snapshot captured for a worker forecast. The stateless model contract permits
/// concurrent previews; observations are values, never references into a live body.
struct NavigationDrivenForecast {
    std::shared_ptr<const INavigationMotionModel> model;
    NavigationDrivenSettings settings;
    NavigationDrivenState observed;

    [[nodiscard]] bool valid() const noexcept {
        return model && model->valid() && settings.valid() && observed.valid();
    }
    [[nodiscard]] bool canHold() const noexcept {
        return valid() && settings.parkingEnabled && observed.motion.state.linearVelocity == Vec3{}
               && observed.motion.state.angularVelocity == Vec3{}
               && observed.observedAcceleration == Vec3{};
    }
};
/// Isolated rollout using exactly driveMovement, retaining angular state, gears and controls.
/// Does not call a live action handler or move a body. Explicit parking is required to publish
/// the final stationary goal hold. Failure publishes no partial points or terminal state.
[[nodiscard]] NavigationDrivenSchedule
buildDrivenSchedule(const MovementController& controller,
                    const INavigationMotionModel& model,
                    const NavigationDrivenSettings& dynamics,
                    const NavigationDrivenState& observed,
                    const NavigationMotionScheduleSettings& settings = {});
/// Controlled full-state rollout; failures publish no partial schedule.
[[nodiscard]] NavigationDrivenSchedule
buildDrivenSchedule(const MovementController& controller,
                    const INavigationMotionModel& model,
                    const NavigationDrivenSettings& dynamics,
                    const NavigationDrivenState& observed,
                    const NavigationMotionScheduleSettings& settings,
                    const QueryControl& execution);
struct NavigationReservedDrivenMovement {
    NavigationDrivenMovement driven;
    NavigationReservationConflict reservation{ReservationStatus::invalidRequest};
    bool waiting{};
};
/// Certify the actual integrated centre against the reservation before publishing a proposal.
/// A scheduled stationary wait requires explicit parking and an exactly stationary body; the
/// host must hold it. Rejection preserves controller progress and returns no applicable state.
[[nodiscard]] NavigationReservedDrivenMovement
executeReservedDrivenMovement(MovementController& controller,
                              const INavigationMotionModel& model,
                              const NavigationDrivenSettings& dynamics,
                              const NavigationDrivenState& observed,
                              const NavigationReservationExecution& execution,
                              float deltaTime);
/// Same steps with computational origin only: no terrain/host-contact certificate.
/// Clear origin before validation/callbacks; publish only after existing admission.
/// Output borrowing, refusal/exception and work contracts match NavigationDrivenStepReceipt.
[[nodiscard]] NavigationDrivenMovement
driveMovement(MovementController& controller,
              const INavigationMotionModel& model,
              const NavigationDrivenSettings& settings,
              const NavigationDrivenState& observed,
              float deltaTime,
              std::optional<NavigationDrivenStepOrigin>& origin);
[[nodiscard]] NavigationReservedDrivenMovement
executeReservedDrivenMovement(MovementController& controller,
                              const INavigationMotionModel& model,
                              const NavigationDrivenSettings& dynamics,
                              const NavigationDrivenState& observed,
                              const NavigationReservationExecution& execution,
                              float deltaTime,
                              std::optional<NavigationDrivenStepOrigin>& origin);
} // namespace rgn

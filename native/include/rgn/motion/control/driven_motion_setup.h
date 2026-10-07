#pragma once

#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/motion_model_setup.h>

#include <functional>
#include <utility>

namespace rgn {
/// Value-owned configuration for the shared driven-motion implementation.
/// Action prediction retains the supplied callable; it must satisfy the stateless,
/// concurrent-preview contract of NavigationDrivenSettings. Parking is an explicit
/// host promise to hold the settled body, not an inferred lack of movement commands.
class DrivenSetup final {
public:
    DrivenSetup& actions(NavigationDrivenActionPredictor value) {
        value_.actions(std::move(value));
        return *this;
    }
    DrivenSetup& driver(NavigationMotionDriverSettings value) {
        value_.driver = value;
        return *this;
    }
    DrivenSetup& driver(const std::function<void(MotionDriverSetup&)>& configure) {
        MotionDriverSetup setup;
        if (configure)
            configure(setup);
        return driver(setup.settings());
    }
    DrivenSetup& environment(NavigationMotionEnvironment value) {
        value_.environment = value;
        return *this;
    }
    DrivenSetup& parkingEnabled(bool value) {
        value_.parkingEnabled = value;
        return *this;
    }
    DrivenSetup& parking() {
        return parkingEnabled(true);
    }
    DrivenSetup& parkingSpeed(float value) {
        value_.parkingSpeed = value;
        return *this;
    }
    DrivenSetup& parkingAngularSpeed(float value) {
        value_.parkingAngularSpeed = value;
        return *this;
    }
    [[nodiscard]] NavigationDrivenSettings settings() const {
        return value_;
    }

private:
    NavigationDrivenSettings value_;
};
/// Applies a synchronous optional setup callback and returns its owned settings value.
/// The callback is not retained; settings retain only the configured prediction callable.
[[nodiscard]] inline NavigationDrivenSettings
drivenSettings(const std::function<void(DrivenSetup&)>& configure) {
    DrivenSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
/// Configures and delegates one step to the shared driveMovement contract.
/// Model/terrain refusal preserves controller progress; the caller checks neighbours
/// and reservations before applying the returned physical state.
[[nodiscard]] inline NavigationDrivenMovement
driveMovement(MovementController& controller,
              const INavigationMotionModel& model,
              const NavigationDrivenState& observed,
              float dt,
              const std::function<void(DrivenSetup&)>& configure) {
    return driveMovement(controller, model, drivenSettings(configure), observed, dt);
}
/// Configures and delegates an isolated forecast to the shared schedule builder.
/// The builder publishes no partial schedule on failure and requires explicit parking
/// for a stationary terminal hold; this wrapper does not move the live body.
[[nodiscard]] inline NavigationDrivenSchedule
buildDrivenSchedule(const MovementController& controller,
                    const INavigationMotionModel& model,
                    const NavigationDrivenState& observed,
                    const NavigationMotionScheduleSettings& schedule,
                    const std::function<void(DrivenSetup&)>& configure) {
    return buildDrivenSchedule(controller, model, drivenSettings(configure), observed, schedule);
}
/// Configures and delegates a reserved physical step to the shared executor.
/// The owning execution contract controls reservation checks and atomic progress;
/// this wrapper neither retimes the schedule nor bypasses collision admission.
[[nodiscard]] inline NavigationReservedDrivenMovement
executeReservedDrivenMovement(MovementController& controller,
                              const INavigationMotionModel& model,
                              const NavigationDrivenState& observed,
                              const NavigationReservationExecution& execution,
                              float dt,
                              const std::function<void(DrivenSetup&)>& configure) {
    return executeReservedDrivenMovement(
        controller, model, drivenSettings(configure), observed, execution, dt);
}
} // namespace rgn

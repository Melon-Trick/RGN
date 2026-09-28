#pragma once

#include <beyond_the_stars/motion/control/navigation_driven_motion.h>
#include <beyond_the_stars/motion/models/motion_model_setup.h>

#include <functional>
#include <utility>

namespace beyond_the_stars {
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
[[nodiscard]] inline NavigationDrivenSettings
drivenSettings(const std::function<void(DrivenSetup&)>& configure) {
    DrivenSetup setup;
    if (configure)
        configure(setup);
    return setup.settings();
}
[[nodiscard]] inline NavigationDrivenMovement
driveMovement(MovementController& controller,
              const INavigationMotionModel& model,
              const NavigationDrivenState& observed,
              float dt,
              const std::function<void(DrivenSetup&)>& configure) {
    return driveMovement(controller, model, drivenSettings(configure), observed, dt);
}
[[nodiscard]] inline NavigationDrivenSchedule
buildDrivenSchedule(const MovementController& controller,
                    const INavigationMotionModel& model,
                    const NavigationDrivenState& observed,
                    const NavigationMotionScheduleSettings& schedule,
                    const std::function<void(DrivenSetup&)>& configure) {
    return buildDrivenSchedule(controller, model, drivenSettings(configure), observed, schedule);
}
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
} // namespace beyond_the_stars

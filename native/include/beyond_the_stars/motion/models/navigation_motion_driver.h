#pragma once

#include <beyond_the_stars/motion/models/navigation_motion_model.h>

#include <cstddef>

namespace beyond_the_stars {
/// Bounded coordinate search fitting actuators to a desired velocity. The model is evaluated
/// without touching a live body. This is neither a contact solver nor a route certificate.
struct NavigationMotionDriverSettings {
    float horizon{configuration::defaults::motion::driver::horizon};
    int predictionSteps{configuration::defaults::motion::driver::predictionSteps};
    int sweeps{configuration::defaults::motion::driver::sweeps};
    double orientationWeight{configuration::defaults::motion::driver::orientationWeight};
    double angularVelocityWeight{configuration::defaults::motion::driver::angularVelocityWeight};

    [[nodiscard]] bool valid() const noexcept;
};
struct NavigationMotionDriverResult {
    NavigationMotionStep motion;
    NavigationMotionControl control;
    std::size_t modelSteps{};
};
/// Stateless actuator selection shared by prediction and live execution. Each step, including
/// probes, comes from the supplied thread-safe model. Returns no partial result on failure.
/// Calls are bounded by (2 + 7 * 9 * sweeps) * (predictionSteps + 1) + 1. The host must validate
/// the returned swept body and commit it only after its scene/reservation checks succeed.
[[nodiscard]] NavigationMotionDriverResult
driveMotionModel(const INavigationMotionModel& model,
                 const NavigationMotionDriverSettings& settings,
                 const NavigationMotionEnvironment& environment,
                 const NavigationMotionState& state,
                 NavigationMotionControl previous,
                 Vec3 desiredVelocity,
                 float deltaTime);
} // namespace beyond_the_stars

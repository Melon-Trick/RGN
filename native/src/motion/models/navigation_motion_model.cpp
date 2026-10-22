#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <stdexcept>
namespace rgn {
namespace {
bool unit(float value) {
    return std::isfinite(value) && value >= -1.0F && value <= 1.0F;
}
} // namespace
bool motion_detail::validMotionRequest(const NavigationMotionState& state,
                                       const NavigationMotionControl& control,
                                       const NavigationMotionEnvironment& environment,
                                       float deltaTime) noexcept {
    return state.valid() && control.valid() && environment.valid() && std::isfinite(deltaTime)
           && deltaTime > 0.0F;
}
void motion_detail::requireValidMotionStep(const NavigationMotionStep& step) {
    if (!step.valid())
        throw std::runtime_error("motion model produced invalid state");
}

bool NavigationMotionState::valid() const noexcept {
    return transform.valid() && linearVelocity.finite() && angularVelocity.finite()
           && std::isfinite(engineSpeedRadians);
}
bool NavigationMotionControl::valid() const noexcept {
    return unit(throttle) && unit(brake) && unit(steering) && unit(pitch) && unit(yaw) && unit(roll)
           && unit(lift);
}
bool NavigationMotionEnvironment::valid() const noexcept {
    return gravity.finite() && surfaceNormal.finite() && surfaceNormal.lengthSquared() > 0.5F
           && std::isfinite(surfaceFriction) && surfaceFriction >= 0.0F
           && std::isfinite(fluidDensity) && fluidDensity >= 0.0F;
}
bool NavigationMotionStep::valid() const noexcept {
    return state.valid() && linearAcceleration.finite() && angularAcceleration.finite()
           && std::isfinite(tractionUsage) && tractionUsage >= 0.0F && std::isfinite(rolloverRisk)
           && rolloverRisk >= 0.0F;
}
} // namespace rgn

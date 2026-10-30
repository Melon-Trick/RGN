#include <rgn/motion/models/built_in/kernel.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>
namespace rgn {
namespace {
using motion_detail::built_in::clamp01;
using motion_detail::built_in::finite;
using motion_detail::built_in::integrate;
} // namespace
bool SixDofMotionSettings::valid() const noexcept {
    return finite(mass,
                  maximumThrust,
                  maximumLift,
                  wingArea,
                  liftCoefficient,
                  dragCoefficient,
                  stallSpeed,
                  gravityScale)
           && mass > 0.0F && inertia.finite() && inertia.x > 0.0F && inertia.y > 0.0F
           && inertia.z > 0.0F && maximumThrust >= 0.0F && maximumLift >= 0.0F && wingArea >= 0.0F
           && liftCoefficient >= 0.0F && dragCoefficient >= 0.0F && maximumControlTorque.finite()
           && stallSpeed >= 0.0F && std::isfinite(gravityScale);
}
SixDofMotionModel::SixDofMotionModel(SixDofMotionSettings settings)
    : settings_(settings), settingsValid_(settings_.valid()) {}
std::string_view SixDofMotionModel::name() const noexcept {
    return "six-dof";
}
bool SixDofMotionModel::valid() const noexcept {
    return settingsValid_;
}
NavigationMotionStep SixDofMotionModel::step(const NavigationMotionState& input,
                                             const NavigationMotionControl& control,
                                             const NavigationMotionEnvironment& environment,
                                             float deltaTime) const {
    if (!valid() || !motion_detail::validMotionRequest(input, control, environment, deltaTime))
        throw std::invalid_argument("invalid motion model request");
    const Vec3 forward = input.transform.forward.normalized();
    const Vec3 up = input.transform.up.normalized();
    const Vec3 right = input.transform.right();
    const float airSpeed = input.linearVelocity.length();
    const float dynamicPressure = 0.5F * environment.fluidDensity * airSpeed * airSpeed;
    const float stallFactor = settings_.stallSpeed > 0.0F
                                  ? std::clamp(airSpeed / settings_.stallSpeed, 0.0F, 1.0F)
                                  : 1.0F;
    const Vec3 thrust = forward * (clamp01(control.throttle) * settings_.maximumThrust);
    const Vec3 airDirection = airSpeed > 1.0e-6F ? input.linearVelocity / airSpeed : forward;
    Vec3 liftDirection = up - airDirection * dot(up, airDirection);
    if (liftDirection.lengthSquared() > 1.0e-8F)
        liftDirection = liftDirection.normalized();
    else
        liftDirection = {};
    const Vec3 lift =
        liftDirection
            * (dynamicPressure * settings_.wingArea * settings_.liftCoefficient * stallFactor)
        + up * (control.lift * settings_.maximumLift);
    const Vec3 drag = airSpeed > 1.0e-6F
                          ? -input.linearVelocity.normalized()
                                * (dynamicPressure * settings_.wingArea * settings_.dragCoefficient)
                          : Vec3{};
    const Vec3 acceleration =
        (thrust + lift + drag) / settings_.mass + environment.gravity * settings_.gravityScale;
    const Vec3 torque = right * (control.pitch * settings_.maximumControlTorque.x)
                        + up * (control.yaw * settings_.maximumControlTorque.y)
                        + forward * (control.roll * settings_.maximumControlTorque.z);
    const Vec3 angularAcceleration{torque.x / settings_.inertia.x,
                                   torque.y / settings_.inertia.y,
                                   torque.z / settings_.inertia.z};
    NavigationMotionStep result;
    result.state = integrate(input, acceleration, angularAcceleration, deltaTime);
    result.linearAcceleration = acceleration;
    result.angularAcceleration = angularAcceleration;
    result.stalled = airSpeed < settings_.stallSpeed;
    motion_detail::requireValidMotionStep(result);
    return result;
}
} // namespace rgn

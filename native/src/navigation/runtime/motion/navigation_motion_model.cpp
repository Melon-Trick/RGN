#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/runtime/motion/navigation_motion_model.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string_view>
#include <utility>

namespace beyond_the_stars {
namespace {
bool unit(float value) {
    return std::isfinite(value) && value >= -1.0F && value <= 1.0F;
}
float clamp01(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}
NavigationMotionState integrate(NavigationMotionState state,
                                Vec3 acceleration,
                                Vec3 angularAcceleration,
                                float deltaTime) {
    state.linearVelocity += acceleration * deltaTime;
    state.angularVelocity += angularAcceleration * deltaTime;
    state.transform =
        state.transform.integrated(state.linearVelocity, state.angularVelocity, deltaTime);
    return state;
}
} // namespace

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

bool GroundVehicleMotionSettings::valid() const noexcept {
    return mass > 0.0F && wheelBase > 0.0F && trackWidth > 0.0F && centerOfMassHeight > 0.0F
           && wheelRadius > 0.0F && maximumEngineForce > 0.0F && maximumBrakeForce > 0.0F
           && aerodynamicDrag >= 0.0F && rollingResistance >= 0.0F && maximumSteeringRadians > 0.0F
           && finalDriveRatio > 0.0F && idleEngineSpeed > 0.0F
           && redlineEngineSpeed > idleEngineSpeed && !gearRatios.empty()
           && std::ranges::all_of(gearRatios,
                                  [](float ratio) { return std::isfinite(ratio) && ratio > 0.0F; });
}
GroundVehicleMotionModel::GroundVehicleMotionModel(GroundVehicleMotionSettings settings)
    : settings_(std::move(settings)) {}
std::string_view GroundVehicleMotionModel::name() const noexcept {
    return "ground-vehicle";
}
bool GroundVehicleMotionModel::valid() const noexcept {
    return settings_.valid();
}
NavigationMotionStep GroundVehicleMotionModel::step(const NavigationMotionState& input,
                                                    const NavigationMotionControl& control,
                                                    const NavigationMotionEnvironment& environment,
                                                    float deltaTime) const {
    if (!valid() || !input.valid() || !control.valid() || !environment.valid()
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return {};
    NavigationMotionState state = input;
    const Vec3 forward = state.transform.forward.normalized();
    const Vec3 up = environment.surfaceNormal.normalized();
    const float longitudinalSpeed = dot(state.linearVelocity, forward);
    const float normalForce = settings_.mass * std::abs(dot(environment.gravity, up));
    const float tractionLimit = normalForce * environment.surfaceFriction;
    const float requestedDrive = clamp01(control.throttle) * settings_.maximumEngineForce;
    const float requestedBrake = clamp01(control.brake) * settings_.maximumBrakeForce;
    float longitudinalForce = requestedDrive - std::copysign(requestedBrake, longitudinalSpeed);
    longitudinalForce -=
        settings_.aerodynamicDrag * longitudinalSpeed * std::abs(longitudinalSpeed);
    if (std::abs(longitudinalSpeed) > 0.01F)
        longitudinalForce -= std::copysign(settings_.rollingResistance, longitudinalSpeed);
    const float appliedForce = std::clamp(longitudinalForce, -tractionLimit, tractionLimit);
    const float steeringAngle = control.steering * settings_.maximumSteeringRadians;
    const float yawRate = std::abs(steeringAngle) > 1.0e-6F
                              ? longitudinalSpeed * std::tan(steeringAngle) / settings_.wheelBase
                              : 0.0F;
    const Vec3 lateralAcceleration = cross(up, forward) * (longitudinalSpeed * yawRate);
    const Vec3 acceleration = forward * (appliedForce / settings_.mass) + lateralAcceleration;
    const Vec3 targetAngular = up * yawRate;
    const Vec3 angularAcceleration = (targetAngular - state.angularVelocity) / deltaTime;
    state.gear = std::clamp(
        state.gear <= 0 ? 1 : state.gear, 1, static_cast<int>(settings_.gearRatios.size()));
    state.engineSpeedRadians =
        std::clamp(std::abs(longitudinalSpeed) / settings_.wheelRadius
                       * settings_.gearRatios[static_cast<std::size_t>(state.gear - 1)]
                       * settings_.finalDriveRatio,
                   settings_.idleEngineSpeed,
                   settings_.redlineEngineSpeed);
    state = integrate(state, acceleration, angularAcceleration, deltaTime);
    NavigationMotionStep result;
    result.state = state;
    result.linearAcceleration = acceleration;
    result.angularAcceleration = angularAcceleration;
    result.tractionUsage =
        tractionLimit > 0.0F ? std::abs(longitudinalForce) / tractionLimit : 0.0F;
    const float gravityMagnitude = environment.gravity.length();
    result.rolloverRisk = gravityMagnitude > 1.0e-5F
                              ? lateralAcceleration.length() * settings_.centerOfMassHeight
                                    / (gravityMagnitude * settings_.trackWidth * 0.5F)
                              : 0.0F;
    return result;
}

bool SixDofMotionSettings::valid() const noexcept {
    return mass > 0.0F && inertia.finite() && inertia.x > 0.0F && inertia.y > 0.0F
           && inertia.z > 0.0F && maximumThrust >= 0.0F && maximumLift >= 0.0F && wingArea >= 0.0F
           && liftCoefficient >= 0.0F && dragCoefficient >= 0.0F && maximumControlTorque.finite()
           && stallSpeed >= 0.0F && std::isfinite(gravityScale);
}
SixDofMotionModel::SixDofMotionModel(SixDofMotionSettings settings) : settings_(settings) {}
std::string_view SixDofMotionModel::name() const noexcept {
    return "six-dof";
}
bool SixDofMotionModel::valid() const noexcept {
    return settings_.valid();
}
NavigationMotionStep SixDofMotionModel::step(const NavigationMotionState& input,
                                             const NavigationMotionControl& control,
                                             const NavigationMotionEnvironment& environment,
                                             float deltaTime) const {
    if (!valid() || !input.valid() || !control.valid() || !environment.valid()
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F)
        return {};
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
    return result;
}

} // namespace beyond_the_stars

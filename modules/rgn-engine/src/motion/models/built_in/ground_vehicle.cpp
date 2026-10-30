#include <rgn/motion/models/built_in/kernel.h>
#include <rgn/motion/models/motion_model_validation.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <utility>
namespace rgn {
namespace {
using motion_detail::built_in::clamp01;
using motion_detail::built_in::finite;
using motion_detail::built_in::integrate;
} // namespace
bool GroundVehicleMotionSettings::valid() const noexcept {
    return finite(mass,
                  wheelBase,
                  trackWidth,
                  centerOfMassHeight,
                  wheelRadius,
                  maximumEngineForce,
                  maximumBrakeForce,
                  aerodynamicDrag,
                  rollingResistance,
                  maximumSteeringRadians,
                  finalDriveRatio,
                  idleEngineSpeed,
                  redlineEngineSpeed)
           && mass > 0.0F && wheelBase > 0.0F && trackWidth > 0.0F && centerOfMassHeight > 0.0F
           && wheelRadius > 0.0F && maximumEngineForce > 0.0F && maximumBrakeForce > 0.0F
           && aerodynamicDrag >= 0.0F && rollingResistance >= 0.0F && maximumSteeringRadians > 0.0F
           && finalDriveRatio > 0.0F && idleEngineSpeed > 0.0F
           && redlineEngineSpeed > idleEngineSpeed && !gearRatios.empty()
           && std::ranges::all_of(gearRatios,
                                  [](float ratio) { return std::isfinite(ratio) && ratio > 0.0F; });
}
GroundVehicleMotionModel::GroundVehicleMotionModel(GroundVehicleMotionSettings settings)
    : settings_(std::move(settings)), settingsValid_(settings_.valid()) {}
GroundVehicleMotionModel&
GroundVehicleMotionModel::operator=(const GroundVehicleMotionModel& other) {
    if (this != &other) {
        auto settings = other.settings_;
        settings_ = std::move(settings);
        settingsValid_ = other.settingsValid_;
    }
    return *this;
}
GroundVehicleMotionModel::GroundVehicleMotionModel(GroundVehicleMotionModel&& other) noexcept
    : settings_(std::move(other.settings_)),
      settingsValid_(std::exchange(other.settingsValid_, false)) {}
GroundVehicleMotionModel&
GroundVehicleMotionModel::operator=(GroundVehicleMotionModel&& other) noexcept {
    if (this != &other) {
        settings_ = std::move(other.settings_);
        settingsValid_ = std::exchange(other.settingsValid_, false);
    }
    return *this;
}
std::string_view GroundVehicleMotionModel::name() const noexcept {
    return "ground-vehicle";
}
bool GroundVehicleMotionModel::valid() const noexcept {
    return settingsValid_;
}
NavigationMotionStep GroundVehicleMotionModel::step(const NavigationMotionState& input,
                                                    const NavigationMotionControl& control,
                                                    const NavigationMotionEnvironment& environment,
                                                    float deltaTime) const {
    if (!valid() || !motion_detail::validMotionRequest(input, control, environment, deltaTime))
        throw std::invalid_argument("invalid motion model request");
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
    float appliedForce = std::clamp(longitudinalForce, -tractionLimit, tractionLimit);
    // Brakes and passive resistance may remove momentum, never create reverse thrust.
    const float nextLongitudinal = longitudinalSpeed + appliedForce / settings_.mass * deltaTime;
    if ((longitudinalSpeed >= 0 && nextLongitudinal < 0)
        || (longitudinalSpeed < 0 && nextLongitudinal > 0 && requestedDrive == 0))
        appliedForce = -longitudinalSpeed * settings_.mass / deltaTime;
    const float steeringAngle = control.steering * settings_.maximumSteeringRadians;
    const float yawRate = std::abs(steeringAngle) > 1.0e-6F
                              ? longitudinalSpeed * std::tan(steeringAngle) / settings_.wheelBase
                              : 0.0F;
    // Integrate the no-slip wheel velocity in the turned frame, then bound the whole
    // contact impulse by the friction circle. The convex velocity update dissipates
    // slip without the Euler centripetal energy gain or an unbounded state projection.
    const auto turnedForward = state.transform.integrated({}, up * yawRate, deltaTime).forward;
    const float drivenSpeed = longitudinalSpeed + appliedForce / settings_.mass * deltaTime;
    const auto targetVelocity = turnedForward * drivenSpeed + up * dot(state.linearVelocity, up);
    const auto requestedAcceleration = (targetVelocity - state.linearVelocity) / deltaTime;
    const float accelerationLimit = tractionLimit / settings_.mass;
    const float requestedMagnitude = requestedAcceleration.length();
    const auto acceleration = requestedMagnitude > accelerationLimit && requestedMagnitude > 0
                                  ? requestedAcceleration * (accelerationLimit / requestedMagnitude)
                                  : requestedAcceleration;
    const auto lateralAcceleration = acceleration - forward * dot(acceleration, forward);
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
    result.tractionUsage = tractionLimit > 0.0F ? requestedMagnitude / accelerationLimit : 0.0F;
    const float gravityMagnitude = environment.gravity.length();
    result.rolloverRisk = gravityMagnitude > 1.0e-5F
                              ? lateralAcceleration.length() * settings_.centerOfMassHeight
                                    / (gravityMagnitude * settings_.trackWidth * 0.5F)
                              : 0.0F;
    motion_detail::requireValidMotionStep(result);
    return result;
}
} // namespace rgn

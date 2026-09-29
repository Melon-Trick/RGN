#include <beyond_the_stars/motion/models/motion_model_validation.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace beyond_the_stars {
namespace {
template <typename... Values>
bool finite(Values... values) {
    return (std::isfinite(values) && ...);
}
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

} // namespace beyond_the_stars

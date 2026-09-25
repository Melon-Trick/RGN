#pragma once
#include <beyond_the_stars/motion/models/navigation_motion_driver.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>

#include <functional>
#include <memory>
#include <utility>
namespace beyond_the_stars {
/// Local configuration for the native GroundVehicle model.
class GroundVehicleMotionSetup final {
public:
    /// Sets mass in native world units.
    GroundVehicleMotionSetup& mass(float value) {
        value_.mass = value;
        return *this;
    }
    /// Sets wheelBase in native world units.
    GroundVehicleMotionSetup& wheelBase(float value) {
        value_.wheelBase = value;
        return *this;
    }
    /// Sets trackWidth in native world units.
    GroundVehicleMotionSetup& trackWidth(float value) {
        value_.trackWidth = value;
        return *this;
    }
    /// Sets centerOfMassHeight in native world units.
    GroundVehicleMotionSetup& centerOfMassHeight(float value) {
        value_.centerOfMassHeight = value;
        return *this;
    }
    /// Sets wheelRadius in native world units.
    GroundVehicleMotionSetup& wheelRadius(float value) {
        value_.wheelRadius = value;
        return *this;
    }
    /// Sets maximumEngineForce in native world units.
    GroundVehicleMotionSetup& maximumEngineForce(float value) {
        value_.maximumEngineForce = value;
        return *this;
    }
    /// Sets maximumBrakeForce in native world units.
    GroundVehicleMotionSetup& maximumBrakeForce(float value) {
        value_.maximumBrakeForce = value;
        return *this;
    }
    /// Sets aerodynamicDrag in native world units.
    GroundVehicleMotionSetup& aerodynamicDrag(float value) {
        value_.aerodynamicDrag = value;
        return *this;
    }
    /// Sets rollingResistance in native world units.
    GroundVehicleMotionSetup& rollingResistance(float value) {
        value_.rollingResistance = value;
        return *this;
    }
    /// Sets maximumSteeringRadians in native world units.
    GroundVehicleMotionSetup& maximumSteeringRadians(float value) {
        value_.maximumSteeringRadians = value;
        return *this;
    }
    /// Sets finalDriveRatio in native world units.
    GroundVehicleMotionSetup& finalDriveRatio(float value) {
        value_.finalDriveRatio = value;
        return *this;
    }
    /// Sets idleEngineSpeed in native world units.
    GroundVehicleMotionSetup& idleEngineSpeed(float value) {
        value_.idleEngineSpeed = value;
        return *this;
    }
    /// Sets redlineEngineSpeed in native world units.
    GroundVehicleMotionSetup& redlineEngineSpeed(float value) {
        value_.redlineEngineSpeed = value;
        return *this;
    }
    /// Sets gearRatios in native world units.
    GroundVehicleMotionSetup& gearRatios(std::vector<float> value) {
        value_.gearRatios = std::move(value);
        return *this;
    }
    /// Returns an owned settings snapshot.
    GroundVehicleMotionSettings settings() const {
        return value_;
    }

private:
    GroundVehicleMotionSettings value_;
};
/// Configures and constructs a model; invalid parameters yield a null owner.
inline std::shared_ptr<const GroundVehicleMotionModel>
makeGroundVehicleMotionModel(const std::function<void(GroundVehicleMotionSetup&)>& configure = {}) {
    GroundVehicleMotionSetup setup;
    if (configure)
        configure(setup);
    auto settings = setup.settings();
    if (!settings.valid())
        return {};
    return std::make_shared<GroundVehicleMotionModel>(std::move(settings));
}
/// Local configuration for the native SixDof model.
class SixDofMotionSetup final {
public:
    /// Sets mass in native world units.
    SixDofMotionSetup& mass(float value) {
        value_.mass = value;
        return *this;
    }
    /// Sets inertia in native world units.
    SixDofMotionSetup& inertia(Vec3 value) {
        value_.inertia = value;
        return *this;
    }
    /// Sets maximumThrust in native world units.
    SixDofMotionSetup& maximumThrust(float value) {
        value_.maximumThrust = value;
        return *this;
    }
    /// Sets maximumLift in native world units.
    SixDofMotionSetup& maximumLift(float value) {
        value_.maximumLift = value;
        return *this;
    }
    /// Sets wingArea in native world units.
    SixDofMotionSetup& wingArea(float value) {
        value_.wingArea = value;
        return *this;
    }
    /// Sets liftCoefficient in native world units.
    SixDofMotionSetup& liftCoefficient(float value) {
        value_.liftCoefficient = value;
        return *this;
    }
    /// Sets dragCoefficient in native world units.
    SixDofMotionSetup& dragCoefficient(float value) {
        value_.dragCoefficient = value;
        return *this;
    }
    /// Sets maximumControlTorque in native world units.
    SixDofMotionSetup& maximumControlTorque(Vec3 value) {
        value_.maximumControlTorque = value;
        return *this;
    }
    /// Sets stallSpeed in native world units.
    SixDofMotionSetup& stallSpeed(float value) {
        value_.stallSpeed = value;
        return *this;
    }
    /// Sets gravityScale in native world units.
    SixDofMotionSetup& gravityScale(float value) {
        value_.gravityScale = value;
        return *this;
    }
    /// Returns an owned settings snapshot.
    SixDofMotionSettings settings() const {
        return value_;
    }

private:
    SixDofMotionSettings value_;
};
/// Configures and constructs a model; invalid parameters yield a null owner.
inline std::shared_ptr<const SixDofMotionModel>
makeSixDofMotionModel(const std::function<void(SixDofMotionSetup&)>& configure = {}) {
    SixDofMotionSetup setup;
    if (configure)
        configure(setup);
    auto settings = setup.settings();
    if (!settings.valid())
        return {};
    return std::make_shared<SixDofMotionModel>(settings);
}
/// Callback-local actuator search configuration, shared by all native motion models.
class MotionDriverSetup final {
public:
    MotionDriverSetup& horizon(float value) {
        value_.horizon = value;
        return *this;
    }
    MotionDriverSetup& predictionSteps(int value) {
        value_.predictionSteps = value;
        return *this;
    }
    MotionDriverSetup& sweeps(int value) {
        value_.sweeps = value;
        return *this;
    }
    MotionDriverSetup& orientationWeight(double value) {
        value_.orientationWeight = value;
        return *this;
    }
    MotionDriverSetup& angularVelocityWeight(double value) {
        value_.angularVelocityWeight = value;
        return *this;
    }
    [[nodiscard]] NavigationMotionDriverSettings settings() const {
        return value_;
    }

private:
    NavigationMotionDriverSettings value_;
};
/// Configures a bounded actuator search without a build/link operation.
inline NavigationMotionDriverResult
driveMotionModel(const INavigationMotionModel& model,
                 const NavigationMotionState& state,
                 NavigationMotionControl previous,
                 Vec3 desiredVelocity,
                 float deltaTime,
                 const NavigationMotionEnvironment& environment = {},
                 const std::function<void(MotionDriverSetup&)>& configure = {}) {
    MotionDriverSetup setup;
    if (configure)
        configure(setup);
    return driveMotionModel(
        model, setup.settings(), environment, state, previous, desiredVelocity, deltaTime);
}
} // namespace beyond_the_stars

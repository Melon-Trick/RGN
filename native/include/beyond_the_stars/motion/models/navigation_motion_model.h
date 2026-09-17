#pragma once

#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>

#include <string_view>
#include <vector>

namespace beyond_the_stars {

struct NavigationMotionModelTag;
/// Extensible, string-derived identity of a registered motion model.
using NavigationMotionModelId = NavigationIdentifier<NavigationMotionModelTag>;

/// Complete kinematic state consumed and produced by a motion model.
struct NavigationMotionState {
    /// World transform at the beginning of the step.
    NavigationTransform transform{};
    /// World-space linear velocity in distance units per second.
    Vec3 linearVelocity{};
    /// Local angular velocity in radians per second.
    Vec3 angularVelocity{};
    /// Engine/crank angular speed in radians per second, when meaningful.
    float engineSpeedRadians{};
    /// Selected forward gear; zero represents neutral.
    int gear{};

    /// Validates finite state values and a valid transform.
    [[nodiscard]] bool valid() const noexcept;
};

/// Normalized actuator request passed to a motion model.
struct NavigationMotionControl {
    float throttle{};
    float brake{};
    float steering{};
    float pitch{};
    float yaw{};
    float roll{};
    float lift{};

    [[nodiscard]] bool valid() const noexcept;
};

/// External forces and medium properties used during one simulation step.
struct NavigationMotionEnvironment {
    Vec3 gravity{configuration::defaults::motion::environment::gravityX,
                 configuration::defaults::motion::environment::gravityY,
                 configuration::defaults::motion::environment::gravityZ};
    Vec3 surfaceNormal{0.0F, 0.0F, 1.0F};
    float surfaceFriction{configuration::defaults::motion::environment::surfaceFriction};
    float fluidDensity{configuration::defaults::motion::environment::fluidDensity};
    bool grounded{true};

    [[nodiscard]] bool valid() const noexcept;
};

/// Result of integrating one motion-model step.
struct NavigationMotionStep {
    NavigationMotionState state{};
    Vec3 linearAcceleration{};
    Vec3 angularAcceleration{};
    float tractionUsage{};
    float rolloverRisk{};
    bool stalled{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Stateless, thread-safe dynamics extension point for vehicles, aircraft and custom movers.
///
/// Applications can implement this interface and register the instance under any
/// NavigationMotionModelId; the navigation core does not encode gameplay movement kinds.
class INavigationMotionModel {
public:
    INavigationMotionModel() = default;
    INavigationMotionModel(const INavigationMotionModel&) = default;
    INavigationMotionModel& operator=(const INavigationMotionModel&) = default;
    INavigationMotionModel(INavigationMotionModel&&) = default;
    INavigationMotionModel& operator=(INavigationMotionModel&&) = default;
    virtual ~INavigationMotionModel() = default;
    /// Returns a diagnostic model name whose storage outlives this object.
    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    /// Integrates a valid request. Built-ins throw invalid_argument for invalid inputs and
    /// runtime_error on non-finite output; adapters reject failed callbacks explicitly.
    /// Custom implementations must return a valid complete step or throw, never fake success.
    [[nodiscard]] virtual NavigationMotionStep step(const NavigationMotionState& state,
                                                    const NavigationMotionControl& control,
                                                    const NavigationMotionEnvironment& environment,
                                                    float deltaTime) const = 0;
};

/// Physical parameters for the built-in wheeled ground-vehicle model.
struct GroundVehicleMotionSettings {
    float mass{configuration::defaults::motion::groundVehicle::mass};
    float wheelBase{configuration::defaults::motion::groundVehicle::wheelBase};
    float trackWidth{configuration::defaults::motion::groundVehicle::trackWidth};
    float centerOfMassHeight{configuration::defaults::motion::groundVehicle::centerOfMassHeight};
    float wheelRadius{configuration::defaults::motion::groundVehicle::wheelRadius};
    float maximumEngineForce{configuration::defaults::motion::groundVehicle::maximumEngineForce};
    float maximumBrakeForce{configuration::defaults::motion::groundVehicle::maximumBrakeForce};
    float aerodynamicDrag{configuration::defaults::motion::groundVehicle::aerodynamicDrag};
    float rollingResistance{configuration::defaults::motion::groundVehicle::rollingResistance};
    float maximumSteeringRadians{
        configuration::defaults::motion::groundVehicle::maximumSteeringRadians};
    float finalDriveRatio{configuration::defaults::motion::groundVehicle::finalDriveRatio};
    float idleEngineSpeed{configuration::defaults::motion::groundVehicle::idleEngineSpeed};
    float redlineEngineSpeed{configuration::defaults::motion::groundVehicle::redlineEngineSpeed};
    std::vector<float> gearRatios{configuration::defaults::motion::groundVehicle::gearRatio1,
                                  configuration::defaults::motion::groundVehicle::gearRatio2,
                                  configuration::defaults::motion::groundVehicle::gearRatio3,
                                  configuration::defaults::motion::groundVehicle::gearRatio4,
                                  configuration::defaults::motion::groundVehicle::gearRatio5,
                                  configuration::defaults::motion::groundVehicle::gearRatio6};

    [[nodiscard]] bool valid() const noexcept;
};

/// Deterministic bicycle/traction model suitable for wheeled path validation.
class GroundVehicleMotionModel final : public INavigationMotionModel {
public:
    /// Constructs a model from an owned settings copy.
    explicit GroundVehicleMotionModel(GroundVehicleMotionSettings settings = {});
    GroundVehicleMotionModel(const GroundVehicleMotionModel&) = default;
    GroundVehicleMotionModel(GroundVehicleMotionModel&&) noexcept;
    GroundVehicleMotionModel& operator=(const GroundVehicleMotionModel&);
    GroundVehicleMotionModel& operator=(GroundVehicleMotionModel&&) noexcept;
    ~GroundVehicleMotionModel() override = default;
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] NavigationMotionStep step(const NavigationMotionState&,
                                            const NavigationMotionControl&,
                                            const NavigationMotionEnvironment&,
                                            float deltaTime) const override;

private:
    GroundVehicleMotionSettings settings_;
    bool settingsValid_{};
};

/// Physical parameters for the built-in six-degree-of-freedom model.
struct SixDofMotionSettings {
    float mass{configuration::defaults::motion::sixDof::mass};
    Vec3 inertia{configuration::defaults::motion::sixDof::inertiaX,
                 configuration::defaults::motion::sixDof::inertiaY,
                 configuration::defaults::motion::sixDof::inertiaZ};
    float maximumThrust{configuration::defaults::motion::sixDof::maximumThrust};
    float maximumLift{configuration::defaults::motion::sixDof::maximumLift};
    float wingArea{configuration::defaults::motion::sixDof::wingArea};
    float liftCoefficient{configuration::defaults::motion::sixDof::liftCoefficient};
    float dragCoefficient{configuration::defaults::motion::sixDof::dragCoefficient};
    Vec3 maximumControlTorque{configuration::defaults::motion::sixDof::maximumControlTorqueX,
                              configuration::defaults::motion::sixDof::maximumControlTorqueY,
                              configuration::defaults::motion::sixDof::maximumControlTorqueZ};
    float stallSpeed{configuration::defaults::motion::sixDof::stallSpeed};
    float gravityScale{configuration::defaults::motion::sixDof::gravityScale};

    [[nodiscard]] bool valid() const noexcept;
};

/// Deterministic 6-DoF model for flying, swimming and space-like movers.
class SixDofMotionModel final : public INavigationMotionModel {
public:
    /// Constructs a model from an owned settings copy.
    explicit SixDofMotionModel(SixDofMotionSettings settings = {});
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] NavigationMotionStep step(const NavigationMotionState&,
                                            const NavigationMotionControl&,
                                            const NavigationMotionEnvironment&,
                                            float deltaTime) const override;

private:
    SixDofMotionSettings settings_;
    bool settingsValid_{};
};

} // namespace beyond_the_stars

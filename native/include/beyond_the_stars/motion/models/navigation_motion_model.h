#pragma once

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
    Vec3 gravity{0.0F, 0.0F, -9.80665F};
    Vec3 surfaceNormal{0.0F, 0.0F, 1.0F};
    float surfaceFriction{1.0F};
    float fluidDensity{1.225F};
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
    [[nodiscard]] virtual NavigationMotionStep step(const NavigationMotionState& state,
                                                    const NavigationMotionControl& control,
                                                    const NavigationMotionEnvironment& environment,
                                                    float deltaTime) const = 0;
};

/// Physical parameters for the built-in wheeled ground-vehicle model.
struct GroundVehicleMotionSettings {
    float mass{1'400.0F};
    float wheelBase{2.7F};
    float trackWidth{1.6F};
    float centerOfMassHeight{0.55F};
    float wheelRadius{0.32F};
    float maximumEngineForce{9'000.0F};
    float maximumBrakeForce{14'000.0F};
    float aerodynamicDrag{0.42F};
    float rollingResistance{180.0F};
    float maximumSteeringRadians{0.6F};
    float finalDriveRatio{3.42F};
    float idleEngineSpeed{83.7758F};
    float redlineEngineSpeed{733.038F};
    std::vector<float> gearRatios{3.2F, 2.1F, 1.5F, 1.15F, 0.92F, 0.75F};

    [[nodiscard]] bool valid() const noexcept;
};

/// Deterministic bicycle/traction model suitable for wheeled path validation.
class GroundVehicleMotionModel final : public INavigationMotionModel {
public:
    /// Constructs a model from an owned settings copy.
    explicit GroundVehicleMotionModel(GroundVehicleMotionSettings settings = {});
    [[nodiscard]] std::string_view name() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] NavigationMotionStep step(const NavigationMotionState&,
                                            const NavigationMotionControl&,
                                            const NavigationMotionEnvironment&,
                                            float deltaTime) const override;

private:
    GroundVehicleMotionSettings settings_;
};

/// Physical parameters for the built-in six-degree-of-freedom model.
struct SixDofMotionSettings {
    float mass{1'000.0F};
    Vec3 inertia{2'000.0F, 3'000.0F, 4'000.0F};
    float maximumThrust{20'000.0F};
    float maximumLift{18'000.0F};
    float wingArea{16.0F};
    float liftCoefficient{0.8F};
    float dragCoefficient{0.04F};
    Vec3 maximumControlTorque{8'000.0F, 8'000.0F, 6'000.0F};
    float stallSpeed{18.0F};
    float gravityScale{1.0F};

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
};

} // namespace beyond_the_stars

#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <memory>
namespace beyond_the_stars {
struct AvoidanceMotionSettings {
    AvoidanceMotionAlgorithm algorithm{static_cast<AvoidanceMotionAlgorithm>(
        configuration::defaults::avoidance::motion::algorithm)};
    AvoidanceMotionSettings& strategy(AvoidanceMotionAlgorithm value) {
        algorithm = value;
        return *this;
    }
    std::size_t maximumIterations{configuration::defaults::avoidance::motion::maximumIterations};
    std::shared_ptr<const TrajectoryConstraint> terrain;
    float clearanceRadius{};
    Vec3 centerOffset{};
    AvoidanceMotionSettings& iterations(std::size_t value) {
        maximumIterations = value;
        return *this;
    }
    AvoidanceMotionSettings& support(std::shared_ptr<const TrajectoryConstraint> value,
                                     float radius) {
        terrain = std::move(value);
        clearanceRadius = radius;
        return *this;
    }
    AvoidanceMotionSettings& offset(Vec3 value) {
        centerOffset = value;
        return *this;
    }
};
enum class AvoidanceStepStatus {
    success,
    invalidInput,
    unsupportedCapability,
    budgetExhausted,
    terrainRejected,
    collisionRejected
};
struct AvoidanceStepResult {
    AvoidanceStepStatus status{AvoidanceStepStatus::success};
    std::uint64_t agent{};
    std::size_t iterations{};
};
} // namespace beyond_the_stars

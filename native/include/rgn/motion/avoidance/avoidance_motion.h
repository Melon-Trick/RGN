#pragma once
#include <rgn/motion/avoidance/avoidance_motion_algorithm.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <memory>
namespace rgn {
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
} // namespace rgn

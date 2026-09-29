#pragma once
#include <beyond_the_stars/motion/avoidance/intents/motion_intent_runtime.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/reciprocal/reciprocal_avoidance.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>

#include <array>
#include <limits>
#include <unordered_map>
#include <vector>
namespace beyond_the_stars {
namespace avoidance_detail {
inline Vector3 convert(Vec3 value) {
    return {value.x, value.y, value.z};
}
inline Vec3 convert(const Vector3& value) {
    return {value.x(), value.y(), value.z()};
}
} // namespace avoidance_detail
using avoidance_detail::convert;
struct LocalAvoidanceSystem::Implementation {
    explicit Implementation(const AvoidanceSettings& settings)
        : simulator(settings.timeStep,
                    settings.neighbourDistance,
                    settings.maximumNeighbours,
                    settings.timeHorizon,
                    settings.defaultRadius,
                    settings.defaultMaximumSpeed),
          timeStep(settings.timeStep) {}

    [[nodiscard]] std::optional<std::size_t> index(AgentId id) const {
        const auto iterator = indexById.find(id);
        return iterator == indexById.end() ? std::nullopt
                                           : std::optional<std::size_t>{iterator->second};
    }

    [[nodiscard]] AgentId registerIndex(std::size_t index) {
        if (nextId == std::numeric_limits<AgentId>::max())
            return 0;
        const AgentId id = nextId++;
        indexById.emplace(id, index);
        idByIndex.push_back(id);
        return id;
    }

    avoidance_detail::MotionIntentAdmission intents;
    struct Binding {
        MovementState observed;
        avoidance_detail::ReciprocalMotion limits;
        AvoidanceMotionSettings settings;
        TrajectoryConstraintStamp stamp;
        std::array<float, 7> profile{};
    };
    std::unordered_map<AgentId, Binding> motion;
    AvoidanceStepResult last;
    bool prepare() {
        return certifyPrepared(simulator.prepareStep());
    }
    bool certifyPrepared(bool prepared) {
        if (!prepared) {
            last = {simulator.collisionRejected() ? AvoidanceStepStatus::collisionRejected
                                                  : AvoidanceStepStatus::budgetExhausted,
                    idByIndex[simulator.failedAgent()],
                    simulator.projectionIterations()};
            return false;
        }
        for (const auto& [id, binding] : motion) {
            const auto& support = binding.settings.terrain;
            const auto i = *index(id);
            const auto next = integrateKinematicPosition(
                binding.observed.position, convert(simulator.proposedVelocity(i)), timeStep);
            if (support
                && (support->stamp() != binding.stamp
                    || !support->permitsSegment(
                        binding.observed.position, next, binding.settings.clearanceRadius))) {
                last = {AvoidanceStepStatus::terrainRejected, id};
                return false;
            }
        }
        last = {AvoidanceStepStatus::success, 0, simulator.projectionIterations()};
        return true;
    }
    void commit() {
        simulator.commitStep();
        for (auto& [id, binding] : motion) {
            const auto i = *index(id);
            const auto velocity = convert(simulator.getAgentVelocity(i));
            const auto anchor =
                integrateKinematicPosition(binding.observed.position, velocity, timeStep);
            const auto acceleration = (velocity - binding.observed.velocity) / timeStep;
            binding.observed.position = anchor;
            binding.observed.velocity = velocity;
            binding.observed.acceleration = acceleration;
            binding.limits.acceleration = convert(acceleration);
            binding.limits.observedAnchor = convert(anchor);
            simulator.setAgentMotion(i, binding.limits);
            simulator.setAgentPosition(i, convert(anchor + binding.settings.centerOffset));
        }
    }
    avoidance_detail::ReciprocalSimulator simulator;
    float timeStep{};
    AgentId nextId{1};
    std::unordered_map<AgentId, std::size_t> indexById;
    std::vector<AgentId> idByIndex;
};

} // namespace beyond_the_stars

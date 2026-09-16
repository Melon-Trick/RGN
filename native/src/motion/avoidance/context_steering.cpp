#include <beyond_the_stars/motion/avoidance/context_steering.h>
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/steering/context_steering_model.h>
#include <beyond_the_stars/motion/avoidance/steering/steering_neighbourhood_builder.h>
#include <beyond_the_stars/motion/avoidance/steering/steering_recovery_integrator.h>
#include <beyond_the_stars/motion/avoidance/steering/steering_velocity_solver.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

#include "beyond_the_stars/motion/avoidance/avoidance_settings.h"

namespace beyond_the_stars {

bool ContextPairParameters::valid() const noexcept {
    return std::isfinite(avoidanceWeight) && avoidanceWeight >= 0.0F
           && std::isfinite(repulsionWeight) && repulsionWeight >= 0.0F
           && std::isfinite(cohesionWeight) && cohesionWeight >= 0.0F
           && std::isfinite(repulsionDistance) && repulsionDistance >= 0.0F
           && std::isfinite(cohesionDistance) && cohesionDistance >= repulsionDistance;
}

bool ContextSteeringSettings::valid() const noexcept {
    return std::isfinite(timeStep) && timeStep > 0.0F && std::isfinite(predictionTime)
           && predictionTime > 0.0F && std::isfinite(wallPadding) && wallPadding >= 0.0F
           && std::isfinite(pathWeight) && pathWeight > 0.0F
           && std::isfinite(velocityContinuityWeight) && velocityContinuityWeight >= 0.0F
           && std::isfinite(stuckSpeedThreshold) && stuckSpeedThreshold >= 0.0F
           && std::isfinite(stuckDuration) && stuckDuration > 0.0F
           && std::isfinite(recoveryDuration) && recoveryDuration > 0.0F && maximumNeighbours > 0
           && defaultPair.valid();
}

bool ContextSteeringAgentSettings::valid() const noexcept {
    return std::isfinite(radius) && radius >= 0.0F && (!shape || shape->valid())
           && collisionShape().valid() && std::isfinite(maximumSpeed) && maximumSpeed >= 0.0F
           && std::isfinite(maximumAcceleration) && maximumAcceleration > 0.0F
           && std::isfinite(priority) && priority > 0.0F;
}

struct ContextSteeringSystem::Implementation {
    explicit Implementation(ContextSteeringSettings selected) : settings(selected) {}

    [[nodiscard]] steering_detail::SteeringAgent* find(AgentId id) {
        const auto found = indices.find(id);
        return found == indices.end() ? nullptr : &agents[found->second];
    }

    ContextSteeringSettings settings;
    AgentId nextId{1};
    std::vector<steering_detail::SteeringAgent> agents;
    std::unordered_map<AgentId, std::size_t> indices;
    steering_detail::DirectedPairParameters pairParameters;
};

ContextSteeringSystem::ContextSteeringSystem(ContextSteeringSettings settings) {
    if (settings.valid())
        implementation_ = std::make_unique<Implementation>(settings);
}

ContextSteeringSystem::~ContextSteeringSystem() = default;
ContextSteeringSystem::ContextSteeringSystem(ContextSteeringSystem&&) noexcept = default;
ContextSteeringSystem& ContextSteeringSystem::operator=(ContextSteeringSystem&&) noexcept = default;

bool ContextSteeringSystem::valid() const noexcept {
    return implementation_ != nullptr;
}

std::optional<AgentId> ContextSteeringSystem::addAgent(Vec3 position,
                                                       ContextSteeringAgentSettings settings) {
    if (!valid() || !position.finite() || !settings.valid()
        || implementation_->nextId == std::numeric_limits<AgentId>::max()) {
        return std::nullopt;
    }
    const AgentId id = implementation_->nextId++;
    implementation_->indices.emplace(id, implementation_->agents.size());
    implementation_->agents.push_back({id, settings, {position}});
    return id;
}

std::optional<AgentId>
ContextSteeringSystem::addObstacle(Vec3 position, NavigationShape shape, Vec3 velocity) {
    if (!shape.valid() || !velocity.finite())
        return std::nullopt;
    ContextSteeringAgentSettings settings;
    settings.shape = shape;
    settings.radius = shape.boundingRadius();
    settings.maximumSpeed = velocity.length();
    settings.priority = 1'000'000.0F;
    settings.externallyControlled = true;
    const auto id = addAgent(position, settings);
    if (id)
        static_cast<void>(setVelocity(*id, velocity));
    return id;
}

bool ContextSteeringSystem::removeAgent(AgentId id) {
    if (!valid())
        return false;
    const auto found = implementation_->indices.find(id);
    if (found == implementation_->indices.end())
        return false;
    const std::size_t index = found->second;
    const std::size_t last = implementation_->agents.size() - 1;
    if (index != last) {
        implementation_->agents[index] = std::move(implementation_->agents[last]);
        implementation_->indices[implementation_->agents[index].id] = index;
    }
    implementation_->agents.pop_back();
    implementation_->indices.erase(found);
    std::erase_if(implementation_->pairParameters, [id](const auto& entry) {
        return entry.first.observer == id || entry.first.neighbour == id;
    });
    return true;
}

std::optional<Vec3> ContextSteeringSystem::position(AgentId id) const {
    const auto selected = state(id);
    return selected ? std::optional<Vec3>{selected->position} : std::nullopt;
}
std::optional<Vec3> ContextSteeringSystem::velocity(AgentId id) const {
    const auto selected = state(id);
    return selected ? std::optional<Vec3>{selected->velocity} : std::nullopt;
}

bool ContextSteeringSystem::setPosition(AgentId id, Vec3 position) {
    if (!valid() || !position.finite())
        return false;
    auto* agent = implementation_->find(id);
    if (!agent)
        return false;
    agent->state.position = position;
    return true;
}

bool ContextSteeringSystem::setPreferredVelocity(AgentId id, Vec3 velocity) {
    if (!valid() || !velocity.finite())
        return false;
    auto* agent = implementation_->find(id);
    if (!agent)
        return false;
    const float maximumSpeedSquared = agent->settings.maximumSpeed * agent->settings.maximumSpeed;
    if (velocity.lengthSquared() > maximumSpeedSquared) {
        velocity = velocity.normalized() * agent->settings.maximumSpeed;
    }
    agent->state.preferredVelocity = velocity;
    return true;
}

bool ContextSteeringSystem::setVelocity(AgentId id, Vec3 velocity) {
    if (!valid() || !velocity.finite())
        return false;
    auto* agent = implementation_->find(id);
    if (!agent)
        return false;
    agent->state.velocity = velocity;
    return true;
}

bool ContextSteeringSystem::setShape(AgentId id, NavigationShape shape) {
    if (!valid() || !shape.valid())
        return false;
    auto* agent = implementation_->find(id);
    if (!agent)
        return false;
    agent->settings.shape = shape;
    return true;
}

bool ContextSteeringSystem::setPairParameters(AgentId observer,
                                              AgentId neighbour,
                                              ContextPairParameters parameters) {
    if (!valid() || observer == neighbour || !parameters.valid() || !implementation_->find(observer)
        || !implementation_->find(neighbour)) {
        return false;
    }
    implementation_->pairParameters[{observer, neighbour}] = parameters;
    return true;
}

bool ContextSteeringSystem::clearPairParameters(AgentId observer, AgentId neighbour) {
    return valid() && implementation_->pairParameters.erase({observer, neighbour}) != 0;
}

std::optional<ContextSteeringAgentState> ContextSteeringSystem::state(AgentId id) const {
    if (!valid())
        return std::nullopt;
    const auto* agent = implementation_->find(id);
    return agent ? std::optional<ContextSteeringAgentState>{agent->state} : std::nullopt;
}

std::size_t ContextSteeringSystem::agentCount() const noexcept {
    return valid() ? implementation_->agents.size() : 0;
}

bool ContextSteeringSystem::step(const Volume& volume) {
    if (!valid())
        return false;
    const auto previous = implementation_->agents;
    const auto neighbourhoods = steering_detail::SteeringNeighbourhoodBuilder::build(
        previous, implementation_->pairParameters, implementation_->settings);
    const auto selection =
        steering_detail::SteeringVelocitySolver::solve(previous,
                                                       neighbourhoods,
                                                       implementation_->pairParameters,
                                                       implementation_->settings,
                                                       volume);
    steering_detail::SteeringRecoveryIntegrator::integrate(
        implementation_->agents, selection, implementation_->settings);
    return true;
}

} // namespace beyond_the_stars

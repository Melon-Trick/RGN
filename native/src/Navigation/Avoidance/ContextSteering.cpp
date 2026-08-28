#include <BeyondTheStars/Navigation/Avoidance/ContextSteering.h>

#include <BeyondTheStars/Navigation/Raycasting/NavigationRaycaster.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

struct DirectedPair {
    AgentId observer{};
    AgentId neighbour{};
    constexpr bool operator==(const DirectedPair&) const noexcept = default;
};

struct DirectedPairHash {
    std::size_t operator()(const DirectedPair& pair) const noexcept {
        const std::size_t first = std::hash<AgentId>{}(pair.observer);
        const std::size_t second = std::hash<AgentId>{}(pair.neighbour);
        return first ^ (second + 0x9e3779b97f4a7c15ULL + (first << 6U) +
                        (first >> 2U));
    }
};

const std::array<Vec3, 26>& sampleDirections() {
    static const std::array<Vec3, 26> value = [] {
        std::array<Vec3, 26> result{};
        std::size_t index{};
        for (int z = -1; z <= 1; ++z)
            for (int y = -1; y <= 1; ++y)
                for (int x = -1; x <= 1; ++x)
                    if (x != 0 || y != 0 || z != 0)
                        result[index++] = Vec3{static_cast<float>(x),
                                               static_cast<float>(y),
                                               static_cast<float>(z)}.normalized();
        return result;
    }();
    return value;
}

float square(float value) noexcept { return value * value; }

Vec3 deterministicEscape(Vec3 preferred, AgentId id) noexcept {
    Vec3 axis = (id & 1U) == 0 ? Vec3{0.0F, 0.0F, 1.0F}
                               : Vec3{0.0F, 1.0F, 0.0F};
    Vec3 result = cross(preferred.normalized(), axis).normalized();
    if (result.lengthSquared() < 0.5F)
        result = cross(preferred.normalized(), {1.0F, 0.0F, 0.0F}).normalized();
    return result;
}

} // namespace

bool ContextPairParameters::valid() const noexcept {
    return std::isfinite(avoidanceWeight) && avoidanceWeight >= 0.0F &&
           std::isfinite(repulsionWeight) && repulsionWeight >= 0.0F &&
           std::isfinite(cohesionWeight) && cohesionWeight >= 0.0F &&
           std::isfinite(repulsionDistance) && repulsionDistance >= 0.0F &&
           std::isfinite(cohesionDistance) &&
           cohesionDistance >= repulsionDistance;
}

bool ContextSteeringSettings::valid() const noexcept {
    return std::isfinite(timeStep) && timeStep > 0.0F &&
           std::isfinite(predictionTime) && predictionTime > 0.0F &&
           std::isfinite(wallPadding) && wallPadding >= 0.0F &&
           std::isfinite(pathWeight) && pathWeight > 0.0F &&
           std::isfinite(velocityContinuityWeight) &&
           velocityContinuityWeight >= 0.0F &&
           std::isfinite(stuckSpeedThreshold) && stuckSpeedThreshold >= 0.0F &&
           std::isfinite(stuckDuration) && stuckDuration > 0.0F &&
           std::isfinite(recoveryDuration) && recoveryDuration > 0.0F &&
           maximumNeighbours > 0 &&
           defaultPair.valid();
}

bool ContextSteeringAgentSettings::valid() const noexcept {
    return std::isfinite(radius) && radius >= 0.0F &&
           std::isfinite(maximumSpeed) && maximumSpeed >= 0.0F &&
           std::isfinite(maximumAcceleration) && maximumAcceleration > 0.0F &&
           std::isfinite(priority) && priority > 0.0F;
}

struct ContextSteeringSystem::Implementation {
    struct Agent {
        AgentId id{};
        ContextSteeringAgentSettings settings;
        ContextSteeringAgentState state;
        float recoveryRemaining{};
    };

    explicit Implementation(ContextSteeringSettings selected)
        : settings(selected) {}

    [[nodiscard]] Agent* find(AgentId id) {
        const auto found = indices.find(id);
        return found == indices.end() ? nullptr : &agents[found->second];
    }
    [[nodiscard]] const Agent* find(AgentId id) const {
        const auto found = indices.find(id);
        return found == indices.end() ? nullptr : &agents[found->second];
    }
    [[nodiscard]] const ContextPairParameters& pair(
        AgentId observer, AgentId neighbour) const {
        const auto found = pairParameters.find({observer, neighbour});
        return found == pairParameters.end() ? settings.defaultPair : found->second;
    }

    ContextSteeringSettings settings;
    AgentId nextId{1};
    std::vector<Agent> agents;
    std::unordered_map<AgentId, std::size_t> indices;
    std::unordered_map<DirectedPair, ContextPairParameters, DirectedPairHash>
        pairParameters;
};

ContextSteeringSystem::ContextSteeringSystem(ContextSteeringSettings settings) {
    if (settings.valid()) implementation_ = std::make_unique<Implementation>(settings);
}
ContextSteeringSystem::~ContextSteeringSystem() = default;
ContextSteeringSystem::ContextSteeringSystem(ContextSteeringSystem&&) noexcept = default;
ContextSteeringSystem& ContextSteeringSystem::operator=(ContextSteeringSystem&&) noexcept = default;
bool ContextSteeringSystem::valid() const noexcept { return implementation_ != nullptr; }

std::optional<AgentId> ContextSteeringSystem::addAgent(
    Vec3 position, ContextSteeringAgentSettings settings) {
    if (!valid() || !position.finite() || !settings.valid() ||
        implementation_->nextId == std::numeric_limits<AgentId>::max())
        return std::nullopt;
    const AgentId id = implementation_->nextId++;
    implementation_->indices.emplace(id, implementation_->agents.size());
    implementation_->agents.push_back({id, settings, {position}});
    return id;
}

bool ContextSteeringSystem::removeAgent(AgentId id) {
    if (!valid()) return false;
    const auto found = implementation_->indices.find(id);
    if (found == implementation_->indices.end()) return false;
    const std::size_t index = found->second;
    const std::size_t last = implementation_->agents.size() - 1;
    if (index != last) {
        implementation_->agents[index] = std::move(implementation_->agents[last]);
        implementation_->indices[implementation_->agents[index].id] = index;
    }
    implementation_->agents.pop_back();
    implementation_->indices.erase(found);
    std::erase_if(implementation_->pairParameters, [&](const auto& entry) {
        return entry.first.observer == id || entry.first.neighbour == id;
    });
    return true;
}

bool ContextSteeringSystem::setPosition(AgentId id, Vec3 position) {
    if (!valid() || !position.finite()) return false;
    auto* agent = implementation_->find(id);
    if (!agent) return false;
    agent->state.position = position;
    return true;
}

bool ContextSteeringSystem::setPreferredVelocity(AgentId id, Vec3 velocity) {
    if (!valid() || !velocity.finite()) return false;
    auto* agent = implementation_->find(id);
    if (!agent) return false;
    if (velocity.lengthSquared() > square(agent->settings.maximumSpeed))
        velocity = velocity.normalized() * agent->settings.maximumSpeed;
    agent->state.preferredVelocity = velocity;
    return true;
}

bool ContextSteeringSystem::setPairParameters(
    AgentId observer, AgentId neighbour, ContextPairParameters parameters) {
    if (!valid() || observer == neighbour || !parameters.valid() ||
        !implementation_->find(observer) || !implementation_->find(neighbour))
        return false;
    implementation_->pairParameters[{observer, neighbour}] = parameters;
    return true;
}

bool ContextSteeringSystem::clearPairParameters(
    AgentId observer, AgentId neighbour) {
    return valid() && implementation_->pairParameters.erase(
                          {observer, neighbour}) != 0;
}

std::optional<ContextSteeringAgentState> ContextSteeringSystem::state(
    AgentId id) const {
    if (!valid()) return std::nullopt;
    const auto* agent = implementation_->find(id);
    return agent ? std::optional<ContextSteeringAgentState>{agent->state}
                 : std::nullopt;
}

std::size_t ContextSteeringSystem::agentCount() const noexcept {
    return valid() ? implementation_->agents.size() : 0;
}

bool ContextSteeringSystem::step(const Volume& volume) {
    if (!valid()) return false;
    const auto previous = implementation_->agents;
    float neighbourhoodDistance = implementation_->settings.defaultPair.cohesionDistance;
    for (const auto& [pair, parameters] : implementation_->pairParameters) {
        static_cast<void>(pair);
        neighbourhoodDistance = std::max(
            neighbourhoodDistance, parameters.cohesionDistance);
    }
    for (const auto& agent : previous)
        neighbourhoodDistance = std::max(
            neighbourhoodDistance,
            agent.settings.maximumSpeed *
                    implementation_->settings.predictionTime * 2.0F +
                agent.settings.radius * 2.0F);
    const float cellSize = std::max(neighbourhoodDistance, 0.001F);
    const auto cell = [&](Vec3 position) {
        return Int3{static_cast<std::int32_t>(std::floor(position.x / cellSize)),
                    static_cast<std::int32_t>(std::floor(position.y / cellSize)),
                    static_cast<std::int32_t>(std::floor(position.z / cellSize))};
    };
    std::unordered_map<Int3, std::vector<std::size_t>, Int3Hash> spatialBuckets;
    spatialBuckets.reserve(previous.size());
    for (std::size_t index = 0; index < previous.size(); ++index)
        spatialBuckets[cell(previous[index].state.position)].push_back(index);
    std::vector<std::vector<std::size_t>> neighbours(previous.size());
    for (std::size_t index = 0; index < previous.size(); ++index) {
        const Int3 origin = cell(previous[index].state.position);
        for (std::int32_t z = -1; z <= 1; ++z)
            for (std::int32_t y = -1; y <= 1; ++y)
                for (std::int32_t x = -1; x <= 1; ++x) {
                    const auto found = spatialBuckets.find(origin + Int3{x, y, z});
                    if (found == spatialBuckets.end()) continue;
                    neighbours[index].insert(neighbours[index].end(),
                                             found->second.begin(), found->second.end());
                }
        auto& selectedNeighbours = neighbours[index];
        std::sort(selectedNeighbours.begin(), selectedNeighbours.end(),
                  [&](std::size_t lhs, std::size_t rhs) {
                      return distanceSquared(
                                 previous[index].state.position,
                                 previous[lhs].state.position) <
                             distanceSquared(
                                 previous[index].state.position,
                                 previous[rhs].state.position);
                  });
        if (selectedNeighbours.size() >
            implementation_->settings.maximumNeighbours + 1U)
            selectedNeighbours.resize(
                implementation_->settings.maximumNeighbours + 1U);
    }
    std::vector<Vec3> selected(previous.size());
    std::vector<bool> hasForwardCandidate(previous.size());
    for (std::size_t index = 0; index < previous.size(); ++index) {
        const auto& agent = previous[index];
        std::vector<Vec3> candidates;
        candidates.reserve(sampleDirections().size() + 6);
        candidates.push_back(agent.state.preferredVelocity);
        candidates.push_back(agent.state.velocity);
        candidates.push_back({});
        for (const Vec3 direction : sampleDirections())
            candidates.push_back(direction * agent.settings.maximumSpeed);
        if (agent.state.recovering || agent.recoveryRemaining > 0.0F) {
            const auto coordinate = volume.worldToVoxel(agent.state.position);
            if (coordinate) {
                const Vec3 gradient = volume.clearanceGradient(
                    *coordinate, agent.settings.radius +
                                     implementation_->settings.wallPadding + 2.0F);
                if (gradient.lengthSquared() > 0.5F)
                    candidates.push_back(gradient * agent.settings.maximumSpeed);
            }
            candidates.push_back(deterministicEscape(
                agent.state.preferredVelocity, agent.id) *
                agent.settings.maximumSpeed);
        }

        float bestScore = std::numeric_limits<float>::infinity();
        Vec3 best{};
        for (Vec3 candidate : candidates) {
            if (candidate.lengthSquared() > square(agent.settings.maximumSpeed))
                candidate = candidate.normalized() * agent.settings.maximumSpeed;
            const Vec3 target = agent.state.position +
                                candidate * implementation_->settings.timeStep;
            const auto targetVoxel = volume.worldToVoxel(target);
            if (!targetVoxel || !volume.traversable(
                    *targetVoxel, agent.settings.radius +
                                      implementation_->settings.wallPadding))
                continue;
            const RaycastHit wall = NavigationRaycaster::trace(
                volume, agent.state.position,
                agent.state.position + candidate *
                    implementation_->settings.predictionTime,
                agent.settings.radius + implementation_->settings.wallPadding,
                false);
            if (wall.blocked) continue;

            float score = implementation_->settings.pathWeight *
                agent.settings.priority *
                distanceSquared(candidate, agent.state.preferredVelocity);
            score += implementation_->settings.velocityContinuityWeight *
                     distanceSquared(candidate, agent.state.velocity);
            for (const std::size_t otherIndex : neighbours[index]) {
                if (index == otherIndex) continue;
                const auto& other = previous[otherIndex];
                const auto& pair = implementation_->pair(agent.id, other.id);
                if (pair.ignore) continue;
                const Vec3 relativePosition = other.state.position -
                                              agent.state.position;
                const Vec3 relativeVelocity = other.state.velocity - candidate;
                const float nextDistance =
                    (relativePosition + relativeVelocity *
                        implementation_->settings.timeStep).length();
                const float horizonDistance =
                    (relativePosition + relativeVelocity *
                        implementation_->settings.predictionTime).length();
                float time{};
                const float speedSquared = relativeVelocity.lengthSquared();
                if (speedSquared > 1.0e-8F)
                    time = std::clamp(
                        -dot(relativePosition, relativeVelocity) / speedSquared,
                        0.0F, implementation_->settings.predictionTime);
                const float predictedDistance =
                    (relativePosition + relativeVelocity * time).length();
                const float combinedRadius = agent.settings.radius +
                                             other.settings.radius;
                if (predictedDistance < combinedRadius)
                    score += pair.avoidanceWeight *
                             square(combinedRadius - predictedDistance + 1.0F) *
                             1'000.0F / agent.settings.priority;
                if (pair.repulsionDistance > 0.0F &&
                    nextDistance < pair.repulsionDistance)
                    score += pair.repulsionWeight *
                             square(pair.repulsionDistance - nextDistance);
                if (agent.settings.group != 0 &&
                    agent.settings.group == other.settings.group &&
                    horizonDistance > pair.cohesionDistance)
                    score += pair.cohesionWeight *
                             square(horizonDistance - pair.cohesionDistance);
            }
            if (score < bestScore) {
                bestScore = score;
                best = candidate;
            }
        }
        Vec3 velocityDelta = best - agent.state.velocity;
        const float maximumDelta =
            agent.settings.maximumAcceleration *
            implementation_->settings.timeStep;
        if (velocityDelta.lengthSquared() > maximumDelta * maximumDelta)
            velocityDelta = velocityDelta.normalized() * maximumDelta;
        selected[index] = agent.state.velocity + velocityDelta;
        const Vec3 preferredDirection =
            agent.state.preferredVelocity.normalized();
        hasForwardCandidate[index] =
            dot(best, preferredDirection) >
            implementation_->settings.stuckSpeedThreshold;
        const Vec3 nextPosition = agent.state.position + selected[index] *
            implementation_->settings.timeStep;
        const auto nextVoxel = volume.worldToVoxel(nextPosition);
        const RaycastHit appliedMotion = NavigationRaycaster::trace(
            volume, agent.state.position, nextPosition,
            agent.settings.radius + implementation_->settings.wallPadding,
            false);
        if (!nextVoxel || !volume.traversable(
                *nextVoxel, agent.settings.radius +
                                implementation_->settings.wallPadding) ||
            appliedMotion.blocked) {
            selected[index] = {};
            hasForwardCandidate[index] = false;
        }
    }

    for (std::size_t index = 0; index < implementation_->agents.size(); ++index) {
        auto& agent = implementation_->agents[index];
        const bool wantsMovement =
            agent.state.preferredVelocity.length() >
            implementation_->settings.stuckSpeedThreshold;
        if (wantsMovement && !hasForwardCandidate[index])
            agent.state.stuckTime += implementation_->settings.timeStep;
        else
            agent.state.stuckTime = 0.0F;
        if (agent.state.stuckTime >= implementation_->settings.stuckDuration) {
            agent.recoveryRemaining = implementation_->settings.recoveryDuration;
            agent.state.stuckTime = 0.0F;
        }
        if (agent.recoveryRemaining > 0.0F)
            agent.recoveryRemaining = std::max(
                0.0F, agent.recoveryRemaining - implementation_->settings.timeStep);
        agent.state.recovering = agent.recoveryRemaining > 0.0F;
        agent.state.velocity = selected[index];
        agent.state.position += selected[index] * implementation_->settings.timeStep;
    }
    return true;
}

} // namespace beyond_the_stars

#include <beyond_the_stars/navigation/avoidance/context_steering.h>
#include <beyond_the_stars/navigation/avoidance/local_avoidance.h>
#include <beyond_the_stars/navigation/avoidance/steering/context_steering_model.h>
#include <beyond_the_stars/navigation/avoidance/steering/steering_velocity_solver.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

namespace beyond_the_stars::steering_detail {
namespace {

const std::array<Vec3, 26>& sampleDirections() {
    static const std::array<Vec3, 26> directions = [] {
        std::array<Vec3, 26> result{};
        std::size_t index{};
        for (int z = -1; z <= 1; ++z) {
            for (int y = -1; y <= 1; ++y) {
                for (int x = -1; x <= 1; ++x) {
                    if (x != 0 || y != 0 || z != 0) {
                        result[index++] = Vec3{static_cast<float>(x),
                                               static_cast<float>(y),
                                               static_cast<float>(z)}
                                              .normalized();
                    }
                }
            }
        }
        return result;
    }();
    return directions;
}

float square(float value) noexcept {
    return value * value;
}

Vec3 deterministicEscape(Vec3 preferred, AgentId id) noexcept {
    const Vec3 axis = (id & 1U) == 0 ? Vec3{0.0F, 0.0F, 1.0F} : Vec3{0.0F, 1.0F, 0.0F};
    Vec3 result = cross(preferred.normalized(), axis).normalized();
    if (result.lengthSquared() < 0.5F) {
        result = cross(preferred.normalized(), {1.0F, 0.0F, 0.0F}).normalized();
    }
    return result;
}

std::vector<Vec3> candidatesFor(const SteeringAgent& agent,
                                const ContextSteeringSettings& settings,
                                const Volume& volume) {
    std::vector<Vec3> candidates;
    candidates.reserve(sampleDirections().size() + 6U);
    candidates.push_back(agent.state.preferredVelocity);
    candidates.push_back(agent.state.velocity);
    candidates.push_back({});
    for (const Vec3 direction : sampleDirections())
        candidates.push_back(direction * agent.settings.maximumSpeed);

    if (agent.state.recovering || agent.recoveryRemaining > 0.0F) {
        const auto coordinate = volume.worldToVoxel(agent.state.position);
        if (coordinate) {
            const Vec3 gradient = volume.clearanceGradient(
                *coordinate, agent.settings.wallClearance() + settings.wallPadding + 2.0F);
            if (gradient.lengthSquared() > 0.5F) {
                candidates.push_back(gradient * agent.settings.maximumSpeed);
            }
        }
        candidates.push_back(deterministicEscape(agent.state.preferredVelocity, agent.id)
                             * agent.settings.maximumSpeed);
    }
    return candidates;
}

bool traversableCandidate(const SteeringAgent& agent,
                          Vec3 candidate,
                          const ContextSteeringSettings& settings,
                          const Volume& volume) {
    const float clearance = agent.settings.wallClearance() + settings.wallPadding;
    const Vec3 target = agent.state.position + candidate * settings.timeStep;
    const auto targetVoxel = volume.worldToVoxel(target);
    if (!targetVoxel || !volume.traversable(*targetVoxel, clearance))
        return false;
    return !NavigationRaycaster::trace(volume,
                                       agent.state.position,
                                       agent.state.position + candidate * settings.predictionTime,
                                       clearance,
                                       false)
                .blocked;
}

float interactionScore(const SteeringAgent& agent,
                       Vec3 candidate,
                       std::size_t agentIndex,
                       std::span<const SteeringAgent> agents,
                       const std::vector<std::size_t>& neighbours,
                       const DirectedPairParameters& pairParameters,
                       const ContextSteeringSettings& settings) {
    float score = settings.pathWeight * agent.settings.priority
                  * distanceSquared(candidate, agent.state.preferredVelocity);
    score += settings.velocityContinuityWeight * distanceSquared(candidate, agent.state.velocity);

    for (const std::size_t otherIndex : neighbours) {
        if (agentIndex == otherIndex)
            continue;
        const SteeringAgent& other = agents[otherIndex];
        const ContextPairParameters& pair =
            parametersFor(pairParameters, settings, agent.id, other.id);
        if (pair.ignore)
            continue;

        const Vec3 relativePosition = other.state.position - agent.state.position;
        const Vec3 relativeVelocity = other.state.velocity - candidate;
        const float nextDistance =
            (relativePosition + relativeVelocity * settings.timeStep).length();
        const float horizonDistance =
            (relativePosition + relativeVelocity * settings.predictionTime).length();
        float closestTime{};
        const float relativeSpeedSquared = relativeVelocity.lengthSquared();
        if (relativeSpeedSquared > 1.0e-8F) {
            closestTime =
                std::clamp(-dot(relativePosition, relativeVelocity) / relativeSpeedSquared,
                           0.0F,
                           settings.predictionTime);
        }
        const float predictedDistance =
            (relativePosition + relativeVelocity * closestTime).length();
        const Vec3 separationDirection = relativePosition.normalized();
        const float combinedRadius =
            agent.settings.collisionShape().supportRadius(separationDirection)
            + other.settings.collisionShape().supportRadius(-separationDirection);
        if (predictedDistance < combinedRadius) {
            score += pair.avoidanceWeight * square(combinedRadius - predictedDistance + 1.0F)
                     * 1'000.0F / agent.settings.priority;
        }
        if (pair.repulsionDistance > 0.0F && nextDistance < pair.repulsionDistance) {
            score += pair.repulsionWeight * square(pair.repulsionDistance - nextDistance);
        }
        if (agent.settings.group != 0 && agent.settings.group == other.settings.group
            && horizonDistance > pair.cohesionDistance) {
            score += pair.cohesionWeight * square(horizonDistance - pair.cohesionDistance);
        }
    }
    return score;
}

Vec3 applyAccelerationLimit(const SteeringAgent& agent,
                            Vec3 selected,
                            const ContextSteeringSettings& settings) {
    Vec3 delta = selected - agent.state.velocity;
    const float maximumDelta = agent.settings.maximumAcceleration * settings.timeStep;
    if (delta.lengthSquared() > maximumDelta * maximumDelta)
        delta = delta.normalized() * maximumDelta;
    return agent.state.velocity + delta;
}

bool motionRemainsTraversable(const SteeringAgent& agent,
                              Vec3 selected,
                              const ContextSteeringSettings& settings,
                              const Volume& volume) {
    const Vec3 nextPosition = agent.state.position + selected * settings.timeStep;
    const auto nextVoxel = volume.worldToVoxel(nextPosition);
    const float clearance = agent.settings.wallClearance() + settings.wallPadding;
    if (!nextVoxel || !volume.traversable(*nextVoxel, clearance))
        return false;
    return !NavigationRaycaster::trace(volume, agent.state.position, nextPosition, clearance, false)
                .blocked;
}

} // namespace

SteeringSelection SteeringVelocitySolver::solve(std::span<const SteeringAgent> agents,
                                                const AgentNeighbourhoods& neighbourhoods,
                                                const DirectedPairParameters& pairParameters,
                                                const ContextSteeringSettings& settings,
                                                const Volume& volume) {
    SteeringSelection selection;
    selection.velocities.resize(agents.size());
    selection.hasForwardCandidate.resize(agents.size());

    for (std::size_t index = 0; index < agents.size(); ++index) {
        const SteeringAgent& agent = agents[index];
        float bestScore = std::numeric_limits<float>::infinity();
        Vec3 best{};
        for (Vec3 candidate : candidatesFor(agent, settings, volume)) {
            if (candidate.lengthSquared() > square(agent.settings.maximumSpeed)) {
                candidate = candidate.normalized() * agent.settings.maximumSpeed;
            }
            if (!traversableCandidate(agent, candidate, settings, volume))
                continue;
            const float score = interactionScore(
                agent, candidate, index, agents, neighbourhoods[index], pairParameters, settings);
            if (score < bestScore) {
                bestScore = score;
                best = candidate;
            }
        }

        Vec3 velocity = applyAccelerationLimit(agent, best, settings);
        const Vec3 preferredDirection = agent.state.preferredVelocity.normalized();
        bool hasForward = dot(best, preferredDirection) > settings.stuckSpeedThreshold;
        if (!motionRemainsTraversable(agent, velocity, settings, volume)) {
            velocity = {};
            hasForward = false;
        }
        selection.velocities[index] = velocity;
        selection.hasForwardCandidate[index] = static_cast<std::uint8_t>(hasForward);
    }
    return selection;
}

} // namespace beyond_the_stars::steering_detail

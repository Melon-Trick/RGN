#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/motion/avoidance/reciprocal/reciprocal_avoidance.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/raycasting/navigation_raycaster.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {
namespace {
avoidance_detail::Vector3 convert(Vec3 value) {
    return {value.x, value.y, value.z};
}
Vec3 convert(const avoidance_detail::Vector3& value) {
    return {value.x(), value.y(), value.z()};
}
} // namespace

bool AvoidanceSettings::valid() const noexcept {
    return std::isfinite(timeStep) && timeStep > 0.0F && std::isfinite(neighbourDistance)
           && neighbourDistance >= 0.0F && maximumNeighbours > 0 && std::isfinite(timeHorizon)
           && timeHorizon > 0.0F && std::isfinite(defaultRadius) && defaultRadius >= 0.0F
           && std::isfinite(defaultMaximumSpeed) && defaultMaximumSpeed >= 0.0F;
}

bool AvoidanceAgentSettings::valid() const noexcept {
    return std::isfinite(neighbourDistance) && neighbourDistance >= 0.0F && maximumNeighbours > 0
           && std::isfinite(timeHorizon) && timeHorizon > 0.0F && std::isfinite(radius)
           && radius >= 0.0F && (!shape || shape->valid()) && collisionShape().valid()
           && std::isfinite(maximumSpeed) && maximumSpeed >= 0.0F && velocity.finite()
           && velocityPlaneNormal.finite()
           && (velocityPlaneNormal == Vec3{}
               || (std::isfinite(velocityPlaneNormal.lengthSquared())
                   && velocityPlaneNormal.normalized(0).lengthSquared() > .5F));
}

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

    avoidance_detail::ReciprocalSimulator simulator;
    float timeStep{};
    AgentId nextId{1};
    std::unordered_map<AgentId, std::size_t> indexById;
    std::vector<AgentId> idByIndex;
};

LocalAvoidanceSystem::LocalAvoidanceSystem(const AvoidanceSettings& settings) {
    if (settings.valid())
        implementation_ = std::make_unique<Implementation>(settings);
}
LocalAvoidanceSystem::~LocalAvoidanceSystem() = default;
LocalAvoidanceSystem::LocalAvoidanceSystem(LocalAvoidanceSystem&&) noexcept = default;
LocalAvoidanceSystem& LocalAvoidanceSystem::operator=(LocalAvoidanceSystem&&) noexcept = default;
bool LocalAvoidanceSystem::valid() const noexcept {
    return implementation_ != nullptr;
}

std::optional<AgentId> LocalAvoidanceSystem::addAgent(Vec3 positionValue) {
    if (!valid() || !positionValue.finite())
        return std::nullopt;
    const auto index = implementation_->simulator.addAgent(convert(positionValue));
    if (index == avoidance_detail::invalidAgentIndex || index != implementation_->idByIndex.size())
        return std::nullopt;
    const AgentId id = implementation_->registerIndex(index);
    return id == 0 ? std::nullopt : std::optional<AgentId>{id};
}

std::optional<AgentId> LocalAvoidanceSystem::addAgent(Vec3 positionValue,
                                                      const AvoidanceAgentSettings& settings) {
    if (!valid() || !positionValue.finite() || !settings.valid())
        return std::nullopt;
    const auto index =
        implementation_->simulator.addAgent(convert(positionValue),
                                            settings.neighbourDistance,
                                            settings.maximumNeighbours,
                                            settings.timeHorizon,
                                            settings.collisionShape().boundingRadius(),
                                            settings.maximumSpeed,
                                            convert(settings.velocity));
    if (index == avoidance_detail::invalidAgentIndex || index != implementation_->idByIndex.size())
        return std::nullopt;
    implementation_->simulator.setAgentVelocityPlane(
        index, convert(settings.velocityPlaneNormal.normalized(0)));
    const NavigationShape shape = settings.collisionShape();
    implementation_->simulator.setAgentShape(index,
                                             static_cast<int>(shape.type),
                                             shape.radius,
                                             shape.halfHeight,
                                             convert(shape.halfExtents),
                                             convert(shape.forward),
                                             convert(shape.up));
    const AgentId id = implementation_->registerIndex(index);
    return id == 0 ? std::nullopt : std::optional<AgentId>{id};
}

bool LocalAvoidanceSystem::removeAgent(AgentId agent) {
    if (!valid())
        return false;
    const auto index = implementation_->index(agent);
    if (!index)
        return false;
    const std::size_t last = implementation_->idByIndex.size() - 1;
    const AgentId movedId = implementation_->idByIndex[last];
    implementation_->simulator.removeAgent(*index);
    if (*index != last) {
        implementation_->idByIndex[*index] = movedId;
        implementation_->indexById[movedId] = *index;
    }
    implementation_->idByIndex.pop_back();
    implementation_->indexById.erase(agent);
    return true;
}

std::size_t LocalAvoidanceSystem::agentCount() const noexcept {
    return valid() ? implementation_->idByIndex.size() : 0;
}

bool LocalAvoidanceSystem::setPreferredVelocity(AgentId agent, Vec3 velocity) {
    if (!valid() || !velocity.finite())
        return false;
    const auto index = implementation_->index(agent);
    if (!index)
        return false;
    implementation_->simulator.setAgentPrefVelocity(*index, convert(velocity));
    return true;
}

bool LocalAvoidanceSystem::setPosition(AgentId agent, Vec3 position) {
    if (!valid() || !position.finite())
        return false;
    const auto index = implementation_->index(agent);
    if (!index)
        return false;
    implementation_->simulator.setAgentPosition(*index, convert(position));
    return true;
}

bool LocalAvoidanceSystem::setShape(AgentId agent, NavigationShape shape) {
    if (!valid() || !shape.valid())
        return false;
    const auto index = implementation_->index(agent);
    if (!index)
        return false;
    implementation_->simulator.setAgentRadius(*index, shape.boundingRadius());
    implementation_->simulator.setAgentShape(*index,
                                             static_cast<int>(shape.type),
                                             shape.radius,
                                             shape.halfHeight,
                                             convert(shape.halfExtents),
                                             convert(shape.forward),
                                             convert(shape.up));
    return true;
}

std::optional<Vec3> LocalAvoidanceSystem::position(AgentId agent) const {
    if (!valid())
        return std::nullopt;
    const auto index = implementation_->index(agent);
    return index ? std::optional<Vec3>{convert(implementation_->simulator.getAgentPosition(*index))}
                 : std::nullopt;
}

std::optional<Vec3> LocalAvoidanceSystem::velocity(AgentId agent) const {
    if (!valid())
        return std::nullopt;
    const auto index = implementation_->index(agent);
    return index ? std::optional<Vec3>{convert(implementation_->simulator.getAgentVelocity(*index))}
                 : std::nullopt;
}

std::optional<Vec3> LocalAvoidanceSystem::preferredVelocity(AgentId agent) const {
    if (!valid())
        return std::nullopt;
    const auto index = implementation_->index(agent);
    return index ? std::optional<Vec3>{convert(
                       implementation_->simulator.getAgentPrefVelocity(*index))}
                 : std::nullopt;
}

bool LocalAvoidanceSystem::step() {
    if (!valid())
        return false;
    implementation_->simulator.doStep();
    return true;
}

bool LocalAvoidanceSystem::step(const Volume& navigationVolume, float boundaryPadding) {
    if (!valid() || !std::isfinite(boundaryPadding) || boundaryPadding < 0.0F)
        return false;
    std::vector<Vec3> previous;
    std::vector<Vec3> originalPreferredVelocities;
    previous.reserve(agentCount());
    originalPreferredVelocities.reserve(agentCount());
    for (std::size_t index = 0; index < agentCount(); ++index) {
        const Vec3 agentPosition = convert(implementation_->simulator.getAgentPosition(index));
        const Vec3 preferredVelocity =
            convert(implementation_->simulator.getAgentPrefVelocity(index));
        previous.push_back(agentPosition);
        originalPreferredVelocities.push_back(preferredVelocity);

        const float radius = implementation_->simulator.getAgentRadius(index);
        const float maximumSpeed = implementation_->simulator.getAgentMaxSpeed(index);
        const float desiredClearance =
            radius + boundaryPadding + maximumSpeed * implementation_->timeStep;
        const auto coordinate = navigationVolume.worldToVoxel(agentPosition);
        if (!coordinate || desiredClearance <= 0.0F)
            continue;
        const float clearance = navigationVolume.clearance(*coordinate, desiredClearance);
        if (clearance >= desiredClearance)
            continue;
        const Vec3 gradient = navigationVolume.clearanceGradient(*coordinate, desiredClearance);
        if (gradient.lengthSquared() < 0.5F)
            continue;

        Vec3 correctedPreference = preferredVelocity;
        const float inwardComponent = dot(correctedPreference, gradient);
        if (inwardComponent < 0.0F)
            correctedPreference -= gradient * inwardComponent;
        const float pressure =
            std::clamp((desiredClearance - clearance) / desiredClearance, 0.0F, 1.0F);
        correctedPreference += gradient * (maximumSpeed * pressure);
        if (correctedPreference.lengthSquared() > maximumSpeed * maximumSpeed)
            correctedPreference = correctedPreference.normalized() * maximumSpeed;
        implementation_->simulator.setAgentPrefVelocity(index, convert(correctedPreference));
    }
    implementation_->simulator.doStep();

    for (std::size_t index = 0; index < agentCount(); ++index)
        implementation_->simulator.setAgentPrefVelocity(
            index, convert(originalPreferredVelocities[index]));

    for (std::size_t index = 0; index < agentCount(); ++index) {
        const Vec3 candidate = convert(implementation_->simulator.getAgentPosition(index));
        const float radius = implementation_->simulator.getAgentRadius(index) + boundaryPadding;
        const auto targetVoxel = navigationVolume.worldToVoxel(candidate);
        const bool targetValid = targetVoxel && navigationVolume.traversable(*targetVoxel, radius);
        const RaycastHit hit =
            NavigationRaycaster::trace(navigationVolume, previous[index], candidate, radius, false);
        if (targetValid && !hit.blocked)
            continue;

        Vec3 corrected = previous[index];
        if (hit.blocked && hit.normal.lengthSquared() > 0.0F) {
            const Vec3 displacement = candidate - previous[index];
            const Vec3 slide = displacement - hit.normal * dot(displacement, hit.normal);
            const Vec3 slideTarget = previous[index] + slide;
            const auto slideVoxel = navigationVolume.worldToVoxel(slideTarget);
            const RaycastHit slideHit = NavigationRaycaster::trace(
                navigationVolume, previous[index], slideTarget, radius, false);
            if (slideVoxel && navigationVolume.traversable(*slideVoxel, radius)
                && !slideHit.blocked)
                corrected = slideTarget;
        }
        implementation_->simulator.setAgentPosition(index, convert(corrected));
        implementation_->simulator.setAgentVelocity(
            index, convert((corrected - previous[index]) / implementation_->timeStep));
    }
    return true;
}

} // namespace beyond_the_stars

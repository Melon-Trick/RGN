#include <beyond_the_stars/avoidance.hpp>

#include <RVO.h>

#include <cmath>
#include <utility>

namespace beyond_the_stars {
namespace {
RVO::Vector3 convert(Vec3 value) { return {value.x, value.y, value.z}; }
Vec3 convert(const RVO::Vector3& value) { return {value.x(), value.y(), value.z()}; }
bool valid(const AvoidanceAgentSettings& value) {
    return std::isfinite(value.neighbourDistance) && value.neighbourDistance >= 0.0F &&
           value.maximumNeighbours > 0 && std::isfinite(value.timeHorizon) && value.timeHorizon > 0.0F &&
           std::isfinite(value.radius) && value.radius >= 0.0F &&
           std::isfinite(value.maximumSpeed) && value.maximumSpeed >= 0.0F && value.velocity.finite();
}
} // namespace

struct AvoidanceSystem::Implementation {
    explicit Implementation(const AvoidanceSettings& settings)
        : simulator(settings.timeStep, settings.neighbourDistance, settings.maximumNeighbours,
                    settings.timeHorizon, settings.defaultRadius, settings.defaultMaximumSpeed) {}
    RVO::RVOSimulator simulator;
    bool valid{true};
};

AvoidanceSystem::AvoidanceSystem(const AvoidanceSettings& settings) {
    const bool settingsValid = std::isfinite(settings.timeStep) && settings.timeStep > 0.0F &&
        std::isfinite(settings.neighbourDistance) && settings.neighbourDistance >= 0.0F &&
        settings.maximumNeighbours > 0 && std::isfinite(settings.timeHorizon) && settings.timeHorizon > 0.0F &&
        std::isfinite(settings.defaultRadius) && settings.defaultRadius >= 0.0F &&
        std::isfinite(settings.defaultMaximumSpeed) && settings.defaultMaximumSpeed >= 0.0F;
    if (settingsValid) implementation_ = std::make_unique<Implementation>(settings);
}
AvoidanceSystem::~AvoidanceSystem() = default;
AvoidanceSystem::AvoidanceSystem(AvoidanceSystem&&) noexcept = default;
AvoidanceSystem& AvoidanceSystem::operator=(AvoidanceSystem&&) noexcept = default;
bool AvoidanceSystem::valid() const noexcept { return implementation_ != nullptr && implementation_->valid; }

std::optional<AgentId> AvoidanceSystem::addAgent(Vec3 positionValue) {
    if (!valid() || !positionValue.finite()) return std::nullopt;
    const auto id = implementation_->simulator.addAgent(convert(positionValue));
    return id == RVO::RVO3D_ERROR ? std::nullopt : std::optional<AgentId>{id};
}
std::optional<AgentId> AvoidanceSystem::addAgent(Vec3 positionValue, const AvoidanceAgentSettings& settings) {
    if (!valid() || !positionValue.finite() || !beyond_the_stars::valid(settings)) return std::nullopt;
    const auto id = implementation_->simulator.addAgent(convert(positionValue), settings.neighbourDistance,
        settings.maximumNeighbours, settings.timeHorizon, settings.radius, settings.maximumSpeed,
        convert(settings.velocity));
    return id == RVO::RVO3D_ERROR ? std::nullopt : std::optional<AgentId>{id};
}
std::size_t AvoidanceSystem::agentCount() const noexcept {
    return valid() ? implementation_->simulator.getNumAgents() : 0;
}
bool AvoidanceSystem::setPreferredVelocity(AgentId agent, Vec3 value) {
    if (!valid() || agent >= agentCount() || !value.finite()) return false;
    implementation_->simulator.setAgentPrefVelocity(agent, convert(value));
    return true;
}
bool AvoidanceSystem::setPosition(AgentId agent, Vec3 value) {
    if (!valid() || agent >= agentCount() || !value.finite()) return false;
    implementation_->simulator.setAgentPosition(agent, convert(value));
    return true;
}
std::optional<Vec3> AvoidanceSystem::position(AgentId agent) const {
    if (!valid() || agent >= agentCount()) return std::nullopt;
    return convert(implementation_->simulator.getAgentPosition(agent));
}
std::optional<Vec3> AvoidanceSystem::velocity(AgentId agent) const {
    if (!valid() || agent >= agentCount()) return std::nullopt;
    return convert(implementation_->simulator.getAgentVelocity(agent));
}
bool AvoidanceSystem::step() {
    if (!valid()) return false;
    implementation_->simulator.doStep();
    return true;
}

} // namespace beyond_the_stars

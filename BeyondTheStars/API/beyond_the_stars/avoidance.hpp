#pragma once

#include <BeyondTheStars/Nav3D/Nav3DTypes.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars {

using AgentId = std::size_t;

struct AvoidanceSettings {
    float timeStep{0.1F};
    float neighbourDistance{15.0F};
    std::size_t maximumNeighbours{16};
    float timeHorizon{5.0F};
    float defaultRadius{0.5F};
    float defaultMaximumSpeed{2.0F};
};

struct AvoidanceAgentSettings {
    float neighbourDistance{15.0F};
    std::size_t maximumNeighbours{16};
    float timeHorizon{5.0F};
    float radius{0.5F};
    float maximumSpeed{2.0F};
    Vec3 velocity{};
};

class AvoidanceSystem final {
public:
    explicit AvoidanceSystem(const AvoidanceSettings& settings = {});
    ~AvoidanceSystem();
    AvoidanceSystem(AvoidanceSystem&&) noexcept;
    AvoidanceSystem& operator=(AvoidanceSystem&&) noexcept;
    AvoidanceSystem(const AvoidanceSystem&) = delete;
    AvoidanceSystem& operator=(const AvoidanceSystem&) = delete;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::optional<AgentId> addAgent(Vec3 position);
    [[nodiscard]] std::optional<AgentId> addAgent(Vec3 position, const AvoidanceAgentSettings& settings);
    [[nodiscard]] std::size_t agentCount() const noexcept;
    bool setPreferredVelocity(AgentId agent, Vec3 velocity);
    bool setPosition(AgentId agent, Vec3 position);
    [[nodiscard]] std::optional<Vec3> position(AgentId agent) const;
    [[nodiscard]] std::optional<Vec3> velocity(AgentId agent) const;
    bool step();

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars

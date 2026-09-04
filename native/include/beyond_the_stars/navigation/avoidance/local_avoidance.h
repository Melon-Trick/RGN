#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/volume/volume.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars {

/// Stable identity assigned to an avoidance participant.
using AgentId = std::uint64_t;

/// Global simulation cadence and default neighbour policy.
struct AvoidanceSettings {
    float timeStep{0.1F};
    float neighbourDistance{15.0F};
    std::size_t maximumNeighbours{16};
    float timeHorizon{5.0F};
    float defaultRadius{0.5F};
    float defaultMaximumSpeed{2.0F};

    [[nodiscard]] bool valid() const noexcept;
};

/// Per-agent ORCA geometry, perception and speed settings.
struct AvoidanceAgentSettings {
    float neighbourDistance{15.0F};
    std::size_t maximumNeighbours{16};
    float timeHorizon{5.0F};
    float radius{0.5F};
    std::optional<NavigationShape> shape;
    float maximumSpeed{2.0F};
    Vec3 velocity{};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationShape collisionShape() const noexcept {
        return shape.value_or(NavigationShape::sphere(radius));
    }
};

/// Mutable local collision-avoidance simulation extension point.
class ILocalAvoidance {
public:
    ILocalAvoidance() = default;
    ILocalAvoidance(const ILocalAvoidance&) = default;
    ILocalAvoidance& operator=(const ILocalAvoidance&) = default;
    ILocalAvoidance(ILocalAvoidance&&) = default;
    ILocalAvoidance& operator=(ILocalAvoidance&&) = default;
    virtual ~ILocalAvoidance() = default;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    [[nodiscard]] virtual std::optional<AgentId> addAgent(Vec3 position) = 0;
    [[nodiscard]] virtual std::optional<AgentId>
    addAgent(Vec3 position, const AvoidanceAgentSettings& settings) = 0;
    virtual bool removeAgent(AgentId agent) = 0;
    [[nodiscard]] virtual std::size_t agentCount() const noexcept = 0;
    virtual bool setPreferredVelocity(AgentId agent, Vec3 velocity) = 0;
    virtual bool setPosition(AgentId agent, Vec3 position) = 0;
    virtual bool setShape(AgentId agent, NavigationShape shape) = 0;
    [[nodiscard]] virtual std::optional<Vec3> position(AgentId agent) const = 0;
    [[nodiscard]] virtual std::optional<Vec3> velocity(AgentId agent) const = 0;
    virtual bool step() = 0;
};

/// Deterministic reciprocal velocity-obstacle simulation in three dimensions.
///
/// @par Strategy and invariants
/// Each step selects a collision-avoiding velocity near the preferred motion velocity. Avoidance is
/// a local command constraint: it must not rewrite the global corridor. Persistent inability to
/// follow the corridor is escalated to route repair by the owning runtime.
///
/// @par Complexity and budgets
/// NeighbourDistance and maximumNeighbours bound per-agent constraint generation; spatial lookup
/// avoids all-pairs work. Agent shape, horizon and maximum speed are part of the simulation policy
/// and must be measured with dense-crowd correctness and memory benchmarks.
class LocalAvoidanceSystem final : public ILocalAvoidance {
public:
    /// Constructs an empty simulation with @p settings.
    explicit LocalAvoidanceSystem(const AvoidanceSettings& settings = {});
    ~LocalAvoidanceSystem() override;
    LocalAvoidanceSystem(LocalAvoidanceSystem&&) noexcept;
    LocalAvoidanceSystem& operator=(LocalAvoidanceSystem&&) noexcept;
    LocalAvoidanceSystem(const LocalAvoidanceSystem&) = delete;
    LocalAvoidanceSystem& operator=(const LocalAvoidanceSystem&) = delete;

    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] std::optional<AgentId> addAgent(Vec3 position) override;
    [[nodiscard]] std::optional<AgentId> addAgent(Vec3 position,
                                                  const AvoidanceAgentSettings& settings) override;
    bool removeAgent(AgentId agent) override;
    [[nodiscard]] std::size_t agentCount() const noexcept override;
    bool setPreferredVelocity(AgentId agent, Vec3 velocity) override;
    bool setPosition(AgentId agent, Vec3 position) override;
    bool setShape(AgentId agent, NavigationShape shape) override;
    [[nodiscard]] std::optional<Vec3> position(AgentId agent) const override;
    [[nodiscard]] std::optional<Vec3> velocity(AgentId agent) const override;
    [[nodiscard]] std::optional<Vec3> preferredVelocity(AgentId agent) const;
    bool step() override;

    /// Applies reciprocal avoidance, then constrains displacement to navigable volume space.
    bool step(const Volume& navigationVolume, float boundaryPadding = 0.0F);

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

/// Backward-compatible concise name for LocalAvoidanceSystem.
using AvoidanceSystem = LocalAvoidanceSystem;

} // namespace beyond_the_stars

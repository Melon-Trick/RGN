#pragma once

#include <beyond_the_stars/navigation/avoidance/local_avoidance.h>

#include <memory>
#include <optional>

namespace beyond_the_stars {

/// Application-defined group used to select pairwise steering policy.
using SteeringGroupId = std::uint64_t;

/// Pair-specific social/avoidance weights between two agents.
struct ContextPairParameters {
    float avoidanceWeight{8.0F};
    float repulsionWeight{1.0F};
    float cohesionWeight{};
    float repulsionDistance{2.0F};
    float cohesionDistance{6.0F};
    bool ignore{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Global prediction, wall and stuck-recovery policy.
struct ContextSteeringSettings {
    float timeStep{0.05F};
    float predictionTime{1.5F};
    float wallPadding{0.1F};
    float pathWeight{2.0F};
    float velocityContinuityWeight{0.15F};
    float stuckSpeedThreshold{0.05F};
    float stuckDuration{0.75F};
    float recoveryDuration{1.0F};
    std::size_t maximumNeighbours{64};
    ContextPairParameters defaultPair{};

    [[nodiscard]] bool valid() const noexcept;
};

/// Per-agent shape, dynamics, priority and ownership policy.
struct ContextSteeringAgentSettings {
    float radius{0.5F};
    std::optional<NavigationShape> shape;
    float maximumSpeed{2.0F};
    float maximumAcceleration{8.0F};
    float priority{1.0F};
    SteeringGroupId group{};
    bool externallyControlled{};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationShape collisionShape() const noexcept {
        return shape.value_or(NavigationShape::sphere(radius));
    }
    [[nodiscard]] float wallClearance() const noexcept {
        return collisionShape().boundingRadius();
    }
};

/// Observable simulation state for one steering agent.
struct ContextSteeringAgentState {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 preferredVelocity{};
    float stuckTime{};
    bool recovering{};
};

/// Context-map steering with walls, social groups and deterministic stuck recovery.
///
/// @par Strategy and invariants
/// Candidate velocities combine path intent, continuity, wall clearance and pair-specific social
/// costs. Steering changes only the local command; it cannot mutate the global path. Recovery is a
/// bounded state with observable entry/exit rather than a host-side progress heuristic.
///
/// @par Resource and failure policy
/// maximumNeighbours bounds local evaluation. Prediction/recovery horizons and all weights are
/// policy values that must be centralized in configuration profiles before this strategy is marked
/// debt-free.
class ContextSteeringSystem final {
public:
    /// Constructs an empty system with owned settings.
    explicit ContextSteeringSystem(ContextSteeringSettings settings = {});
    ~ContextSteeringSystem();
    ContextSteeringSystem(ContextSteeringSystem&&) noexcept;
    ContextSteeringSystem& operator=(ContextSteeringSystem&&) noexcept;
    ContextSteeringSystem(const ContextSteeringSystem&) = delete;
    ContextSteeringSystem& operator=(const ContextSteeringSystem&) = delete;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::optional<AgentId> addAgent(Vec3 position,
                                                  ContextSteeringAgentSettings settings = {});
    [[nodiscard]] std::optional<AgentId>
    addObstacle(Vec3 position, NavigationShape shape, Vec3 velocity = {});
    bool removeAgent(AgentId id);
    bool setPosition(AgentId id, Vec3 position);
    bool setPreferredVelocity(AgentId id, Vec3 velocity);
    bool setVelocity(AgentId id, Vec3 velocity);
    bool setShape(AgentId id, NavigationShape shape);
    bool setPairParameters(AgentId observer, AgentId neighbour, ContextPairParameters parameters);
    bool clearPairParameters(AgentId observer, AgentId neighbour);
    [[nodiscard]] std::optional<ContextSteeringAgentState> state(AgentId id) const;
    [[nodiscard]] std::size_t agentCount() const noexcept;
    [[nodiscard]] bool step(const Volume& navigationVolume);

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars

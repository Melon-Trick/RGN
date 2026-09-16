#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_setup.h> // IWYU pragma: export
#include <beyond_the_stars/motion/avoidance/local_avoidance.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

#include <memory>
#include <optional>

namespace beyond_the_stars {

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
class ContextSteeringSystem final : public ISteeringAgents {
public:
    /// Constructs an empty system with owned settings.
    explicit ContextSteeringSystem(ContextSteeringSettings settings = {});
    /// Configures the native solver without a terminal build operation.
    template <class Configure>
        requires std::invocable<Configure, ContextSetup&>
    explicit ContextSteeringSystem(Configure&& configure)
        : ContextSteeringSystem(
              avoidance_detail::configureSettings<ContextSteeringSettings, ContextSetup>(
                  std::forward<Configure>(configure))) {}
    /// Registers an agent with a complete native policy callback.
    template <class Configure>
        requires std::invocable<Configure, ContextAgentSetup&>
    [[nodiscard]] std::optional<AgentId> addAgent(Vec3 position, Configure&& configure) {
        return addAgent(
            position,
            avoidance_detail::configureSettings<ContextSteeringAgentSettings, ContextAgentSetup>(
                std::forward<Configure>(configure)));
    }
    ~ContextSteeringSystem() override;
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
    bool setPreferredVelocity(AgentId id, Vec3 velocity) override;
    [[nodiscard]] std::optional<Vec3> position(AgentId id) const override;
    [[nodiscard]] std::optional<Vec3> velocity(AgentId id) const override;
    bool setVelocity(AgentId id, Vec3 velocity);
    bool setShape(AgentId id, NavigationShape shape);
    bool setPairParameters(AgentId observer, AgentId neighbour, ContextPairParameters parameters);
    /// Configures a directed native pair override.
    template <class Configure>
        requires std::invocable<Configure, PairSetup&>
    bool setPairParameters(AgentId observer, AgentId neighbour, Configure&& configure) {
        return setPairParameters(
            observer,
            neighbour,
            avoidance_detail::configureSettings<ContextPairParameters, PairSetup>(
                std::forward<Configure>(configure)));
    }
    bool clearPairParameters(AgentId observer, AgentId neighbour);
    [[nodiscard]] std::optional<ContextSteeringAgentState> state(AgentId id) const;
    [[nodiscard]] std::size_t agentCount() const noexcept;
    [[nodiscard]] bool step(const Volume& navigationVolume);

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars

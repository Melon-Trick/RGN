#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_setup.h> // IWYU pragma: export
#include <beyond_the_stars/motion/avoidance/physical_avoidance.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>
#include <beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h>
#include <beyond_the_stars/motion/intent/steering_agents.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars {

/// Stable identity assigned to an avoidance participant.
using AgentId = std::uint64_t;

/// Mutable local collision-avoidance simulation extension point.
class ILocalAvoidance : public ISteeringAgents {
public:
    ILocalAvoidance() = default;
    ILocalAvoidance(const ILocalAvoidance&) = default;
    ILocalAvoidance& operator=(const ILocalAvoidance&) = default;
    ILocalAvoidance(ILocalAvoidance&&) = default;
    ILocalAvoidance& operator=(ILocalAvoidance&&) = default;
    ~ILocalAvoidance() override = default;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    [[nodiscard]] virtual std::optional<AgentId> addAgent(Vec3 position) = 0;
    [[nodiscard]] virtual std::optional<AgentId>
    addAgent(Vec3 position, const AvoidanceAgentSettings& settings) = 0;
    virtual bool removeAgent(AgentId agent) = 0;
    [[nodiscard]] virtual std::size_t agentCount() const noexcept = 0;
    virtual bool setPosition(AgentId agent, Vec3 position) = 0;
    virtual bool setShape(AgentId agent, NavigationShape shape) = 0;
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
class LocalAvoidanceSystem final : public ILocalAvoidance,
                                   public IPhysicalAvoidance,
                                   public IPhysicalAvoidanceIntents,
                                   public IPhysicalAvoidancePreparation,
                                   public IPhysicalAvoidanceStep {
public:
    /// Constructs an empty simulation with @p settings.
    explicit LocalAvoidanceSystem(const AvoidanceSettings& settings = {});
    /// Configures the native solver without a terminal build operation.
    template <class Configure>
        requires std::invocable<Configure, OrcaSetup&>
    explicit LocalAvoidanceSystem(Configure&& configure)
        : LocalAvoidanceSystem(avoidance_detail::configureSettings<AvoidanceSettings, OrcaSetup>(
              std::forward<Configure>(configure))) {}
    /// Registers an agent with a complete native policy callback.
    template <class Configure>
        requires std::invocable<Configure, OrcaAgentSetup&>
    [[nodiscard]] std::optional<AgentId> addAgent(Vec3 position, Configure&& configure) {
        return addAgent(position,
                        avoidance_detail::configureSettings<AvoidanceAgentSettings, OrcaAgentSetup>(
                            std::forward<Configure>(configure)));
    }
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
    /// Replaces the observed physical state and activates constrained selection for this agent.
    /// The optional support uses anchor coordinates; centerOffset maps the anchor to ORCA's body.
    bool observeMotion(AgentId agent,
                       const NavigationAgentProfile& profile,
                       const MovementState& observed,
                       const AvoidanceMotionSettings& settings = {}) override;
    bool observeMotion(AgentId agent, const MovementState& observed) override;
    bool clearMotion(AgentId agent) override;
    [[nodiscard]] std::optional<MovementState> motionState(AgentId agent) const noexcept override;
    [[nodiscard]] AvoidanceStepResult lastStep() const noexcept override;
    [[nodiscard]] AvoidanceIntentResult
    stepWithIntents(std::span<const AvoidanceMotionIntent> sources,
                    const AvoidanceIntentSettings& settings = {}) override;

    /// Applies reciprocal avoidance, then constrains displacement to navigable volume space.
    bool step(const Volume& navigationVolume, float boundaryPadding = 0.0F);

    [[nodiscard]] AvoidanceIntentCapture captureIntents(std::span<const AvoidanceMotionIntent>,
                                                        const AvoidanceIntentSettings&,
                                                        AvoidanceIntentCaptureStart,
                                                        AvoidanceIntentExecutionThread) override;
    [[nodiscard]] bool retainPreparedIntents(PreparedAvoidanceIntents&) override;
    [[nodiscard]] AvoidanceIntentResult admitPreparedIntents(PreparedAvoidanceIntents&,
                                                             std::span<const AvoidanceMotionIntent>,
                                                             const AvoidanceIntentSettings&,
                                                             std::size_t) override;

    [[nodiscard]] AvoidanceIntentCapture beginIntentStep(std::span<const AvoidanceMotionIntent>,
                                                         const AvoidanceIntentSettings&,
                                                         AvoidanceIntentExecutionThread) override;
    [[nodiscard]] AvoidanceIntentResult finishIntentStep(PreparedAvoidanceIntents&,
                                                         std::span<const AvoidanceMotionIntent>,
                                                         const AvoidanceIntentSettings&) override;

private:
    class LocalIntentRuntime;
    static AvoidanceIntentCapture wrapCapture(avoidance_detail::IntentCapture);
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

/// Backward-compatible concise name for LocalAvoidanceSystem.
using AvoidanceSystem = LocalAvoidanceSystem;

} // namespace beyond_the_stars

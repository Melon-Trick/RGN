#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/intent/steering_agents.h>

#include <cstdint>
#include <optional>
namespace beyond_the_stars {
/// Optional physical capability of a local solver. Calls (including destruction)
/// are serialized by the owner. Agent identities belong to that solver.
/// Observations use world anchor coordinates, velocities in distance/second,
/// accelerations in distance/second^2; centerOffset maps anchor to collision body.
/// Settings retain support by shared ownership. Rejected observations preserve the
/// previous state and report invalid/unsupported capability through lastStep().
/// The owning solver's step publishes certified states atomically, or reports a
/// refusal. A bare steering solver need not implement this capability.
class IPhysicalAvoidance {
public:
    IPhysicalAvoidance() = default;
    IPhysicalAvoidance(const IPhysicalAvoidance&) = default;
    IPhysicalAvoidance& operator=(const IPhysicalAvoidance&) = default;
    IPhysicalAvoidance(IPhysicalAvoidance&&) = default;
    IPhysicalAvoidance& operator=(IPhysicalAvoidance&&) = default;
    virtual ~IPhysicalAvoidance() = default;
    virtual bool observeMotion(std::uint64_t agent,
                               const NavigationAgentProfile& profile,
                               const MovementState& observed,
                               const AvoidanceMotionSettings& settings = {}) = 0;
    virtual bool observeMotion(std::uint64_t agent, const MovementState& observed) = 0;
    virtual bool clearMotion(std::uint64_t agent) = 0;
    [[nodiscard]] virtual std::optional<MovementState>
    motionState(std::uint64_t agent) const noexcept = 0;
    [[nodiscard]] virtual AvoidanceStepResult lastStep() const noexcept = 0;
};
/// Borrowed optional port, valid only while the solver lives. No concrete type registry.
[[nodiscard]] inline IPhysicalAvoidance* queryPhysicalAvoidance(ISteeringAgents& solver) noexcept {
    return dynamic_cast<IPhysicalAvoidance*>(&solver);
}
[[nodiscard]] inline const IPhysicalAvoidance*
queryPhysicalAvoidance(const ISteeringAgents& solver) noexcept {
    return dynamic_cast<const IPhysicalAvoidance*>(&solver);
}
} // namespace beyond_the_stars

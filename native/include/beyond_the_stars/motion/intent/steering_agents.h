#pragma once
#include <beyond_the_stars/motion/intent/steering_intent.h>

#include <cstdint>
#include <optional>

namespace beyond_the_stars {
/// Shared intent port for local solvers. It does not impose the solver's integration or world
/// semantics. Re-evaluate after each host observation; an intent is not a persistent target lock.
class ISteeringAgents {
public:
    ISteeringAgents() = default;
    ISteeringAgents(const ISteeringAgents&) = default;
    ISteeringAgents& operator=(const ISteeringAgents&) = default;
    ISteeringAgents(ISteeringAgents&&) = default;
    ISteeringAgents& operator=(ISteeringAgents&&) = default;
    virtual ~ISteeringAgents() = default;
    [[nodiscard]] virtual std::optional<Vec3> position(std::uint64_t agent) const = 0;
    [[nodiscard]] virtual std::optional<Vec3> velocity(std::uint64_t agent) const = 0;
    virtual bool setPreferredVelocity(std::uint64_t agent, Vec3 value) = 0;
    bool setIntent(std::uint64_t agent,
                   const SteeringIntentSettings& settings,
                   Vec3 forward = {1, 0, 0}) {
        const auto p = position(agent), v = velocity(agent);
        if (!p || !v)
            return false;
        const auto intent = SteeringIntent::evaluate({*p, *v, forward}, settings);
        return intent && setPreferredVelocity(agent, *intent);
    }
};
} // namespace beyond_the_stars

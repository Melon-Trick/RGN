#pragma once

#include <beyond_the_stars/navigation/avoidance/context_steering.h>
#include <beyond_the_stars/navigation/foundation/hash_mix.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::steering_detail {

struct DirectedAgentPair {
    AgentId observer{};
    AgentId neighbour{};
    constexpr bool operator==(const DirectedAgentPair&) const noexcept = default;
};

struct DirectedAgentPairHash {
    [[nodiscard]] std::size_t operator()(const DirectedAgentPair& pair) const noexcept {
        return foundation_detail::combineHash(std::hash<AgentId>{}(pair.observer),
                                              std::hash<AgentId>{}(pair.neighbour));
    }
};

struct SteeringAgent {
    AgentId id{};
    ContextSteeringAgentSettings settings;
    ContextSteeringAgentState state;
    float recoveryRemaining{};
};

using DirectedPairParameters =
    std::unordered_map<DirectedAgentPair, ContextPairParameters, DirectedAgentPairHash>;
using AgentNeighbourhoods = std::vector<std::vector<std::size_t>>;

[[nodiscard]] inline const ContextPairParameters&
parametersFor(const DirectedPairParameters& parameters,
              const ContextSteeringSettings& settings,
              AgentId observer,
              AgentId neighbour) noexcept {
    const auto found = parameters.find({observer, neighbour});
    return found == parameters.end() ? settings.defaultPair : found->second;
}

} // namespace beyond_the_stars::steering_detail

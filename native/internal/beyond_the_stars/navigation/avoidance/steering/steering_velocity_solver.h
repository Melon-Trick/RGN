#pragma once

#include <beyond_the_stars/navigation/avoidance/steering/context_steering_model.h>

#include <cstdint>
#include <span>
#include <vector>

namespace beyond_the_stars::steering_detail {

struct SteeringSelection {
    std::vector<Vec3> velocities;
    std::vector<std::uint8_t> hasForwardCandidate;
};

class SteeringVelocitySolver final {
public:
    [[nodiscard]] static SteeringSelection solve(std::span<const SteeringAgent> agents,
                                                 const AgentNeighbourhoods& neighbourhoods,
                                                 const DirectedPairParameters& pairParameters,
                                                 const ContextSteeringSettings& settings,
                                                 const Volume& volume);
};

} // namespace beyond_the_stars::steering_detail

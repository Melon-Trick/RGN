#pragma once

#include <beyond_the_stars/navigation/avoidance/steering/context_steering_model.h>

#include <span>

namespace beyond_the_stars::steering_detail {

class SteeringNeighbourhoodBuilder final {
public:
    [[nodiscard]] static AgentNeighbourhoods build(std::span<const SteeringAgent> agents,
                                                   const DirectedPairParameters& pairParameters,
                                                   const ContextSteeringSettings& settings);
};

} // namespace beyond_the_stars::steering_detail

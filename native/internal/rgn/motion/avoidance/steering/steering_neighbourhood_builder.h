#pragma once

#include <rgn/motion/avoidance/steering/context_steering_model.h>

#include <span>

namespace rgn::steering_detail {

class SteeringNeighbourhoodBuilder final {
public:
    [[nodiscard]] static AgentNeighbourhoods build(std::span<const SteeringAgent> agents,
                                                   const DirectedPairParameters& pairParameters,
                                                   const ContextSteeringSettings& settings);
};

} // namespace rgn::steering_detail

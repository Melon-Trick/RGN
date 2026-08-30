#include <beyond_the_stars/navigation/avoidance/context_steering.h>
#include <beyond_the_stars/navigation/avoidance/steering/context_steering_model.h>
#include <beyond_the_stars/navigation/avoidance/steering/steering_neighbourhood_builder.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::steering_detail {

AgentNeighbourhoods
SteeringNeighbourhoodBuilder::build(std::span<const SteeringAgent> agents,
                                    const DirectedPairParameters& pairParameters,
                                    const ContextSteeringSettings& settings) {
    float neighbourhoodDistance = settings.defaultPair.cohesionDistance;
    for (const auto& [pair, parameters] : pairParameters) {
        static_cast<void>(pair);
        neighbourhoodDistance = std::max(neighbourhoodDistance, parameters.cohesionDistance);
    }
    for (const SteeringAgent& agent : agents) {
        neighbourhoodDistance =
            std::max(neighbourhoodDistance,
                     agent.settings.maximumSpeed * settings.predictionTime * 2.0F
                         + agent.settings.collisionShape().boundingRadius() * 2.0F);
    }

    const float cellSize = std::max(neighbourhoodDistance, 0.001F);
    const auto cellFor = [cellSize](Vec3 position) {
        return Int3{static_cast<std::int32_t>(std::floor(position.x / cellSize)),
                    static_cast<std::int32_t>(std::floor(position.y / cellSize)),
                    static_cast<std::int32_t>(std::floor(position.z / cellSize))};
    };

    std::unordered_map<Int3, std::vector<std::size_t>, Int3Hash> buckets;
    buckets.reserve(agents.size());
    for (std::size_t index = 0; index < agents.size(); ++index)
        buckets[cellFor(agents[index].state.position)].push_back(index);

    AgentNeighbourhoods neighbourhoods(agents.size());
    for (std::size_t index = 0; index < agents.size(); ++index) {
        const Int3 origin = cellFor(agents[index].state.position);
        for (std::int32_t z = -1; z <= 1; ++z) {
            for (std::int32_t y = -1; y <= 1; ++y) {
                for (std::int32_t x = -1; x <= 1; ++x) {
                    const auto found = buckets.find(origin + Int3{x, y, z});
                    if (found == buckets.end())
                        continue;
                    neighbourhoods[index].insert(
                        neighbourhoods[index].end(), found->second.begin(), found->second.end());
                }
            }
        }

        auto& selected = neighbourhoods[index];
        std::sort(selected.begin(), selected.end(), [&](std::size_t lhs, std::size_t rhs) {
            return distanceSquared(agents[index].state.position, agents[lhs].state.position)
                   < distanceSquared(agents[index].state.position, agents[rhs].state.position);
        });
        if (selected.size() > settings.maximumNeighbours + 1U)
            selected.resize(settings.maximumNeighbours + 1U);
    }
    return neighbourhoods;
}

} // namespace beyond_the_stars::steering_detail

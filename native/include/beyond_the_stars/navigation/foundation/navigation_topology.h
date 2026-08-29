#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cmath>
#include <cstdint>
#include <vector>

namespace beyond_the_stars {

using NavigationTopologyNodeId = std::uint64_t;

struct NavigationPortal {
    NavigationTopologyNodeId from{};
    NavigationTopologyNodeId to{};
    Vec3 exit{};
    Vec3 entry{};
    float traversalCost{};
    std::uint64_t userData{};

    [[nodiscard]] bool valid() const noexcept {
        return from != 0 && to != 0 && from != to && exit.finite() &&
               entry.finite() && std::isfinite(traversalCost) &&
               traversalCost >= 0.0F;
    }
};

struct NavigationRoute {
    std::vector<NavigationTopologyNodeId> nodes;
    std::vector<NavigationPortal> portals;
    float estimatedCost{};
    std::uint64_t topologyGeneration{};

    [[nodiscard]] bool valid() const noexcept {
        if (nodes.empty() || portals.size() + 1 != nodes.size() ||
            !std::isfinite(estimatedCost) || estimatedCost < 0.0F)
            return false;
        for (std::size_t index = 0; index < portals.size(); ++index)
            if (!portals[index].valid() ||
                portals[index].from != nodes[index] ||
                portals[index].to != nodes[index + 1])
                return false;
        return true;
    }

    [[nodiscard]] explicit operator bool() const noexcept { return valid(); }
};

} // namespace beyond_the_stars

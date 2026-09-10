#pragma once

namespace beyond_the_stars::pathfinding_detail {

// Minimize the estimated total cost; on ties, expand the deepest path first.
// Equal priorities stay equivalent regardless of the node's coordinate or heading.
template <class Pending>
struct SearchFrontierOrder {
    [[nodiscard]] bool operator()(const Pending& lhs, const Pending& rhs) const noexcept {
        if (lhs.estimatedTotalCost != rhs.estimatedTotalCost)
            return lhs.estimatedTotalCost > rhs.estimatedTotalCost;
        return lhs.pathCost < rhs.pathCost;
    }
};

} // namespace beyond_the_stars::pathfinding_detail

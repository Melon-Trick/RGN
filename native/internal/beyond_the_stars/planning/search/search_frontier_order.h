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

// Discard missing, closed and stale queue entries without changing tie tolerance.
template <class Context, class Pending, class Record, class Key>
bool takeNextFrontier(Context& context, Pending& pending, Record*& record, Key key) {
    while (!context.frontier.empty()) {
        pending = context.frontier.top();
        context.frontier.pop();
        const auto found = context.records.find(pending.*key);
        if (found == context.records.end() || found->second.closed
            || pending.pathCost > found->second.pathCost + 1.0e-5F)
            continue;
        record = &found->second;
        return true;
    }
    return false;
}

} // namespace beyond_the_stars::pathfinding_detail

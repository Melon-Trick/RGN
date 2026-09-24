#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/planning/search/grid_search_runner.h>
#include <beyond_the_stars/planning/search/hierarchy_corridor.h>
#include <beyond_the_stars/planning/search/path_query.h>
#include <beyond_the_stars/planning/search/search_context.h>
#include <beyond_the_stars/planning/search/search_cost.h>
#include <beyond_the_stars/planning/search/search_strategy.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <array>
#include <cmath>
#include <limits>

namespace beyond_the_stars::pathfinding_detail {

PathResult runLazyThetaStar(const PreparedPathQuery& query) {
    std::array<Int3, 26> neighbourStorage;
    return runGridSearch(
        query,
        "Lazy Theta*",
        [&](SearchContext& context, const PendingSearchNode& pending, SearchNodeRecord& current) {
            if (current.hasParent && current.parent != pending.coordinate) {
                ++context.lineOfSightChecks;
                const auto direct = NavigationPathPostProcessor::evaluateSegment(
                    query.volume,
                    query.volume.voxelCenter(current.parent),
                    query.volume.voxelCenter(pending.coordinate),
                    query.options);
                if (!direct.valid) {
                    float replacementCost = std::numeric_limits<float>::infinity();
                    Int3 replacement{};
                    for (const Int3 neighbour :
                         query.volume.freeNeighbours(pending.coordinate,
                                                     neighbourStorage,
                                                     query.options.search.connectivity,
                                                     query.options.traversal.agentRadius)) {
                        if (!withinHierarchyCorridor(query, neighbour))
                            continue;
                        const auto candidate = context.records.find(neighbour);
                        if (candidate == context.records.end() || !candidate->second.closed)
                            continue;
                        const auto replacementSegment =
                            NavigationPathPostProcessor::evaluateSegment(
                                query.volume,
                                query.volume.voxelCenter(neighbour),
                                query.volume.voxelCenter(pending.coordinate),
                                query.options);
                        if (!replacementSegment.valid)
                            continue;
                        const float candidateCost =
                            candidate->second.pathCost + replacementSegment.cost;
                        if (candidateCost < replacementCost) {
                            replacementCost = candidateCost;
                            replacement = neighbour;
                        }
                    }
                    if (!std::isfinite(replacementCost))
                        return false;
                    current.pathCost = replacementCost;
                    current.parent = replacement;
                } else {
                    const auto parentRecord = context.records.find(current.parent);
                    if (parentRecord != context.records.end())
                        current.pathCost = parentRecord->second.pathCost + direct.cost;
                }
            }
            return true;
        },
        [&](SearchContext& context,
            const PendingSearchNode& pending,
            const SearchNodeRecord& current,
            Int3 neighbour) {
            Int3 parent = pending.coordinate;
            float cost = current.pathCost + transitionCost(query, pending.coordinate, neighbour);
            if (current.hasParent && current.parent != pending.coordinate) {
                const auto parentRecord = context.records.find(current.parent);
                if (parentRecord != context.records.end()) {
                    const auto direct = NavigationPathPostProcessor::evaluateSegment(
                        query.volume,
                        query.volume.voxelCenter(current.parent),
                        query.volume.voxelCenter(neighbour),
                        query.options);
                    const float parentCost = parentRecord->second.pathCost + direct.cost;
                    // Visibility alone does not make a shortcut cheaper under directed/custom
                    // costs. Keep the ordinary edge when it avoids an expensive region.
                    if (direct.valid && parentCost < cost) {
                        cost = parentCost;
                        parent = current.parent;
                    }
                }
            }
            relaxSearchNode(query, context, neighbour, cost, parent);
        });
}

} // namespace beyond_the_stars::pathfinding_detail

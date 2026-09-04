#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/pathfinding/post_processing/navigation_path_post_processor.h>
#include <beyond_the_stars/navigation/pathfinding/search/grid_search_runner.h>
#include <beyond_the_stars/navigation/pathfinding/search/path_query.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_context.h>
#include <beyond_the_stars/navigation/pathfinding/search/search_cost.h>
#include <beyond_the_stars/navigation/volume/volume.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult runThetaStar(const PreparedPathQuery& query) {
    return runGridSearch(
        query,
        "Theta*",
        [](SearchContext&, const PendingSearchNode&, SearchNodeRecord&) { return true; },
        [&](SearchContext& context,
            const PendingSearchNode& pending,
            const SearchNodeRecord& current,
            Int3 neighbour) {
            Int3 parent = pending.coordinate;
            float cost = current.pathCost + transitionCost(query, pending.coordinate, neighbour);
            if (current.hasParent && current.parent != pending.coordinate) {
                ++context.lineOfSightChecks;
                const auto direct = NavigationPathPostProcessor::evaluateSegment(
                    query.volume,
                    query.volume.voxelCenter(current.parent),
                    query.volume.voxelCenter(neighbour),
                    query.options);
                if (direct.valid) {
                    const auto parentRecord = context.records.find(current.parent);
                    if (parentRecord != context.records.end()) {
                        const float parentCost = parentRecord->second.pathCost + direct.cost;
                        if (parentCost < cost) {
                            cost = parentCost;
                            parent = current.parent;
                        }
                    }
                }
            }
            relaxSearchNode(query, context, neighbour, cost, parent);
        });
}

} // namespace beyond_the_stars::pathfinding_detail

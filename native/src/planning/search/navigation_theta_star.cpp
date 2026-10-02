#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/post_processing/navigation_path_post_processor.h>
#include <rgn/planning/search/grid_search_runner.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/search_context.h>
#include <rgn/planning/search/search_cost.h>
#include <rgn/planning/search/search_strategy.h>
#include <rgn/world/volume/volume.h>

namespace rgn::pathfinding_detail {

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

} // namespace rgn::pathfinding_detail

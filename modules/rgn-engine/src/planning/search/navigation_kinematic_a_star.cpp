#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/search/kinematic_motion.h>
#include <rgn/planning/search/kinematic_path_reconstruction.h>
#include <rgn/planning/search/kinematic_search_context.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/search_strategy.h>
#include <rgn/world/volume/volume.h>

#include <array>
#include <utility>

namespace rgn::pathfinding_detail {

PathResult runKinematicAStar(const PreparedPathQuery& query) {
    KinematicSearchContext context = makeKinematicSearchContext(query);
    PendingKinematicState pending;
    KinematicSearchNodeRecord* current{};
    std::array<Int3, 26> neighbourStorage;
    while (context.expandedNodes < query.options.search.maximumExpandedNodes
           && takeNextKinematicState(context, pending, current)) {
        if (const auto stop = queryInterruption(query.options))
            return *stop;
        closeKinematicState(query, context, pending, *current);
        if (context.reachedGoal)
            break;
        const float currentCost = current->pathCost;

        for (const Int3 neighbour :
             query.volume.freeNeighbours(pending.state.coordinate,
                                         neighbourStorage,
                                         query.options.search.connectivity,
                                         query.options.traversal.agentRadius)) {
            const auto transition = evaluateKinematicTransition(query, pending.state, neighbour);
            if (!transition)
                continue;
            relaxKinematicState(query,
                                context,
                                transition->target,
                                currentCost + transition->incrementalCost,
                                pending.state);
        }
        if (query.volume.revision() != query.revision)
            return {PathStatus::staleVolume, {}, "volume changed during kinematic A* search"};
    }
    return buildKinematicSearchResult(query, std::move(context));
}

} // namespace rgn::pathfinding_detail

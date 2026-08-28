#include <BeyondTheStars/Navigation/Pathfinding/Search/NavigationKinematicAStar.h>

#include <BeyondTheStars/Navigation/Volume/Volume.h>

#include <BeyondTheStars/Navigation/Pathfinding/Core/PathQueryEngine.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/KinematicMotion.h>
#include <BeyondTheStars/Navigation/Pathfinding/Search/KinematicPathReconstruction.h>

namespace beyond_the_stars::pathfinding_detail {

PathResult runKinematicAStar(const PreparedPathQuery& query) {
    KinematicSearchContext context = makeKinematicSearchContext(query);
    PendingKinematicState pending;
    KinematicSearchNodeRecord* current{};
    while (context.expandedNodes < query.options.search.maximumExpandedNodes &&
           takeNextKinematicState(context, pending, current)) {
        if (const auto stop = queryInterruption(query.options)) return *stop;
        closeKinematicState(query, context, pending, *current);
        if (context.reachedGoal) break;
        const float currentCost = current->pathCost;

        for (const Int3 neighbour : query.volume.freeNeighbours(
                 pending.state.coordinate, query.options.search.connectivity,
                 query.options.traversal.agentRadius)) {
            const auto transition = evaluateKinematicTransition(
                query, pending.state, neighbour);
            if (!transition) continue;
            relaxKinematicState(
                query, context, transition->target,
                currentCost + transition->incrementalCost,
                pending.state);
        }
        if (query.volume.revision() != query.revision)
            return {PathStatus::staleVolume, {},
                    "volume changed during kinematic A* search"};
    }
    return buildKinematicSearchResult(query, std::move(context));
}

} // namespace beyond_the_stars::pathfinding_detail

namespace beyond_the_stars {

PathResult NavigationKinematicAStar::find(
    const Volume& volume, Vec3 start, Vec3 goal,
    const QueryOptions& options) const {
    return pathfinding_detail::executePathQuery(
        volume, start, goal, options, SearchAlgorithm::kinematicAStar);
}

} // namespace beyond_the_stars

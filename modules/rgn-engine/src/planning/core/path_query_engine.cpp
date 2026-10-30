#include <rgn/framework/memory/budget_memory_resource.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/path_query_engine.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/core/query_policy_invocation.h>
#include <rgn/planning/core/volume_corridor_capture.h>
#include <rgn/planning/core/volume_query_policy.h>
#include <rgn/planning/search/hierarchy_corridor.h>
#include <rgn/planning/search/path_query.h>
#include <rgn/planning/search/path_reconstruction.h>
#include <rgn/planning/search/search_strategy.h>
#include <rgn/world/volume/volume.h>

#include <optional>
#include <utility>

namespace rgn::pathfinding_detail {

namespace {
PathResult executePathQueryImpl(const Volume& volume,
                                Vec3 start,
                                Vec3 goal,
                                const QueryOptions& options,
                                SearchAlgorithm algorithm) {
    const char* budgetFailure = "volume projection scratch memory budget exceeded";
    try {
        if (!validPathQuery(start, goal, options))
            return {PathStatus::invalidRequest, {}, "invalid path query"};
        if (const auto stop = queryInterruption(options))
            return *stop;

        // One resource owns fine/coarse frontier, records and reconstruction scratch across
        // retries. It outlives every borrowed container, not the owned Path returned to the caller.
        // Allocation sites are outside Volume locks, so optional cache reclamation cannot re-enter
        // a locked world.
        std::optional<foundation_detail::BudgetMemoryResource> admission;
        if (options.execution.memoryBudget)
            admission.emplace(*options.execution.memoryBudget,
                              foundation_detail::BudgetMemoryResource::Reclamation::allowed);
        auto* scratch = admission ? &*admission : nullptr;

        const auto revision = volume.revision();
        const auto startVoxel = volume.closestFree(
            start, options.traversal.agentRadius, options.search.maximumExpandedNodes, scratch);
        const auto goalVoxel = volume.closestFree(
            goal, options.traversal.agentRadius, options.search.maximumExpandedNodes, scratch);
        if (volume.revision() != revision)
            return {PathStatus::staleVolume, {}, "volume changed during endpoint projection"};
        if (!startVoxel || !goalVoxel)
            return {PathStatus::noPath, {}, "start or goal has no reachable free voxel"};

        budgetFailure = "volume search scratch memory budget exceeded";
        HierarchyCorridor corridor =
            algorithm == SearchAlgorithm::dijkstra
                ? HierarchyCorridor{}
                : buildHierarchyCorridor(volume, *startVoxel, *goalVoxel, options, scratch);
        if (const auto stop = queryInterruption(options))
            return *stop;

        const PreparedPathQuery request{volume,
                                        start,
                                        goal,
                                        options,
                                        *startVoxel,
                                        *goalVoxel,
                                        revision,
                                        corridor.active() ? &corridor : nullptr,
                                        scratch};
        PathResult result = *startVoxel == *goalVoxel ? buildTrivialPath(request)
                                                      : executeSearch(request, algorithm);
        if (request.corridor && result.status == PathStatus::noPath) {
            const PreparedPathQuery fallback{volume,
                                             start,
                                             goal,
                                             options,
                                             *startVoxel,
                                             *goalVoxel,
                                             request.revision,
                                             nullptr,
                                             scratch};
            result = executeSearch(fallback, algorithm);
            if (result) {
                result.path.hierarchyLayer = corridor.layer;
                result.path.hierarchyExpandedNodes = corridor.expandedNodes;
                result.path.hierarchyFallback = true;
            }
        }
        if (result && options.postProcessing.maximumCorridorCells > 0) {
            const auto status = captureVolumeCorridor(volume, result.path, options);
            if (status != PathStatus::success)
                return {status, {}, "volume corridor capture failed or exceeded its cell budget"};
        }
        return result;
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        return {PathStatus::budgetExceeded, {}, budgetFailure};
    }
}

} // namespace
PathResult executePathQuery(const Volume& volume,
                            Vec3 start,
                            Vec3 goal,
                            const QueryOptions& options,
                            SearchAlgorithm algorithm) {
    if (options.policies.generic) {
        query_detail::QueryPolicyInvocation invocation(options.policies.generic.get(),
                                                       &options.execution);
        if (invocation.failed())
            return invocation.finish({});
        const VolumeQueryPolicy adapter(volume, options, invocation);
        auto result = executePathQueryImpl(volume, start, goal, adapter.adapt(), algorithm);
        return invocation.validatePath(
            std::move(result), {navigation_domains::volume, volume.id(), volume.revision()});
    }
    return executePathQueryImpl(volume, start, goal, options, algorithm);
}
} // namespace rgn::pathfinding_detail

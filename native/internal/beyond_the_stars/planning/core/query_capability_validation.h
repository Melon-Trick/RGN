#pragma once

#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>

namespace beyond_the_stars::query_detail {

/// Reject active options that a backend cannot honor. Default inactive/inapplicable knobs remain
/// source-compatible and are disclosed by its descriptor. Kinematic fields only apply to the
/// selected kinematic algorithm. A shared ledger may admit outer orchestration even when the
/// backend does not yet admit its own scratch; that coverage is reported separately (PUB-001).
[[nodiscard]] inline QueryFeatures
unsupportedRequestedFeatures(const QueryCapabilities& capabilities,
                             const QueryOptions& options) noexcept {
    QueryFeatures rejected{};
    const auto reject = [&](QueryFeature feature, bool requested) {
        if (requested && capabilities.support(feature) == QueryFeatureSupport::unavailable)
            rejected |= static_cast<QueryFeatures>(feature);
    };
    reject(QueryFeature::heuristicWeight,
           options.search.algorithm != SearchAlgorithm::dijkstra
               && options.search.heuristicWeight != SearchPolicy{}.heuristicWeight);
    reject(QueryFeature::connectivity, options.search.connectivity != SearchPolicy{}.connectivity);
    reject(QueryFeature::partialPath, options.search.allowPartial);
    reject(QueryFeature::agentRadius, options.traversal.agentRadius > 0);
    reject(QueryFeature::clearancePreference,
           options.traversal.preferredClearance > 0 || options.traversal.clearanceWeight > 0);
    reject(QueryFeature::fixedTraversalCost, options.traversal.fixedTraversalCost > 0);
    reject(QueryFeature::slopeCost, options.traversal.slopeWeight > 0);
    reject(QueryFeature::actionCost, options.traversal.actionWeight > 0);
    reject(QueryFeature::shortcut, !options.postProcessing.shortcutPath);
    reject(QueryFeature::subdivisionSmoothing, options.postProcessing.smoothingSubdivisions > 0);
    reject(QueryFeature::postProcessCostTolerance,
           options.postProcessing.postProcessCostTolerance
               != PostProcessPolicy{}.postProcessCostTolerance);
    reject(QueryFeature::corridorSampling, options.postProcessing.corridorSampleSpacing > 0);
    reject(QueryFeature::corridorCapture, options.postProcessing.maximumCorridorCells > 0);
    reject(QueryFeature::trajectorySpeed, options.trajectory != TrajectoryPolicy{});
    reject(
        QueryFeature::hierarchy,
        options.hierarchy.enabled
            && (options.hierarchy.minimumDistanceVoxels != HierarchyPolicy{}.minimumDistanceVoxels
                || options.hierarchy.maximumExpandedNodes
                       != HierarchyPolicy{}.maximumExpandedNodes));
    reject(QueryFeature::heuristicCallback,
           static_cast<bool>(options.policies.heuristicCalculator));
    reject(QueryFeature::traversalCostCallback,
           static_cast<bool>(options.policies.traversalCostCalculator));
    reject(QueryFeature::filterCallback, static_cast<bool>(options.policies.queryFilter));
    reject(QueryFeature::observation, static_cast<bool>(options.execution.observer));
    // Polygon adapters have a native Euclidean metric; Dijkstra does not consult a heuristic.
    if (capabilities.support(QueryFeature::heuristic) == QueryFeatureSupport::adapted
        && options.search.algorithm != SearchAlgorithm::dijkstra
        && options.search.heuristic != Heuristic::euclidean)
        rejected |= static_cast<QueryFeatures>(QueryFeature::heuristic);
    return rejected;
}
} // namespace beyond_the_stars::query_detail

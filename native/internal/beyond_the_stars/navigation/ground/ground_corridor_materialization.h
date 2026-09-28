#pragma once

#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <cstdint>
#include <ground_query.h>
#include <optional>
#include <span>

namespace beyond_the_stars::ground::detail {
/// A certified ordered polygon corridor, resolved against one retained mesh publication.
/// Both ordinary and retained searches use the same funnel, detail samples and action endpoints.
struct CorridorQuery {
    const btsGroundQueryNavMesh& mesh;
    btsGroundQueryNavMeshQuery& query;
    const GroundBuildSettings& settings;
    std::uint64_t source;
    std::span<const btsGroundQueryPolyRef> corridor;
    btsGroundQueryPolyRef startReference;
    btsGroundQueryPolyRef goalReference;
    std::span<const float, 3> start;
    std::span<const float, 3> goal;
    const QueryOptions& options;
    const btsGroundQueryQueryFilter& filter;
    bool partial{};
    std::optional<float> preferredCost;
};

[[nodiscard]] PathResult materializeCorridor(const CorridorQuery& request,
                                             PathEstimate* estimate,
                                             GroundPathExtractionFailure& failure);
} // namespace beyond_the_stars::ground::detail

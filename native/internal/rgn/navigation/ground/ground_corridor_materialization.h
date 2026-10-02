#pragma once

#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/planning/core/query_options.h>

#include <cstdint>
#include <ground_query.h>
#include <optional>
#include <span>

namespace rgn::ground::detail {
/// A certified ordered polygon corridor, resolved against one retained mesh publication.
/// Both ordinary and retained searches use the same funnel, detail samples and action endpoints.
struct CorridorQuery {
    const rgnGroundQueryNavMesh& mesh;
    rgnGroundQueryNavMeshQuery& query;
    const GroundBuildSettings& settings;
    std::uint64_t source;
    std::span<const rgnGroundQueryPolyRef> corridor;
    rgnGroundQueryPolyRef startReference;
    rgnGroundQueryPolyRef goalReference;
    std::span<const float, 3> start;
    std::span<const float, 3> goal;
    const QueryOptions& options;
    const rgnGroundQueryQueryFilter& filter;
    bool partial{};
    std::optional<float> preferredCost;
};

[[nodiscard]] PathResult materializeCorridor(const CorridorQuery& request,
                                             PathEstimate* estimate,
                                             GroundPathExtractionFailure& failure);
} // namespace rgn::ground::detail

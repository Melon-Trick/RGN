// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/regional_route.h>
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <vector>

namespace rgn {
// Owns one query and at most one complete path for its captured revisions.
// The base topology, selected source, cumulative grant and resource outlive
// their use. Start is explicit, including after repair or a topology change.
class RegionalRouteSearch {
public:
    RegionalRouteSearch(RegionalRouteTopology& topology,
                        std::size_t maximumPathBytes,
                        std::pmr::memory_resource& upstream);
    RegionalRouteSearch(const RegionalRouteSearch&) = delete;
    RegionalRouteSearch& operator=(const RegionalRouteSearch&) = delete;

    [[nodiscard]] SearchCreationStatus start(const SearchRegistry&,
                                             std::string_view strategy,
                                             RegionalRouteTopology& source,
                                             SearchState start,
                                             WorkBudget&,
                                             SearchLimits) noexcept;
    [[nodiscard]] std::optional<SearchReport> report() const noexcept;
    [[nodiscard]] SourceRevision topologyRevision() const noexcept;
    void advance(std::uint64_t maximumExpansions);
    [[nodiscard]] SearchCopyStatus cachePath();
    // Borrow only under a found report, until a restart or invalidation.
    [[nodiscard]] std::span<const SearchPathStep> path() const noexcept;
    void invalidatePath() noexcept;

private:
    RegionalRouteTopology& topology_;
    std::pmr::memory_resource& upstream_;
    SourceRevision topologyRevision_;
    RegionalRouteTopology* source_{};
    std::unique_ptr<SearchQuery> query_;
    QuotaResource pathMemory_;
    std::pmr::vector<SearchPathStep> path_;
};
} // namespace rgn

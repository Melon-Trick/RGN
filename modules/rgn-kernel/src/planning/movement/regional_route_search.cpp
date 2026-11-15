// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_route_search.h>
#include <utility>

namespace rgn {
RegionalRouteSearch::RegionalRouteSearch(RegionalRouteTopology& topology,
                                         std::size_t maximumPathBytes,
                                         std::pmr::memory_resource& upstream)
    : topology_(topology), upstream_(upstream), topologyRevision_(topology.revision()),
      pathMemory_(maximumPathBytes, upstream), path_(&pathMemory_) {}

SearchCreationStatus RegionalRouteSearch::start(const SearchRegistry& registry,
                                                std::string_view strategy,
                                                RegionalRouteTopology& source,
                                                SearchState start,
                                                WorkBudget& work,
                                                SearchLimits limits) noexcept {
    query_.reset();
    invalidatePath();
    topologyRevision_ = topology_.revision();
    auto created = registry.create(strategy, source, start, work, limits, upstream_);
    query_ = std::move(created.query);
    source_ = query_ ? &source : nullptr;
    return created.status;
}

std::optional<SearchReport> RegionalRouteSearch::report() const noexcept {
    if (!query_)
        return std::nullopt;
    auto value = query_->report();
    if (topology_.revision() != topologyRevision_ || source_->revision() != value.revision) {
        value.status = SearchStatus::stale;
        value.pathSize = 0;
        value.cost = 0;
    }
    return value;
}

SourceRevision RegionalRouteSearch::topologyRevision() const noexcept {
    return topologyRevision_;
}

void RegionalRouteSearch::advance(std::uint64_t maximumExpansions) {
    if (const auto value = report(); value && value->status == SearchStatus::inProgress)
        static_cast<void>(query_->advance(maximumExpansions));
}

SearchCopyStatus RegionalRouteSearch::cachePath() {
    const auto value = report();
    if (!value)
        return SearchCopyStatus::notReady;
    if (value->status == SearchStatus::stale)
        return SearchCopyStatus::stale;
    if (value->status != SearchStatus::found)
        return SearchCopyStatus::notReady;
    if (!path_.empty())
        return SearchCopyStatus::copied;
    const auto count = value->pathSize;
    if (count > path_.max_size())
        return SearchCopyStatus::bufferTooSmall;
    // P steps: O(P) work and one O(P) path allocation under the byte cap.
    // The query charges the copy. A cache hit is O(1) with no allocation;
    // public projections and host topology work are separate.
    try {
        std::pmr::vector<SearchPathStep> staged(count, &pathMemory_);
        const auto result = query_->copyPath(staged);
        if (result == SearchCopyStatus::copied)
            path_.swap(staged);
        return result;
    } catch (const QuotaResource::LimitExceeded&) {
        return SearchCopyStatus::bufferTooSmall;
    }
}

std::span<const SearchPathStep> RegionalRouteSearch::path() const noexcept {
    return path_;
}

void RegionalRouteSearch::invalidatePath() noexcept {
    std::pmr::vector<SearchPathStep>{&pathMemory_}.swap(path_);
}
} // namespace rgn

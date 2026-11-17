// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/destination_field.h>
#include "detail/best_first.h"
#include "detail/graph_space.h"
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>
#include <algorithm>

namespace rgn {
namespace search_detail {
struct DestinationStorage {
    DestinationStorage(SourceRevision revision, SearchState root, std::pmr::memory_resource& memory)
        : revision(revision), root(root), entries(&memory) {}
    SourceRevision revision;
    SearchState root;
    std::pmr::vector<DestinationEntry> entries;
};
}

SourceRevision DestinationField::revision() const noexcept {
    return data_->revision;
}
SearchState DestinationField::destination() const noexcept {
    return data_->root;
}
std::size_t DestinationField::size() const noexcept {
    return data_->entries.size() + 1;
}

DestinationLookup DestinationField::lookup(SearchState state,
                                           SourceRevision expected,
                                           WorkBudget& work) const noexcept {
    if (!work.consume(1))
        return {SearchStatus::workLimit, {}};
    if (expected != revision())
        return {SearchStatus::stale, {}};
    if (state == destination())
        return {SearchStatus::found, {}};
    // Sorted sparse IDs: O(log V) charged comparisons, O(1) scratch and no
    // graph callback, cache, or per-agent allocation for V retained states.
    const auto& entries = data_->entries;
    std::size_t first{}, last = entries.size();
    while (first < last) {
        if (!work.consume(1))
            return {SearchStatus::workLimit, {}};
        const auto middle = first + (last - first) / 2;
        const auto& item = entries[middle];
        if (state == item.state)
            return {SearchStatus::found, item.step};
        if (state.value < item.state.value)
            last = middle;
        else
            first = middle + 1;
    }
    return {SearchStatus::noPath, {}};
}

DestinationFieldBuild buildDestinationField(const RevisableSearchGraph& graph,
                                            SearchState destination,
                                            SearchLimits limits,
                                            WorkBudget& work,
                                            std::pmr::memory_resource& upstream) {
    using Storage = search_detail::DestinationStorage;
    const auto before = work.used();
    DestinationFieldBuild result{SearchStatus::invalidSource, {}, {}};
    std::shared_ptr<QuotaResource> memory;
    try {
        const auto require = [](bool condition, SearchStatus failure) {
            if (!condition)
                throw failure;
        };
        require(work.consume(1), SearchStatus::workLimit);
        const auto revision = graph.revision();
        require(revision.identity && revision.revision, SearchStatus::invalidSource);
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        auto data = std::allocate_shared<Storage>(
            SharedResourceAllocator<Storage>(memory), revision, destination, *memory);
        search_detail::GraphSpace reverse(graph, SearchAdjacency::incoming);
        const auto traversal = search_detail::collectDijkstra(
            reverse, destination, work, limits, *memory, data->entries);
        result.statistics.traversal = traversal.statistics;
        require(traversal.status == SearchStatus::noPath, traversal.status);
        // O(V log V) charged comparisons in place. Search workspace is
        // already released; only the ordered successor table survives.
        std::sort(data->entries.begin(), data->entries.end(), [&](const auto& a, const auto& b) {
            require(work.consume(1), SearchStatus::workLimit);
            return a.state.value < b.state.value;
        });
        require(graph.revision() == revision, SearchStatus::stale);
        result.statistics.states = data->entries.size() + 1;
        result.statistics.residentBytes = memory->resident();
        result.field = DestinationField(std::move(data));
        result.status = SearchStatus::found;
    } catch (SearchStatus status) {
        result.status = status;
    } catch (const std::bad_alloc&) {
        result.status = SearchStatus::allocationFailure;
    } catch (...) {
        result.status = SearchStatus::callbackFailure;
    }
    if (work.exhausted())
        result.status = SearchStatus::workLimit;
    if (memory) {
        result.statistics.peakBytes = memory->peak();
        result.statistics.quotaControlBytes = sizeof(QuotaResource);
        if (memory->exhausted() && !work.exhausted())
            result.status = SearchStatus::memoryLimit;
    }
    result.statistics.work = work.used() - before;
    if (result.status != SearchStatus::found)
        result.field.reset();
    return result;
}
} // namespace rgn

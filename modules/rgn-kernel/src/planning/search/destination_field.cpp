// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/destination_field.h>
#include "detail/best_first.h"
#include "../../support/quota_resource.h"
#include "../../support/shared_resource_allocator.h"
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
namespace {
class IncomingSpace final : public SearchSpace {
public:
    explicit IncomingSpace(const RevisableSearchGraph& graph) noexcept : graph_(graph) {}
    SourceRevision revision() const noexcept override {
        return graph_.revision();
    }
    SearchEvaluation evaluate(SearchState state, WorkContext& context) override {
        const auto presence = graph_.presence(state, context);
        return {presence.status == SearchSourceStatus::ready && !presence.present
                    ? SearchSourceStatus::invalid
                    : presence.status,
                false,
                0};
    }
    SearchSourceStatus
    expand(SearchState state, SearchTransitionSink& sink, WorkContext& context) override {
        class ReverseSink final : public SearchArcSink {
        public:
            ReverseSink(SearchState target, SearchTransitionSink& sink) noexcept
                : target_(target), sink_(sink) {}
            bool offer(const SearchArc& arc) override {
                if (stopped_ || arc.target != target_) {
                    invalid = true;
                    stopped_ = true;
                    return false;
                }
                stopped_ = !sink_.offer({arc.from, arc.action, arc.cost, arc.priority});
                return !stopped_;
            }
            bool invalid{};

        private:
            SearchState target_;
            SearchTransitionSink& sink_;
            bool stopped_{};
        } reverse(state, sink);
        const auto status = graph_.arcs(state, SearchAdjacency::incoming, reverse, context);
        return reverse.invalid ? SearchSourceStatus::invalid : status;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return graph_.exhaustionStatus();
    }

private:
    const RevisableSearchGraph& graph_;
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
    std::shared_ptr<detail::QuotaResource> memory;
    try {
        const auto require = [](bool condition, SearchStatus failure) {
            if (!condition)
                throw failure;
        };
        require(work.consume(1), SearchStatus::workLimit);
        const auto revision = graph.revision();
        require(revision.identity && revision.revision, SearchStatus::invalidSource);
        memory = std::allocate_shared<detail::QuotaResource>(
            std::pmr::polymorphic_allocator<detail::QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        auto data = std::allocate_shared<Storage>(
            detail::SharedResourceAllocator<Storage>(memory), revision, destination, *memory);
        IncomingSpace reverse(graph);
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
        result.statistics.quotaControlBytes = sizeof(detail::QuotaResource);
        if (memory->exhausted() && !work.exhausted())
            result.status = SearchStatus::memoryLimit;
    }
    result.statistics.work = work.used() - before;
    if (result.status != SearchStatus::found)
        result.field.reset();
    return result;
}
} // namespace rgn

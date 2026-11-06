// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>

namespace rgn {
struct DestinationStep {
    SearchState target;
    SearchAction action;
};
struct DestinationLookup {
    SearchStatus status;
    // Found with no step means the destination itself.
    std::optional<DestinationStep> step;
};
struct DestinationFieldStatistics {
    SearchStatistics traversal;
    std::uint64_t work{};
    std::size_t states{}, residentBytes{}, peakBytes{}, quotaControlBytes{};
};
struct DestinationFieldBuild;
namespace search_detail {
struct DestinationStorage;
}

class DestinationField {
public:
    SourceRevision revision() const noexcept;
    SearchState destination() const noexcept;
    std::size_t size() const noexcept;
    // A complete field can distinguish a missing route from its root.
    DestinationLookup lookup(SearchState, SourceRevision expected, WorkBudget&) const noexcept;

private:
    friend DestinationFieldBuild buildDestinationField(const RevisableSearchGraph&,
                                                       SearchState,
                                                       SearchLimits,
                                                       WorkBudget&,
                                                       std::pmr::memory_resource&);
    explicit DestinationField(std::shared_ptr<const search_detail::DestinationStorage> data)
        : data_(std::move(data)) {}
    std::shared_ptr<const search_detail::DestinationStorage> data_;
};
struct DestinationFieldBuild {
    SearchStatus status;
    std::optional<DestinationField> field;
    DestinationFieldStatistics statistics;
};

// Reverse traversal of ORIGINAL incoming arcs on one immutable graph view.
// Publish only on complete exhaustion; budgets include search and output
// together. The result shares a compact table and retains no graph reference.
// The PMR upstream outlives every copy. Separate work grants for readers.
[[nodiscard]] DestinationFieldBuild buildDestinationField(const RevisableSearchGraph&,
                                                          SearchState destination,
                                                          SearchLimits,
                                                          WorkBudget&,
                                                          std::pmr::memory_resource&);
} // namespace rgn

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>

namespace rgn {
struct DestinationCandidate {
    std::uint64_t id; // Unique in this request. Multiple candidates may share a state.
    SearchState state;
    bool allowed;
    double terminalCost; // Finite, nonnegative, in the units of the graph objective.
};
enum class DestinationEligibility {
    reachable,
    excluded,
    absent,
    unreachable
};
struct DestinationCosts {
    double route, total; // Rounded once, after exact search and ranking.
};
struct DestinationRank {
    DestinationCandidate candidate;
    DestinationEligibility eligibility;
    std::optional<DestinationCosts> costs;
};
struct DestinationRankingReport {
    SourceRevision revision;
    SearchStatus status;
    SearchStatistics traversal;
    std::uint64_t work{};    // Additional cumulative credits used by the entire ranking.
    std::size_t peakBytes{}; // Shared PMR peak. Excludes caller buffers and fixed controls.
};

// Forward, read-only classification on one graph revision. With a
// MovementSearchGraph the arcs already enforce physical feasibility.
// Bind the candidate observations to expectedRevision. 'found' publishes a
// complete classification even when no destination is reachable. Reachable
// results lead, in exact total-cost then ID order; the rest are ordered by ID.
// Output must have at least candidates.size() entries. A short output span,
// duplicate ID or invalid observation returns invalidSource. On any refusal the
// entire caller buffer stays untouched. No model/session ownership is transferred.
[[nodiscard]] DestinationRankingReport rankDestinations(const RevisableSearchGraph&,
                                                        SourceRevision expectedRevision,
                                                        SearchState start,
                                                        std::span<const DestinationCandidate>,
                                                        std::span<DestinationRank>,
                                                        SearchLimits,
                                                        WorkBudget&,
                                                        std::pmr::memory_resource&);
} // namespace rgn

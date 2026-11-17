// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/destination_ranking.h>
#include "../source_status.h"
#include "detail/best_first.h"
#include "detail/graph_space.h"
#include <algorithm>
#include <cmath>

namespace rgn {
namespace {
using search_detail::queryStatus;

struct RankedCandidate {
    DestinationRank rank;
    detail::BinaryCost score;
};

void require(bool condition, SearchStatus status) {
    if (!condition)
        throw status;
}

class CandidateDistances final : public search_detail::DistanceVisitor {
public:
    CandidateDistances(std::span<RankedCandidate> candidates, std::size_t pending) noexcept
        : candidates_(candidates), pending_(pending) {}

    SearchStatus
    settle(SearchState state, const detail::BinaryCost& distance, WorkContext& context) override {
        // Sorted state IDs make a settlement O(log C) charged comparisons for
        // C candidates, plus O(M) candidate visits for this state's M matches.
        // Dijkstra settles a state once even over zero-cost arcs. The matching
        // scan thus touches O(C) entries in total. Storage is O(C) plus any
        // wide exact coefficients (O(C*L) words, L bounded by BinaryCost).
        // Graph traversal, host physics and allocator costs are separate.
        std::size_t first{}, last = candidates_.size();
        while (first < last) {
            if (!context.work.consume(1))
                return SearchStatus::workLimit;
            const auto middle = first + (last - first) / 2;
            if (candidates_[middle].rank.candidate.state.value < state.value)
                first = middle + 1;
            else
                last = middle;
        }
        for (auto& candidate : candidates_.subspan(first)) {
            if (!context.work.consume(1))
                return SearchStatus::workLimit;
            auto& rank = candidate.rank;
            if (rank.candidate.state != state)
                break;
            if (rank.eligibility != DestinationEligibility::unreachable)
                continue;
            const auto score = detail::BinaryCost::sum(
                distance, detail::BinaryCost(rank.candidate.terminalCost), context.memory);
            if (!score)
                return SearchStatus::numericRange;
            candidate.score = *score;
            rank.eligibility = DestinationEligibility::reachable;
            rank.costs = DestinationCosts{distance.rounded(), score->rounded()};
            if (--pending_ == 0)
                return SearchStatus::found;
        }
        return SearchStatus::inProgress;
    }

private:
    std::span<RankedCandidate> candidates_;
    std::size_t pending_;
};
} // namespace

DestinationRankingReport rankDestinations(const RevisableSearchGraph& graph,
                                          SourceRevision expected,
                                          SearchState start,
                                          std::span<const DestinationCandidate> candidates,
                                          std::span<DestinationRank> output,
                                          SearchLimits limits,
                                          WorkBudget& work,
                                          std::pmr::memory_resource& upstream) {
    const auto before = work.used();
    DestinationRankingReport report{expected, SearchStatus::invalidSource, {}};
    QuotaResource memory(limits.maximumBytes, upstream);
    WorkContext context{work, memory};
    const auto healthy = [&] {
        require(!work.exhausted(), SearchStatus::workLimit);
        require(!memory.exhausted(), SearchStatus::memoryLimit);
        require(!memory.allocationFailed(), SearchStatus::allocationFailure);
        require(graph.revision() == expected, SearchStatus::stale);
    };
    const auto present = [&](SearchState state) {
        require(work.consume(1), SearchStatus::workLimit);
        const auto presence = graph.presence(state, context);
        healthy();
        require(presence.status == SearchSourceStatus::ready, queryStatus(presence.status));
        return presence.present;
    };
    try {
        require(expected.identity && expected.revision && output.size() >= candidates.size(),
                SearchStatus::invalidSource);
        healthy();
        require(work.consume(candidates.size()), SearchStatus::workLimit);
        std::pmr::vector<RankedCandidate> ranking(&memory);
        ranking.reserve(candidates.size());
        for (const auto& candidate : candidates) {
            require(std::isfinite(candidate.terminalCost) && candidate.terminalCost >= 0,
                    SearchStatus::invalidSource);
            const auto eligibility = !candidate.allowed   ? DestinationEligibility::excluded
                                     : candidate.anchored ? DestinationEligibility::unreachable
                                                          : DestinationEligibility::absent;
            ranking.push_back({{candidate, eligibility, {}}, {}});
        }
        // In-place sorting keeps preparation and publication O(C log C)
        // charged comparisons, with O(log C) sort stack and one O(C) PMR
        // buffer. Exact cost comparisons can inspect O(L) coefficient words.
        const auto sortBy = [&](auto compare) {
            std::sort(ranking.begin(), ranking.end(), [&](const auto& first, const auto& second) {
                require(work.consume(1), SearchStatus::workLimit);
                return compare(first, second);
            });
        };
        const auto byId = [](const auto& first, const auto& second) {
            return first.rank.candidate.id < second.rank.candidate.id;
        };
        sortBy(byId);
        require(work.consume(ranking.size()), SearchStatus::workLimit);
        const auto duplicate = std::adjacent_find(
            ranking.begin(), ranking.end(), [](const auto& first, const auto& second) {
                return first.rank.candidate.id == second.rank.candidate.id;
            });
        require(duplicate == ranking.end(), SearchStatus::invalidSource);
        sortBy([](const auto& first, const auto& second) {
            return first.rank.candidate.state.value < second.rank.candidate.state.value;
        });

        std::optional<SearchState> lastObserved;
        bool lastPresent{};
        std::size_t pending{};
        require(work.consume(ranking.size()), SearchStatus::workLimit);
        for (auto& item : ranking) {
            auto& rank = item.rank;
            if (rank.eligibility != DestinationEligibility::unreachable)
                continue;
            if (lastObserved != rank.candidate.state) {
                lastObserved = rank.candidate.state;
                lastPresent = present(*lastObserved);
            }
            if (lastPresent)
                ++pending;
            else
                rank.eligibility = DestinationEligibility::absent;
        }
        if (pending != 0) {
            search_detail::GraphSpace outgoing(graph, SearchAdjacency::outgoing);
            CandidateDistances visitor(ranking, pending);
            const auto traversal =
                search_detail::visitDijkstra(outgoing, start, work, limits, memory, visitor);
            report.traversal = traversal.statistics;
            require(traversal.status == SearchStatus::found
                        || traversal.status == SearchStatus::noPath,
                    traversal.status);
        } else {
            require(present(start), SearchStatus::invalidSource);
        }

        sortBy([&](const auto& first, const auto& second) {
            // Non-reachable entries have the internal infinity sentinel.
            const auto order = first.score <=> second.score;
            return order == 0 ? byId(first, second) : order < 0;
        });
        require(work.consume(ranking.size()), SearchStatus::workLimit);
        healthy();
        std::transform(ranking.begin(), ranking.end(), output.begin(), [](const auto& candidate) {
            return candidate.rank;
        });
        report.status = SearchStatus::found;
    } catch (SearchStatus status) {
        report.status = status;
    } catch (const std::bad_alloc&) {
        report.status =
            memory.exhausted() ? SearchStatus::memoryLimit : SearchStatus::allocationFailure;
    } catch (...) {
        report.status = SearchStatus::callbackFailure;
    }
    if (work.exhausted())
        report.status = SearchStatus::workLimit;
    report.work = work.used() - before;
    report.peakBytes = memory.peak();
    return report;
}
} // namespace rgn

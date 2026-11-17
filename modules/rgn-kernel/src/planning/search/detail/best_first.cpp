// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "best_first.h"
#include "../../source_status.h"
#include <rgn/support/quota_resource.h>
#include "../../../support/binary_cost.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace rgn::search_detail {
namespace {
struct Record {
    detail::BinaryCost cost;
    std::optional<SearchState> parent;
    std::optional<SearchAction> action;
    bool goal;
};
struct Entry {
    SearchState state;
    detail::BinaryCost cost, score;
    int priority;
    std::uint64_t sequence;
};
struct Later {
    bool operator()(const Entry& a, const Entry& b) const noexcept {
        if (a.score != b.score)
            return a.score > b.score;
        if (a.priority != b.priority)
            return a.priority < b.priority;
        return a.sequence > b.sequence;
    }
};
// One static-search owner for A* and Dijkstra: share all resource, callback and
// result guards rather than a second copy of the solver. Ranking is fixed for
// the lifetime of the query; no host option can silently switch it mid-search.
class BestFirst final : public SearchQuery, private SearchTransitionSink {
public:
    BestFirst(SearchRanking ranking,
              SearchSpace& source,
              SearchState start,
              WorkBudget& work,
              SearchLimits limits,
              std::pmr::memory_resource& upstream,
              QuotaResource* sharedMemory = nullptr)
        : ranking_(ranking), source_(source), start_(start), work_(work), limits_(limits),
          localMemory_(limits.maximumBytes, upstream),
          memory_(sharedMemory ? *sharedMemory : localMemory_), records_(&memory_),
          frontier_(&memory_), scratch_(&memory_) {
        result_.revision = source_.revision();
    }
    SearchReport report() const noexcept override {
        auto result = result_;
        result.statistics.work = work_.used();
        result.statistics.states = records_.size();
        result.statistics.queued = frontier_.size();
        result.statistics.residentBytes = memory_.resident();
        result.statistics.peakBytes = memory_.peak();
        result.statistics.controlBytes = sizeof(BestFirst);
        return result;
    }
    void cancel() noexcept override {
        fail(SearchStatus::cancelled);
    }
    SearchReport advance(std::uint64_t maximumExpansions) override {
        return advanceWith(maximumExpansions, nullptr);
    }
    SearchReport visit(DistanceVisitor& visitor) {
        return advanceWith(std::numeric_limits<std::uint64_t>::max(), &visitor);
    }

private:
    template <class Visitor>
    SearchReport advanceWith(std::uint64_t maximumExpansions, Visitor visitor) {
        if (busy_) {
            fail(SearchStatus::invalidSource);
            return report();
        }
        if (result_.status != SearchStatus::inProgress || maximumExpansions == 0)
            return report();
        busy_ = true;
        struct Leave {
            bool& busy;
            ~Leave() {
                busy = false;
            }
        } leave{busy_};
        try {
            if (!healthy())
                return report();
            if (!initialized_) {
                initialized_ = true;
                if (!relax(start_, 0, std::nullopt, std::nullopt, 0))
                    return report();
            }
            std::uint64_t expanded{};
            while (expanded < maximumExpansions && healthy()) {
                if (frontier_.empty()) {
                    exhausted();
                    break;
                }
                if (!charge())
                    break;
                std::pop_heap(frontier_.begin(), frontier_.end(), Later{});
                const auto next = frontier_.back();
                frontier_.pop_back();
                const auto current = records_.find(next.state.value);
                assert(current != records_.end());
                // Lazy invalidation instead of a linear decrease-key scan. With
                // N retained states and Q queue entries: heap adjustment is
                // O(log Q). Vector insertion has amortized O(1) growth, but an
                // individual reallocation copies O(Q) entries. Stale detection
                // is expected O(1), worst O(N) unordered-map lookup.
                // Auxiliary retained queue is O(Q), not O(distinct states): old
                // entries count against BOTH entry and live-byte limits. Hash,
                // callbacks, allocations and reclamation costs are separate.
                // Reopening an improved state preserves admissible-A* behavior;
                // no asymptotic speedup over other heap implementations is claimed.
                if (next.cost != current->second.cost) {
                    ++result_.statistics.staleEntries;
                    continue;
                }
                // Dijkstra's non-stale extraction fixes the exact distance.
                // The regular A*/Dijkstra query compiles without this branch.
                if constexpr (!std::is_same_v<Visitor, std::nullptr_t>) {
                    WorkContext context{work_, memory_};
                    const auto status = visitor->settle(next.state, next.cost, context);
                    if (!healthy())
                        break;
                    if (status != SearchStatus::inProgress) {
                        fail(status);
                        break;
                    }
                }
                if (current->second.goal) {
                    finish(next.state);
                    break;
                }
                scratch_.clear();
                if (!charge())
                    break;
                ++result_.statistics.sourceCalls;
                ++result_.statistics.expansions;
                ++expanded;
                collecting_ = true;
                WorkContext context{work_, memory_};
                const auto status = source_.expand(next.state, *this, context);
                collecting_ = false;
                if (!accept(status))
                    break;
                // Collect first, then inspect successors: no nested source
                // callbacks. For outdegree D, scratch is O(D) time/storage and
                // charged to the same byte/work quotas; capacity is retained
                // between expansions. Source computation is not included in D.
                for (const auto& transition : scratch_) {
                    const auto cost = detail::BinaryCost::sum(
                        next.cost, detail::BinaryCost(transition.cost), memory_);
                    if (!cost) {
                        fail(SearchStatus::numericRange);
                        break;
                    }
                    if (!relax(transition.target,
                               *cost,
                               next.state,
                               transition.action,
                               transition.priority))
                        break;
                }
                scratch_.clear();
            }
            if (healthy() && frontier_.empty()) {
                exhausted();
            }
        } catch (const std::bad_alloc&) {
            collecting_ = false;
            fail(memory_.exhausted() ? SearchStatus::memoryLimit : SearchStatus::allocationFailure);
        } catch (...) {
            collecting_ = false;
            fail(SearchStatus::callbackFailure);
        }
        return report();
    }

public:
    SearchCopyStatus copyPath(std::span<SearchPathStep> output) noexcept override {
        if (result_.status != SearchStatus::found)
            return SearchCopyStatus::notReady;
        if (source_.revision() != result_.revision) {
            fail(SearchStatus::stale);
            return SearchCopyStatus::stale;
        }
        if (output.size() < result_.pathSize)
            return SearchCopyStatus::bufferTooSmall;
        if (!work_.consume(result_.pathSize))
            return SearchCopyStatus::workLimit;
        auto state = goal_;
        auto position = result_.pathSize;
        // O(L) expected map lookups for L path steps, O(1) auxiliary storage.
        // The chain was checked before found and cannot mutate afterwards.
        // Caller owns output; no reverse vector, allocation, domain callback or hidden
        // output credit is needed. Hash worst case is O(L*N) for N records.
        while (position) {
            const auto found = records_.find(state.value);
            assert(found != records_.end());
            const auto& record = found->second;
            output[--position] = {state, record.action, record.cost.rounded()};
            if (record.parent)
                state = *record.parent;
        }
        return SearchCopyStatus::copied;
    }
    SearchReport exportParents(std::pmr::vector<DestinationEntry>& output) {
        auto result = advance(std::numeric_limits<std::uint64_t>::max());
        if (result.status != SearchStatus::noPath)
            return result;
        // V reached states, O(V) export and compact output. A Dijkstra
        // parent was settled before the state, even over zero-cost arcs.
        // The enclosing builder charges both buffers under its live quota.
        const auto count = records_.size() - 1;
        if (!work_.consume(count)) {
            result.status = SearchStatus::workLimit;
            return result;
        }
        output.reserve(count);
        for (const auto& [state, record] : records_)
            if (record.parent)
                output.push_back({{state}, {*record.parent, *record.action}});
        return result;
    }

private:
    void exhausted() noexcept {
        // O(1) charged metadata, no retained/temporary storage. Only at complete
        // frontier exhaustion, so unknown data elsewhere cannot abort a known
        // found path. Source metadata itself must be constant/non-throwing.
        if (!charge())
            return;
        ++result_.statistics.sourceCalls;
        if (accept(source_.exhaustionStatus()))
            fail(SearchStatus::noPath);
    }
    void fail(SearchStatus status) noexcept {
        if (result_.status == SearchStatus::inProgress || result_.status == SearchStatus::found) {
            result_.status = status;
            result_.pathSize = 0;
            result_.cost = 0;
        }
    }
    bool healthy() noexcept {
        if (result_.status != SearchStatus::inProgress)
            return false;
        if (work_.exhausted())
            fail(SearchStatus::workLimit);
        else if (memory_.exhausted())
            fail(SearchStatus::memoryLimit);
        else if (memory_.allocationFailed())
            fail(SearchStatus::allocationFailure);
        else if (source_.revision() != result_.revision)
            fail(SearchStatus::stale);
        return result_.status == SearchStatus::inProgress;
    }
    bool charge() noexcept {
        if (!healthy())
            return false;
        if (!work_.consume(1)) {
            fail(SearchStatus::workLimit);
            return false;
        }
        return true;
    }
    bool accept(SearchSourceStatus status) noexcept {
        if (!healthy())
            return false;
        if (status == SearchSourceStatus::ready)
            return true;
        fail(queryStatus(status));
        return false;
    }
    bool offer(const SearchTransition& transition) override {
        if (!collecting_) {
            fail(SearchStatus::invalidSource);
            return false;
        }
        if (!charge())
            return false;
        ++result_.statistics.generated;
        if (!std::isfinite(transition.cost) || transition.cost < 0) {
            fail(SearchStatus::invalidSource);
            return false;
        }
        scratch_.push_back(transition);
        return true;
    }
    bool relax(SearchState state,
               detail::BinaryCost cost,
               std::optional<SearchState> parent,
               std::optional<SearchAction> action,
               int priority) {
        if (!charge())
            return false;
        const auto previous = records_.find(state.value);
        if (previous != records_.end() && cost >= previous->second.cost)
            return true;
        if (previous == records_.end() && records_.size() >= limits_.maximumStates) {
            fail(SearchStatus::stateLimit);
            return false;
        }
        if (frontier_.size() >= limits_.maximumQueuedEntries) {
            fail(SearchStatus::frontierLimit);
            return false;
        }
        if (sequence_ == std::numeric_limits<std::uint64_t>::max()) {
            fail(SearchStatus::numericRange);
            return false;
        }
        if (!charge())
            return false;
        ++result_.statistics.sourceCalls;
        WorkContext context{work_, memory_};
        const auto evaluation = source_.evaluate(state, context);
        if (!accept(evaluation.status))
            return false;
        if (!std::isfinite(evaluation.heuristic) || evaluation.heuristic < 0
            || (evaluation.goal && evaluation.heuristic != 0)) {
            fail(SearchStatus::invalidSource);
            return false;
        }
        // The selected strategy owns its ranking calculation. Owner state,
        // numeric source checks and all work/resource guards remain common.
        const auto score = ranking_(cost, evaluation.heuristic, memory_);
        if (!score) {
            fail(SearchStatus::numericRange);
            return false;
        }
        records_.insert_or_assign(state.value, Record{cost, parent, action, evaluation.goal});
        frontier_.push_back({state, cost, *score, priority, sequence_++});
        std::push_heap(frontier_.begin(), frontier_.end(), Later{});
        return true;
    }
    void finish(SearchState state) noexcept {
        auto current = state;
        std::size_t count{};
        while (true) {
            if (!charge())
                return;
            const auto found = records_.find(current.value);
            if (found == records_.end() || ++count > records_.size()) {
                fail(SearchStatus::invalidSource);
                return;
            }
            if (!found->second.parent)
                break;
            current = *found->second.parent;
        }
        goal_ = state;
        result_.pathSize = count;
        result_.cost = records_.find(state.value)->second.cost.rounded();
        result_.status = SearchStatus::found;
    }
    const SearchRanking ranking_;
    SearchSpace& source_;
    SearchState start_;
    WorkBudget& work_;
    SearchLimits limits_;
    QuotaResource localMemory_;
    QuotaResource& memory_;
    std::pmr::unordered_map<std::uint64_t, Record> records_;
    std::pmr::vector<Entry> frontier_;
    std::pmr::vector<SearchTransition> scratch_;
    SearchReport result_{};
    SearchState goal_{};
    std::uint64_t sequence_{};
    bool initialized_{}, busy_{}, collecting_{};
};
} // namespace
std::unique_ptr<SearchQuery> makeBestFirst(SearchRanking ranking,
                                           SearchSpace& source,
                                           SearchState start,
                                           WorkBudget& work,
                                           SearchLimits limits,
                                           std::pmr::memory_resource& upstream) {
    assert(ranking);
    return std::make_unique<BestFirst>(ranking, source, start, work, limits, upstream);
}
SearchReport exhaustBestFirst(SearchRanking ranking,
                              SearchSpace& source,
                              SearchState root,
                              WorkBudget& work,
                              SearchLimits limits,
                              std::pmr::memory_resource& upstream,
                              std::pmr::vector<DestinationEntry>& output) {
    BestFirst search(ranking, source, root, work, limits, upstream);
    return search.exportParents(output);
}
SearchReport visitBestFirst(SearchRanking ranking,
                            SearchSpace& source,
                            SearchState start,
                            WorkBudget& work,
                            SearchLimits limits,
                            QuotaResource& memory,
                            DistanceVisitor& visitor) {
    BestFirst search(ranking, source, start, work, limits, memory, &memory);
    return search.visit(visitor);
}
} // namespace rgn::search_detail

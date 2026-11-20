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
    bool goal, closed{};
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
              QuotaResource* sharedMemory = nullptr,
              ShortcutPolicy shortcut = {})
        : ranking_(ranking), shortcut_(shortcut), source_(source), start_(start), work_(work),
          limits_(limits), localMemory_(limits.maximumBytes, upstream),
          memory_(sharedMemory ? *sharedMemory : localMemory_), records_(&memory_),
          frontier_(&memory_), scratch_(&memory_) {
        result_.revision = source_.revision();
        if (shortcut_.relax && (!shortcut_.source || !shortcut_.source->supportsShortcuts()))
            result_.status = SearchStatus::unsupported;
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
        prefixAllowed_ = false;
        prefix_ = {};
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
            prefixAllowed_ = false;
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
                const auto parent = current->second.parent;
                if (shortcut_.relax)
                    current->second.closed = true;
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
                if (status == SearchSourceStatus::missingData
                    && source_.skipIncompleteExpansions()) {
                    if (!healthy())
                        break;
                    // O(1) retained flag, reuse the existing O(D) adjacency
                    // buffer. The source did not commit this expansion, so
                    // no provisional arc or action can reach the parent table.
                    result_.incompleteCoverage = true;
                    scratch_.clear();
                    continue;
                }
                if (!accept(status))
                    break;
                // Collect first, then inspect successors: no nested source
                // callbacks. For outdegree D, scratch is O(D) time/storage and
                // charged to the same byte/work quotas; capacity is retained
                // between expansions. Source computation is not included in D.
                for (auto row = scratch_.cbegin(); row != scratch_.cend();) {
                    const auto* best = &*row++;
                    if (shortcut_.relax) {
                        // Volume groups model/duration alternatives per target.
                        // Reduce each consecutive group in one O(D) pass, O(1)
                        // scratch over the already charged rows. This avoids
                        // repeating the same directed validation per ordinary
                        // choice. Nonconsecutive groups remain valid.
                        while (row != scratch_.cend() && row->target == best->target) {
                            if (row->cost < best->cost)
                                best = &*row;
                            ++row;
                        }
                        const auto target = records_.find(best->target.value);
                        if (target != records_.end() && target->second.closed)
                            continue;
                    }
                    const auto& transition = *best;
                    auto cost = detail::BinaryCost::sum(
                        next.cost, detail::BinaryCost(transition.cost), memory_);
                    if (!cost) {
                        fail(SearchStatus::numericRange);
                        break;
                    }
                    Relaxation candidate{
                        std::move(*cost), next.state, transition.action, transition.priority};
                    if (shortcut_.relax && parent) {
                        if (!charge())
                            break;
                        const auto ancestor = records_.find(parent->value);
                        assert(ancestor != records_.end() && ancestor->second.closed);
                        ++result_.statistics.sourceCalls;
                        if (!accept(shortcut_.relax(*shortcut_.source,
                                                    {*parent, ancestor->second.cost},
                                                    transition.target,
                                                    context,
                                                    candidate)))
                            break;
                    }
                    if (!relax(transition.target,
                               std::move(candidate.cost),
                               candidate.parent,
                               candidate.action,
                               candidate.priority))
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
        return writePath(goal_, result_.pathSize, output);
    }
    SearchPrefixPath selectPrefix(SearchPrefixSelector& selector) override {
        if (busy_) {
            prefixAllowed_ = false;
            return {SearchSourceStatus::invalid};
        }
        prefix_ = {};
        if (!prefixAllowed_)
            return {SearchSourceStatus::unsupported};
        busy_ = true;
        struct Leave {
            bool& busy;
            ~Leave() {
                busy = false;
            }
        } leave{busy_};
        try {
            const auto status = prefixHealth();
            if (status != SearchSourceStatus::ready)
                return {status};
            // For N existing records, O(N) charged traversal and O(1)
            // retained control. No second search or table. Policy/allocator and
            // selected parent-chain costs are separate. Save exact cost by
            // reference only while the immutable reached table is live.
            WorkContext context{work_, memory_};
            double best{};
            std::optional<SearchState> terminal;
            const detail::BinaryCost* cost = nullptr;
            for (const auto& [id, record] : records_) {
                if (!work_.consume(1))
                    return {SearchSourceStatus::workLimit};
                if (!record.parent)
                    continue;
                const auto score = selector.score({id}, context);
                if (const auto current = prefixHealth(); current != SearchSourceStatus::ready)
                    return {current};
                if (score.status != SearchSourceStatus::ready)
                    return {score.status};
                if (!score.remaining)
                    continue;
                const auto distance = *score.remaining;
                if (!std::isfinite(distance) || distance < 0)
                    return {SearchSourceStatus::invalid};
                if (terminal
                    && (distance > best
                        || (distance == best
                            && (record.cost > *cost
                                || (record.cost == *cost && id >= terminal->value)))))
                    continue;
                const auto admission = selector.admit({id}, context);
                if (const auto current = prefixHealth(); current != SearchSourceStatus::ready)
                    return {current};
                if (admission.status != SearchSourceStatus::ready)
                    return {admission.status};
                if (admission.accepted) {
                    terminal = SearchState{id};
                    best = distance;
                    cost = &record.cost;
                }
            }
            if (!terminal)
                return {SearchSourceStatus::ready};
            const auto size = pathLength(*terminal, [&] { return work_.consume(1); });
            if (const auto current = prefixHealth(); current != SearchSourceStatus::ready)
                return {current};
            if (size == 0)
                return {SearchSourceStatus::invalid};
            prefix_ = {SearchSourceStatus::ready, terminal, size, cost->rounded()};
            return prefix_;
        } catch (const std::bad_alloc&) {
            const auto status = prefixHealth();
            return {status == SearchSourceStatus::ready ? SearchSourceStatus::allocationFailure
                                                        : status};
        } catch (...) {
            const auto status = prefixHealth();
            return {status == SearchSourceStatus::ready ? SearchSourceStatus::callbackFailure
                                                        : status};
        }
    }
    SearchCopyStatus copyPrefix(std::span<SearchPathStep> output) noexcept override {
        if (busy_) {
            prefixAllowed_ = false;
            return SearchCopyStatus::notReady;
        }
        if (!prefixAllowed_ || !prefix_.terminal)
            return SearchCopyStatus::notReady;
        if (source_.revision() != result_.revision) {
            prefix_ = {};
            return SearchCopyStatus::stale;
        }
        return writePath(*prefix_.terminal, prefix_.pathSize, output);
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
    SearchCopyStatus
    writePath(SearchState state, std::size_t size, std::span<SearchPathStep> output) noexcept {
        if (output.size() < size)
            return SearchCopyStatus::bufferTooSmall;
        if (!work_.consume(size))
            return SearchCopyStatus::workLimit;
        // O(L) expected map lookups for L path steps, O(1) auxiliary storage.
        // The chain was checked before found and cannot mutate afterwards.
        // Caller owns output; no reverse vector, allocation, domain callback or hidden
        // output credit is needed. Hash worst case is O(L*N) for N records.
        while (size) {
            const auto found = records_.find(state.value);
            assert(found != records_.end());
            const auto& record = found->second;
            output[--size] = {state, record.action, record.cost.rounded()};
            if (record.parent)
                state = *record.parent;
        }
        return SearchCopyStatus::copied;
    }
    SearchSourceStatus prefixHealth() const noexcept {
        if (!prefixAllowed_)
            return SearchSourceStatus::invalid;
        if (work_.exhausted())
            return SearchSourceStatus::workLimit;
        if (memory_.exhausted())
            return SearchSourceStatus::memoryLimit;
        if (memory_.allocationFailed())
            return SearchSourceStatus::allocationFailure;
        return source_.revision() == result_.revision ? SearchSourceStatus::ready
                                                      : SearchSourceStatus::stale;
    }
    void exhausted() noexcept {
        // O(1) charged metadata, no retained/temporary storage. Only at complete
        // frontier exhaustion, so unknown data elsewhere cannot abort a known
        // found path. Source metadata itself must be constant/non-throwing.
        if (!charge())
            return;
        ++result_.statistics.sourceCalls;
        const auto status = source_.exhaustionStatus();
        if (accept(status))
            fail(result_.incompleteCoverage ? SearchStatus::missingData : SearchStatus::noPath);
        prefixAllowed_ =
            result_.status == SearchStatus::noPath || result_.status == SearchStatus::missingData;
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
        if (previous != records_.end()
            && (previous->second.closed || cost >= previous->second.cost))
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
        if (evaluation.status == SearchSourceStatus::missingData && parent
            && previous == records_.end() && source_.skipIncompleteExpansions()) {
            if (!healthy())
                return false;
            result_.incompleteCoverage = true;
            return true;
        }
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
    template <class Charge>
    std::size_t pathLength(SearchState current, Charge&& chargeStep) const noexcept {
        std::size_t count{};
        while (true) {
            if (!chargeStep())
                return 0;
            const auto found = records_.find(current.value);
            if (found == records_.end() || ++count > records_.size())
                return 0;
            if (!found->second.parent)
                return count;
            current = *found->second.parent;
        }
    }
    void finish(SearchState state) noexcept {
        const auto count = pathLength(state, [&] { return charge(); });
        if (count == 0) {
            fail(SearchStatus::invalidSource);
            return;
        }
        goal_ = state;
        result_.pathSize = count;
        result_.cost = records_.find(state.value)->second.cost.rounded();
        result_.status = SearchStatus::found;
    }
    const SearchRanking ranking_;
    const ShortcutPolicy shortcut_;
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
    SearchPrefixPath prefix_{};
    SearchState goal_{};
    std::uint64_t sequence_{};
    bool initialized_{}, busy_{}, collecting_{}, prefixAllowed_{};
};
} // namespace
std::unique_ptr<SearchQuery> makeBestFirst(SearchRanking ranking,
                                           SearchSpace& source,
                                           SearchState start,
                                           WorkBudget& work,
                                           SearchLimits limits,
                                           std::pmr::memory_resource& upstream,
                                           ShortcutPolicy shortcut) {
    assert(ranking);
    return std::make_unique<BestFirst>(
        ranking, source, start, work, limits, upstream, nullptr, shortcut);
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

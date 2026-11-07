// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/incremental_search.h>
#include "../../source_status.h"
#include "../../../support/quota_resource.h"
#include "../../../support/binary_cost.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace rgn::incremental_detail {
struct Failure {
    SearchStatus status;
};
inline void require(bool value, SearchStatus status) {
    if (!value)
        throw Failure{status};
}
struct Distance {
    // Exact additive cost, then transition count. Strict hop growth makes zero
    // cycles well founded without changing weights or using an epsilon.
    detail::BinaryCost cost;
    std::uint64_t steps{};
    friend bool operator==(Distance, Distance) = default;
    friend bool operator<(Distance a, Distance b) noexcept {
        return a.cost != b.cost ? a.cost < b.cost : a.steps < b.steps;
    }
};
struct Key {
    Distance estimated, actual;
    friend bool operator<(const Key& a, const Key& b) noexcept {
        return a.estimated == b.estimated ? a.actual < b.actual : a.estimated < b.estimated;
    }
};
inline Distance extend(Distance from, double cost, std::pmr::memory_resource& memory) {
    if (!from.cost.finite())
        return {};
    const auto total = detail::BinaryCost::sum(from.cost, detail::BinaryCost(cost), memory);
    require(bool(total) && from.steps < std::numeric_limits<std::uint64_t>::max(),
            SearchStatus::numericRange);
    return {*total, from.steps + 1};
}
struct Parent {
    std::size_t index;
    SearchAction action;
    double cost;
};
struct ConsistentNode {
    SearchState state;
    double bound;
    Distance g, rhs;
    std::optional<Parent> parent;
    Key key;
    int priority{};
    std::optional<std::size_t> position;
};
struct OriginalNode {
    SearchState state;
    Distance g;
    std::optional<Parent> parent;
    Distance key;
    int priority{};
    std::optional<std::size_t> position;
    bool discovered{};
};
static_assert(sizeof(OriginalNode) < sizeof(ConsistentNode));
enum class Family {
    consistent,
    original
};
// Shared owner protocol and indexed workspace only. The concrete final type
// selects algorithm hooks statically; the public session remains polymorphic.
// No extra virtual dispatch, strategy allocation or per-agent reverse graph.
template <class Algorithm, Family family>
class RepairSession : public IncrementalSearchSession {
protected:
    static constexpr bool original = family == Family::original;
    using Node = std::conditional_t<original, OriginalNode, ConsistentNode>;
    struct View {
        const RevisableSearchGraph& graph;
        SourceRevision revision;
        WorkBudget& work;
        detail::QuotaResource& scratch;
        std::uint64_t before, calls{}, generated{};
    };
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    };

public:
    RepairSession(std::shared_ptr<const RevisableSearchGraph> graph,
                  IncrementalSearchRequest request,
                  IncrementalSearchLimits limits,
                  WorkBudget& work,
                  std::pmr::memory_resource& upstream)
        : graph_(std::move(graph)), graphRevision_(graph_->revision()), request_(request),
          limits_(limits), work_(&work), upstream_(upstream),
          memory_(limits.maximumRetainedBytes, upstream), nodes_(&memory_), indices_(&memory_),
          heap_(&memory_) {
        search_.revision = request.revision;
    }
    IncrementalSearchReport report() const noexcept override {
        auto copy = search_;
        copy.statistics.states = nodes_.size();
        copy.statistics.queued = heap_.size();
        copy.statistics.residentBytes = memory_.resident();
        copy.statistics.peakBytes = memory_.peak();
        copy.statistics.controlBytes = sizeof(RepairSession);
        return {copy,
                graphRevision_,
                episode_,
                totalWork_,
                peakScratch_,
                pending_ ? pending_->states().size() - dirty_ : 0};
    }
    void cancel() noexcept override {
        fail(SearchStatus::cancelled);
    }
    IncrementalSearchReport advance(std::uint64_t maximumSteps) override {
        if (busy_) {
            fail(SearchStatus::invalidSource);
            return report();
        }
        if (search_.status != SearchStatus::inProgress || maximumSteps == 0)
            return report();
        busy_ = true;
        Leave leave{busy_};
        detail::QuotaResource scratch(limits_.maximumScratchBytes, upstream_);
        View view{*graph_, graphRevision_, *work_, scratch, work_->used()};
        try {
            health(view);
            if (!initialized_) {
                require(present(request_.initial, view) && present(request_.terminal, view),
                        SearchStatus::invalidSource);
                algorithm().refresh(request_.terminal, view, true);
                algorithm().refresh(request_.initial, view, true);
                algorithm().initialize(view);
                initialized_ = true;
            }
            std::uint64_t steps{};
            while (steps < maximumSteps) {
                health(view);
                if (pending_) {
                    if (dirty_ < pending_->states().size()) {
                        algorithm().refresh(pending_->states()[dirty_], view);
                        ++dirty_;
                        ++steps;
                        continue;
                    }
                    pending_.reset();
                    dirty_ = 0;
                }
                if (anchorDirty_) {
                    algorithm().refresh(request_.initial, view, true);
                    anchorDirty_ = false;
                    ++steps;
                    continue;
                }
                if (!algorithm().step(view))
                    break;
                ++steps;
            }
        } catch (Failure failure) {
            fail(failure.status);
        } catch (const std::bad_alloc&) {
            fail(memory_.exhausted() || scratch.exhausted() ? SearchStatus::memoryLimit
                                                            : SearchStatus::allocationFailure);
        } catch (...) {
            fail(SearchStatus::callbackFailure);
        }
        account(view, true);
        peakScratch_ = std::max(peakScratch_, scratch.peak());
        return report();
    }
    IncrementalSearchUpdate update(std::shared_ptr<const RevisableSearchGraph> next,
                                   const SearchChangeSet& changes,
                                   IncrementalSearchRequest request,
                                   WorkBudget& work) override {
        return replace(std::move(next), changes, request, work);
    }
    IncrementalSearchUpdate reanchor(IncrementalSearchRequest request, WorkBudget& work) override {
        if (!backward())
            return {IncrementalUpdateStatus::requiresRestart, SearchStatus::unsupported, 0};
        return replace(graph_, std::nullopt, request, work);
    }
    IncrementalSearchUpdate refresh(IncrementalSearchRequest request, WorkBudget& work) override {
        if (request.initial != request_.initial)
            return {IncrementalUpdateStatus::invalidUpdate, SearchStatus::invalidSource, 0};
        return replace(graph_, std::nullopt, request, work, true);
    }
    IncrementalSearchUpdate replace(std::shared_ptr<const RevisableSearchGraph> next,
                                    std::optional<SearchChangeSet> changes,
                                    IncrementalSearchRequest request,
                                    WorkBudget& work,
                                    bool sameStart = false) {
        using Status = IncrementalUpdateStatus;
        if (busy_) {
            fail(SearchStatus::invalidSource);
            return {Status::busy, SearchStatus::invalidSource, 0};
        }
        if (search_.status == SearchStatus::inProgress)
            return {Status::busy, SearchStatus::inProgress, 0};
        if (search_.status != SearchStatus::found && search_.status != SearchStatus::noPath)
            return {Status::terminal, search_.status, 0};
        if (graph_->revision() != graphRevision_) {
            fail(SearchStatus::stale);
            return {Status::terminal, SearchStatus::stale, 0};
        }
        if (!next)
            return {Status::invalidUpdate, SearchStatus::invalidSource, 0};
        const auto revision = next->revision();
        if (revision.identity != graphRevision_.identity
            || (!backward() && request.initial != request_.initial)
            || request.terminal != request_.terminal
            || request.revision.identity != request_.revision.identity)
            return {Status::requiresRestart, SearchStatus::unsupported, 0};
        if (request.revision.revision <= request_.revision.revision
            || (changes ? (changes->from() != graphRevision_ || changes->to() != revision
                           || revision.revision <= graphRevision_.revision)
                        : revision != graphRevision_))
            return {Status::invalidUpdate, SearchStatus::invalidSource, 0};
        if (changes && changes->states().size() > limits_.maximumChangedStates)
            return {Status::refused, SearchStatus::stateLimit, 0};
        if (!changes && request.initial == request_.initial && !sameStart)
            return {Status::invalidUpdate, SearchStatus::invalidSource, 0};
        if (episode_ == std::numeric_limits<std::uint64_t>::max())
            return {Status::refused, SearchStatus::numericRange, 0};
        busy_ = true;
        Leave leave{busy_};
        detail::QuotaResource scratch(limits_.maximumScratchBytes, upstream_);
        View view{*next, revision, work, scratch, work.used()};
        auto status = Status::refused;
        auto problem = SearchStatus::invalidSource;
        try {
            charge(view);
            require(present(request.initial, view) && present(request.terminal, view),
                    SearchStatus::invalidSource);
            // K shared dirty IDs: O(K) metadata/callback checks, O(1) extra
            // staging data, no copy of K IDs per session. Callback scratch and
            // allocator costs are separate, bounded by the explicit scratch cap.
            if (changes)
                for (const auto state : changes->states()) {
                    charge(view);
                    if (present(state, view))
                        static_cast<void>(backward() ? heuristic(request.initial, state, view)
                                                     : algorithm().bound(state, view));
                }
            const auto movement = !original && backward() && !sameStart
                                      ? heuristic(request_.initial, request.initial, view)
                                      : 0.;
            if constexpr (!original)
                require(bool(detail::BinaryCost::sum(km_, movement, scratch)),
                        SearchStatus::numericRange);
            health(view);
            // No record copy/rollback log on commit. D* Lite may allocate a wide
            // km under retained quota AFTER metadata adoption; such failure is
            // terminal in the accepted episode, never a rollback/implicit reset.
            // Defer releasing the old snapshot until metadata is consistent;
            // its host-owned destructor can reenter/cancel. Release while busy,
            // then check latched faults before accepting publication. A fault
            // after this point is terminal, never a rollback to the old route.
            auto previous = std::move(graph_);
            graph_ = std::move(next);
            graphRevision_ = revision;
            request_ = request;
            pending_ = changes;
            dirty_ = 0;
            work_ = &work;
            ++episode_;
            search_ = SearchReport{};
            search_.revision = request.revision;
            status = Status::accepted;
            problem = SearchStatus::inProgress;
            if (backward()) {
                if constexpr (!original) {
                    const auto adjusted = detail::BinaryCost::sum(km_, movement, memory_);
                    require(bool(adjusted), SearchStatus::numericRange);
                    km_ = *adjusted;
                }
                anchorDirty_ = true;
            }
            previous.reset();
            health(view);
        } catch (Failure failure) {
            problem = failure.status;
            if (fault_)
                fail(*fault_);
        } catch (const std::bad_alloc&) {
            problem = memory_.exhausted() || scratch.exhausted() ? SearchStatus::memoryLimit
                                                                 : SearchStatus::allocationFailure;
        } catch (...) {
            problem = SearchStatus::callbackFailure;
        }
        if (status == Status::accepted && problem != SearchStatus::inProgress)
            fail(problem);
        const auto used = account(view, status == Status::accepted);
        peakScratch_ = std::max(peakScratch_, scratch.peak());
        if (fault_) {
            fail(*fault_);
            status = Status::terminal;
            problem = *fault_;
        }
        return {status, problem, used};
    }
    SearchCopyStatus copyPath(std::span<SearchPathStep> output) noexcept override {
        if (busy_) {
            fail(SearchStatus::invalidSource);
            return SearchCopyStatus::notReady;
        }
        if (search_.status != SearchStatus::found)
            return SearchCopyStatus::notReady;
        if (graph_->revision() != graphRevision_) {
            fail(SearchStatus::stale);
            return SearchCopyStatus::stale;
        }
        if (output.size() < search_.pathSize)
            return SearchCopyStatus::bufferTooSmall;
        busy_ = true;
        Leave leave{busy_};
        detail::QuotaResource scratch(limits_.maximumScratchBytes, upstream_);
        View view{*graph_, graphRevision_, *work_, scratch, work_->used()};
        auto result = SearchCopyStatus::notReady;
        try {
            health(view);
            require(work_->consume(search_.pathSize), SearchStatus::workLimit);
            health(view);
            if (backward()) {
                // P path steps/L<=33 exact words: O(P*L) time, O(P+L) scratch
                // under the existing cap. Stage before any caller write: a wide
                // prefix allocation failure must not publish a partial path.
                std::pmr::vector<SearchPathStep> path(&scratch);
                path.reserve(search_.pathSize);
                auto current = *find(request_.initial);
                detail::BinaryCost prefix(0);
                std::optional<SearchAction> action;
                while (path.size() < search_.pathSize) {
                    const auto& node = nodes_[current];
                    path.push_back({node.state, action, prefix.rounded()});
                    if (node.parent) {
                        const auto sum =
                            detail::BinaryCost::sum(prefix, node.parent->cost, scratch);
                        require(bool(sum), SearchStatus::numericRange);
                        prefix = *sum;
                        action = node.parent->action;
                        current = node.parent->index;
                    }
                }
                health(view);
                std::copy(path.begin(), path.end(), output.begin());
            } else {
                auto current = *find(request_.terminal);
                auto position = search_.pathSize;
                // O(L) indexed record reads, O(1) scratch for L path steps. The
                // strict hop descent/chain was checked before found. Reserve ALL
                // copy credits before writes; no source callback or reverse buffer.
                while (position) {
                    const auto& node = nodes_[current];
                    output[--position] = {node.state,
                                          node.parent ? std::optional(node.parent->action)
                                                      : std::nullopt,
                                          node.g.cost.rounded()};
                    if (node.parent)
                        current = node.parent->index;
                }
            }
            result = SearchCopyStatus::copied;
        } catch (Failure failure) {
            fail(failure.status);
            if (failure.status == SearchStatus::workLimit)
                result = SearchCopyStatus::workLimit;
        } catch (const std::bad_alloc&) {
            fail(scratch.exhausted() ? SearchStatus::memoryLimit : SearchStatus::allocationFailure);
        } catch (...) {
            fail(SearchStatus::callbackFailure);
        }
        account(view, true);
        peakScratch_ = std::max(peakScratch_, scratch.peak());
        return result;
    }

protected:
    static constexpr bool backward() noexcept {
        return Algorithm::backward;
    }
    Algorithm& algorithm() noexcept {
        return static_cast<Algorithm&>(*this);
    }
    void fail(SearchStatus status) noexcept {
        fault_ = status;
        search_.status = status;
        search_.pathSize = 0;
        search_.cost = 0;
    }
    void health(View& view) const {
        if (fault_)
            throw Failure{*fault_};
        require(!view.work.exhausted(), SearchStatus::workLimit);
        require(!memory_.exhausted() && !view.scratch.exhausted(), SearchStatus::memoryLimit);
        require(!memory_.allocationFailed() && !view.scratch.allocationFailed(),
                SearchStatus::allocationFailure);
        require(graph_->revision() == graphRevision_ && view.graph.revision() == view.revision,
                SearchStatus::stale);
        require(view.work.used() - view.before
                    <= std::numeric_limits<std::uint64_t>::max() - totalWork_,
                SearchStatus::numericRange);
    }
    void charge(View& view) {
        health(view);
        require(view.work.consume(1), SearchStatus::workLimit);
    }
    std::uint64_t account(View& view, bool episode) noexcept {
        const auto used = view.work.used() - view.before;
        if (used > std::numeric_limits<std::uint64_t>::max() - totalWork_) {
            fail(SearchStatus::numericRange);
            return used;
        }
        totalWork_ += used;
        if (episode) {
            search_.statistics.work += used;
            search_.statistics.sourceCalls += view.calls;
            search_.statistics.generated += view.generated;
        }
        return used;
    }
    void accepted(SearchSourceStatus status, View& view) {
        health(view);
        if (status != SearchSourceStatus::ready)
            throw Failure{search_detail::queryStatus(status)};
    }
    bool present(SearchState state, View& view) {
        charge(view);
        ++view.calls;
        WorkContext context{view.work, view.scratch};
        const auto result = view.graph.presence(state, context);
        accepted(result.status, view);
        return result.present;
    }
    std::optional<std::size_t> find(SearchState state) const noexcept {
        const auto item = indices_.find(state.value);
        return item == indices_.end() ? std::nullopt : std::optional(item->second);
    }
    double heuristic(SearchState from, SearchState to, View& view) {
        charge(view);
        ++view.calls;
        WorkContext context{view.work, view.scratch};
        const auto result = view.graph.estimate(from, to, context);
        accepted(result.status, view);
        require(std::isfinite(result.value) && result.value >= 0
                    && (from != to || result.value == 0),
                SearchStatus::invalidSource);
        return result.value;
    }
    void validate(const SearchArc& edge, View& view) {
        charge(view);
        require(present(edge.from, view) && present(edge.target, view),
                SearchStatus::invalidSource);
        const auto first = algorithm().bound(edge.from, view),
                   last = algorithm().bound(edge.target, view);
        // If the comparison's right-hand sum exceeds max, every finite first
        // bound is below it. Do not overflow an otherwise unused comparison.
        if constexpr (!original) {
            const auto sum =
                detail::BinaryCost::sum(edge.cost, backward() ? first : last, view.scratch);
            if (sum)
                require(detail::BinaryCost(backward() ? last : first) <= *sum,
                        SearchStatus::invalidSource);
        }
    }
    std::pmr::vector<SearchArc> arcs(SearchState state, SearchAdjacency direction, View& view) {
        std::pmr::vector<SearchArc> result(&view.scratch);
        if (!present(state, view))
            return result;
        struct Sink final : SearchArcSink {
            RepairSession& owner;
            View& view;
            SearchState state;
            SearchAdjacency direction;
            std::pmr::vector<SearchArc>& output;
            std::optional<SearchStatus> problem;
            Sink(RepairSession& o,
                 View& v,
                 SearchState s,
                 SearchAdjacency d,
                 std::pmr::vector<SearchArc>& out)
                : owner(o), view(v), state(s), direction(d), output(out) {}
            bool offer(const SearchArc& arc) override {
                if (problem)
                    return false;
                try {
                    owner.charge(view);
                    ++view.generated;
                    require((direction == SearchAdjacency::outgoing ? arc.from : arc.target)
                                    == state
                                && std::isfinite(arc.cost) && arc.cost >= 0,
                            SearchStatus::invalidSource);
                    output.push_back(arc);
                    return true;
                } catch (Failure failure) {
                    problem = failure.status;
                } catch (const std::bad_alloc&) {
                    problem = view.scratch.exhausted() ? SearchStatus::memoryLimit
                                                       : SearchStatus::allocationFailure;
                } catch (...) {
                    problem = SearchStatus::callbackFailure;
                }
                return false;
            }
        } sink{*this, view, state, direction, result};
        charge(view);
        ++view.calls;
        WorkContext context{view.work, view.scratch};
        const auto status = view.graph.arcs(state, direction, sink, context);
        health(view);
        if (sink.problem)
            throw Failure{*sink.problem};
        accepted(status, view);
        // D incident arcs: O(D log D) charged sorting/O(D) scratch, no per-agent
        // edge cache or graph-wide reverse index. Duplicate semantic arcs fail.
        // Collect before nested vertex checks: host callbacks are never nested.
        std::sort(result.begin(), result.end(), [&](const SearchArc& a, const SearchArc& b) {
            charge(view);
            if (a.from != b.from)
                return a.from.value < b.from.value;
            if (a.target != b.target)
                return a.target.value < b.target.value;
            return a.action.value < b.action.value;
        });
        for (std::size_t i = 1; i < result.size(); ++i) {
            charge(view);
            const auto& a = result[i - 1];
            const auto& b = result[i];
            require(a.from != b.from || a.target != b.target || a.action != b.action,
                    SearchStatus::invalidSource);
        }
        return result;
    }
    bool before(std::size_t a, std::size_t b) const noexcept {
        const auto& left = nodes_[a];
        const auto& right = nodes_[b];
        if (left.key < right.key)
            return true;
        if (right.key < left.key)
            return false;
        return left.priority != right.priority ? left.priority > right.priority
                                               : left.state.value < right.state.value;
    }
    void swap(std::size_t a, std::size_t b) noexcept {
        std::swap(heap_[a], heap_[b]);
        nodes_[heap_[a]].position = a;
        nodes_[heap_[b]].position = b;
    }
    void fix(std::size_t position, View& view) {
        // Q indexed entries: O(log Q) charged comparisons/swaps, O(1) scratch.
        // Every swap repairs both positions immediately. Vector growth may copy
        // O(Q), included in the retained byte peak; allocator costs are separate.
        charge(view);
        if (position && before(heap_[position], heap_[(position - 1) / 2])) {
            while (position) {
                charge(view);
                const auto parent = (position - 1) / 2;
                if (!before(heap_[position], heap_[parent]))
                    break;
                swap(position, parent);
                position = parent;
            }
        } else {
            while (position < heap_.size() / 2) {
                charge(view);
                const auto left = position * 2 + 1;
                auto best = left;
                if (left + 1 < heap_.size() && before(heap_[left + 1], heap_[left]))
                    best = left + 1;
                if (!before(heap_[best], heap_[position]))
                    break;
                swap(position, best);
                position = best;
            }
        }
    }
    void remove(std::size_t index, View& view) {
        if (!nodes_[index].position)
            return;
        charge(view);
        const auto position = *nodes_[index].position, last = heap_.back();
        heap_.pop_back();
        nodes_[index].position.reset();
        if (position < heap_.size()) {
            heap_[position] = last;
            nodes_[last].position = position;
            fix(position, view);
        }
    }
    void finish(std::size_t goal, View& view) {
        if (!nodes_[goal].g.cost.finite()) {
            charge(view);
            ++view.calls;
            accepted(view.graph.exhaustionStatus(), view);
            search_.status = SearchStatus::noPath;
            return;
        }
        auto current = goal;
        std::size_t length{};
        while (true) {
            charge(view);
            require(++length <= nodes_.size(), SearchStatus::invalidSource);
            const auto& node = nodes_[current];
            if constexpr (original)
                require(node.discovered && !node.position, SearchStatus::invalidSource);
            else
                require(node.g == node.rhs, SearchStatus::invalidSource);
            if (!node.parent) {
                require(node.state == (backward() ? request_.terminal : request_.initial)
                            && node.g == Distance{0, 0},
                        SearchStatus::invalidSource);
                break;
            }
            require(node.parent->index < nodes_.size(), SearchStatus::invalidSource);
            const auto& previous = nodes_[node.parent->index];
            require(detail::BinaryCost::sumEquals(previous.g.cost, node.parent->cost, node.g.cost)
                        && previous.g.steps < node.g.steps && previous.g.steps + 1 == node.g.steps,
                    SearchStatus::invalidSource);
            current = node.parent->index;
        }
        require(nodes_[goal].g.steps == length - 1, SearchStatus::invalidSource);
        search_.status = SearchStatus::found;
        search_.cost = nodes_[goal].g.cost.rounded();
        search_.pathSize = length;
    }
    std::shared_ptr<const RevisableSearchGraph> graph_;
    SourceRevision graphRevision_;
    IncrementalSearchRequest request_;
    IncrementalSearchLimits limits_;
    WorkBudget* work_;
    std::pmr::memory_resource& upstream_;
    detail::QuotaResource memory_;
    std::pmr::vector<Node> nodes_;
    std::pmr::unordered_map<std::uint64_t, std::size_t> indices_;
    std::pmr::vector<std::size_t> heap_;
    SearchReport search_{};
    std::optional<SearchStatus> fault_;
    std::optional<SearchChangeSet> pending_;
    std::size_t dirty_{}, peakScratch_{};
    std::uint64_t episode_{1}, totalWork_{};
    bool initialized_{}, busy_{};
    detail::BinaryCost km_{0};
    bool anchorDirty_{};
};
} // namespace rgn::incremental_detail

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/incremental_search.h>
#include "builtins.h"
#include "../../support/quota_resource.h"
#include "../../support/binary_cost.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace rgn::search_detail {
namespace {
struct Failure {
    SearchStatus status;
};
void require(bool value, SearchStatus status) {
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
Distance extend(Distance from, double cost, std::pmr::memory_resource& memory) {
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
enum class Algorithm {
    lpaStar,
    dStarLite,
    dStar
};
enum class Family {
    consistent,
    original
};
// One ownership/workspace protocol, separately compiled original D* and
// consistent-search recurrences with appropriately sized records. The latter
// contains forward LPA* and backward D* Lite. No strategy aliases, inverse
// movements or per-session reverse graph. Family selection is private setup,
// not a per-expansion variant dispatch or a public behavioral knob.
template <Family family>
class RepairSession final : public IncrementalSearchSession {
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
    RepairSession(Algorithm algorithm,
                  std::shared_ptr<const RevisableSearchGraph> graph,
                  IncrementalSearchRequest request,
                  IncrementalSearchLimits limits,
                  WorkBudget& work,
                  std::pmr::memory_resource& upstream)
        : graph_(std::move(graph)), graphRevision_(graph_->revision()), request_(request),
          limits_(limits), work_(&work), upstream_(upstream),
          memory_(limits.maximumRetainedBytes, upstream), nodes_(&memory_), indices_(&memory_),
          heap_(&memory_), algorithm_(algorithm) {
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
                refresh(request_.terminal, view, true);
                refresh(request_.initial, view, true);
                if constexpr (original)
                    insertOriginal(*find(request_.terminal), {0, 0}, view);
                initialized_ = true;
            }
            std::uint64_t steps{};
            while (steps < maximumSteps) {
                health(view);
                if (pending_) {
                    if (dirty_ < pending_->states().size()) {
                        refresh(pending_->states()[dirty_], view);
                        ++dirty_;
                        ++steps;
                        continue;
                    }
                    pending_.reset();
                    dirty_ = 0;
                }
                if (anchorDirty_) {
                    refresh(request_.initial, view, true);
                    anchorDirty_ = false;
                    ++steps;
                    continue;
                }
                const auto goal = find(backward() ? request_.initial : request_.terminal);
                require(bool(goal), SearchStatus::invalidSource);
                if constexpr (original) {
                    const auto& start = nodes_[*goal];
                    if (heap_.empty()
                        || (start.discovered && !start.position
                            && !(nodes_[heap_.front()].key < start.g))) {
                        finish(*goal, view);
                        break;
                    }
                    charge(view);
                    const auto current = heap_.front();
                    const auto old = nodes_[current].key;
                    remove(current, view);
                    ++search_.statistics.expansions;
                    ++steps;
                    processOriginal(current, old, view);
                } else {
                    const auto& terminal = nodes_[*goal];
                    if ((heap_.empty() || !(nodes_[heap_.front()].key < key(terminal, view)))
                        && terminal.g == terminal.rhs) {
                        finish(*goal, view);
                        break;
                    }
                    require(!heap_.empty(), SearchStatus::invalidSource);
                    charge(view);
                    const auto current = heap_.front();
                    if (backward()) {
                        const auto fresh = key(nodes_[current], view), old = nodes_[current].key;
                        // Q entries: one O(log Q) indexed adjustment when an old
                        // lower-bound key is popped. No O(N) rekey on start motion,
                        // O(1) extra retained fields; bound/PMR costs additional.
                        require(!(fresh < old), SearchStatus::invalidSource);
                        if (old < fresh) {
                            nodes_[current].key = fresh;
                            fix(0, view);
                            ++search_.statistics.staleEntries;
                            ++steps;
                            continue;
                        }
                    }
                    remove(current, view);
                    ++search_.statistics.expansions;
                    ++steps;
                    if (nodes_[current].rhs < nodes_[current].g)
                        nodes_[current].g = nodes_[current].rhs;
                    else {
                        nodes_[current].g = {};
                        refresh(nodes_[current].state, view);
                    }
                    const auto outgoing =
                        arcs(nodes_[current].state,
                             backward() ? SearchAdjacency::incoming : SearchAdjacency::outgoing,
                             view);
                    // For affected v, refresh rescans their opposite incident degree d(v)
                    // (incoming in LPA*, outgoing in D* Lite):
                    // sum O(d(v) log d(v) + d(v) + log Q), NOT O(outdegree).
                    // O(outdegree + max d(v)) scratch; source/allocator costs extra.
                    // Deliberately no retained reverse graph per session/agent.
                    for (const auto& edge : outgoing) {
                        validate(edge, view);
                        refresh(backward() ? edge.from : edge.target, view);
                    }
                }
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
    IncrementalSearchUpdate replace(std::shared_ptr<const RevisableSearchGraph> next,
                                    std::optional<SearchChangeSet> changes,
                                    IncrementalSearchRequest request,
                                    WorkBudget& work) {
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
        if (!changes && request.initial == request_.initial)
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
                                                     : bound(state, view));
                }
            const auto movement =
                !original && backward() ? heuristic(request_.initial, request.initial, view) : 0.;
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

private:
    bool backward() const noexcept {
        return original || algorithm_ == Algorithm::dStarLite;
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
            throw Failure{queryStatus(status)};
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
    double bound(SearchState state, View& view) {
        if constexpr (original)
            return heuristic(state, request_.terminal, view);
        else {
            if (backward())
                return heuristic(request_.initial, state, view);
            const auto result = heuristic(state, request_.terminal, view);
            if (const auto old = find(state))
                require(nodes_[*old].bound == result, SearchStatus::invalidSource);
            return result;
        }
    }
    void validate(const SearchArc& edge, View& view) {
        charge(view);
        require(present(edge.from, view) && present(edge.target, view),
                SearchStatus::invalidSource);
        const auto first = bound(edge.from, view), last = bound(edge.target, view);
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
    Key key(const Node& node, View& view) {
        const auto best = std::min(node.g, node.rhs);
        if (!best.cost.finite())
            return {};
        const auto estimated = detail::BinaryCost::sum(
            best.cost,
            detail::BinaryCost(backward() ? bound(node.state, view) : node.bound),
            memory_);
        require(bool(estimated), SearchStatus::numericRange);
        const auto shifted =
            backward() ? detail::BinaryCost::sum(*estimated, km_, memory_) : estimated;
        require(bool(shifted), SearchStatus::numericRange);
        return {{*shifted, best.steps}, best};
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
    void queue(std::size_t index, View& view) {
        charge(view);
        nodes_[index].key = key(nodes_[index], view);
        if (nodes_[index].g == nodes_[index].rhs) {
            remove(index, view);
            return;
        }
        if (!nodes_[index].position) {
            require(heap_.size() < limits_.maximumQueuedEntries, SearchStatus::frontierLimit);
            heap_.push_back(index);
            nodes_[index].position = heap_.size() - 1;
        }
        fix(*nodes_[index].position, view);
    }
    std::size_t originalNode(SearchState state, View& view) {
        if (const auto old = find(state))
            return *old;
        charge(view);
        require(nodes_.size() < limits_.maximumStates, SearchStatus::stateLimit);
        // N retained IDs: expected amortized O(1), O(N) worst relocation/hash.
        // Indexes survive relocation; no maximal heuristic/rhs payload in this
        // family's records. Peak accounts for simultaneous old/new buffers.
        const auto index = nodes_.size();
        nodes_.push_back(Node{state, {}, {}, {}, 0, {}, false});
        indices_.emplace(state.value, index);
        return index;
    }
    std::pmr::vector<SearchArc>
    originalArcs(SearchState state, SearchAdjacency direction, View& view) {
        auto result = arcs(state, direction, view);
        for (const auto& edge : result)
            validate(edge, view);
        // D original directed actions: after the common O(D log D) sort, O(D)
        // in-place dominance reduction/O(1) extra memory. Complete endpoint
        // states make a more expensive parallel action dominated. Keep the
        // cheapest ORIGINAL action, priority then stable action ID on ties.
        // Provider validation/allocations are additional, never inverse physics.
        std::size_t kept{};
        for (std::size_t i = 0; i < result.size();) {
            auto best = result[i++];
            while (i < result.size() && result[i].from == best.from
                   && result[i].target == best.target) {
                charge(view);
                const auto& edge = result[i++];
                if (edge.cost < best.cost
                    || (edge.cost == best.cost
                        && (edge.priority > best.priority
                            || (edge.priority == best.priority
                                && edge.action.value < best.action.value))))
                    best = edge;
            }
            result[kept++] = best;
        }
        result.resize(kept);
        return result;
    }
    void insertOriginal(std::size_t index, Distance next, View& view) {
        charge(view);
        auto& node = nodes_[index];
        // INSERT of original D*: NEW -> next; OPEN -> min(old key,next);
        // CLOSED -> min(old h,next). Position encodes OPEN, discovered encodes
        // NEW/CLOSED. Q entries: O(log Q), O(1) metadata, one entry per state.
        node.key = !node.discovered ? next : std::min(node.position ? node.key : node.g, next);
        node.g = next;
        node.discovered = true;
        if (!node.position) {
            require(heap_.size() < limits_.maximumQueuedEntries, SearchStatus::frontierLimit);
            heap_.push_back(index);
            node.position = heap_.size() - 1;
        }
        fix(*node.position, view);
    }
    void attachOriginal(std::size_t state, std::size_t next, const SearchArc& edge, View& view) {
        auto& node = nodes_[state];
        const auto changed = node.priority != edge.priority;
        node.parent = Parent{next, edge.action, edge.cost};
        node.priority = edge.priority;
        // Equal-cost action replacement is still semantic data. Repair heap
        // priority when OPEN; never leave a removed parallel action published.
        if (changed && node.position)
            fix(*node.position, view);
    }
    void modifyOriginal(SearchState state, View& view, bool keep) {
        charge(view);
        auto existing = find(state);
        const auto live = present(state, view);
        if (!existing) {
            if (!keep)
                return;
            require(live, SearchStatus::invalidSource);
            existing = originalNode(state, view);
        }
        if (keep)
            return;
        const auto index = *existing;
        if (!nodes_[index].discovered)
            return;
        Distance next;
        if (live && state == request_.terminal)
            next = {0, 0};
        else if (live && nodes_[index].parent) {
            const auto target = nodes_[nodes_[index].parent->index].state;
            const auto outgoing = originalArcs(state, SearchAdjacency::outgoing, view);
            for (const auto& edge : outgoing)
                if (edge.target == target) {
                    const auto successor = nodes_[index].parent->index;
                    next = extend(nodes_[successor].g, edge.cost, memory_);
                    attachOriginal(index, successor, edge, view);
                    break;
                }
        }
        if (!next.cost.finite())
            nodes_[index].parent.reset();
        // Complete batches include both endpoints of removed arcs/states. Seed
        // their old descendant even when new adjacency no longer enumerates it.
        // Historical key retains the old lower bound for the ensuing RAISE.
        insertOriginal(index, next, view);
    }
    void processOriginal(std::size_t current, Distance old, View& view) {
        // Original PROCESS-STATE: k<h is RAISE, k==h is LOWER. Strictly
        // positive (exact cost,hops) edges preserve monotonic backpointer order
        // even with zero scalar prices. No rhs, km, heuristic key or restart.
        // D outgoing + I incoming actions: O(D log D + I log I) collection/
        // reduction, O(D log I) cross-direction checks plus O((D+I) log Q)
        // queue work, O(D+I) temporary arcs. Hash/PMR/provider costs additional.
        const auto state = nodes_[current].state;
        const auto outgoing = originalArcs(state, SearchAdjacency::outgoing, view);
        const auto incoming = originalArcs(state, SearchAdjacency::incoming, view);
        if (old < nodes_[current].g) {
            for (const auto& edge : outgoing) {
                charge(view);
                const auto next = find(edge.target);
                if (!next)
                    continue;
                const auto proposed = extend(nodes_[*next].g, edge.cost, memory_);
                if (!(old < nodes_[*next].g) && proposed < nodes_[current].g) {
                    attachOriginal(current, *next, edge, view);
                    nodes_[current].g = proposed;
                }
            }
        }
        const auto lower = old == nodes_[current].g;
        for (const auto& edge : incoming) {
            charge(view);
            const auto previous = originalNode(edge.from, view);
            const auto proposed = extend(nodes_[current].g, edge.cost, memory_);
            const auto child = nodes_[previous].parent && nodes_[previous].parent->index == current;
            if (!nodes_[previous].discovered || (child && nodes_[previous].g != proposed)
                || (lower && !child && proposed < nodes_[previous].g)) {
                attachOriginal(previous, current, edge, view);
                insertOriginal(previous, proposed, view);
            } else if (child) {
                attachOriginal(previous, current, edge, view);
            } else if (!lower && proposed < nodes_[previous].g)
                insertOriginal(current, nodes_[current].g, view);
        }
        if (!lower)
            for (const auto& edge : outgoing) {
                charge(view);
                const auto next = find(edge.target);
                if (!next)
                    continue;
                const auto& node = nodes_[*next];
                if ((node.parent && node.parent->index == current) || !node.discovered
                    || node.position || !(old < node.g))
                    continue;
                if (!(extend(node.g, edge.cost, memory_) < nodes_[current].g))
                    continue;
                // The L23 branch applies only when L15-L21 did not handle this
                // neighbor. Binary search the reduced ORIGINAL reverse incidence;
                // no O(N^2) reverse graph or synthesized movement is retained.
                const auto reverse =
                    std::lower_bound(incoming.begin(),
                                     incoming.end(),
                                     edge.target,
                                     [&](const SearchArc& arc, SearchState target) {
                                         charge(view);
                                         return arc.from.value < target.value;
                                     });
                if (reverse != incoming.end() && reverse->from == edge.target
                    && extend(nodes_[current].g, reverse->cost, memory_) < node.g)
                    continue;
                insertOriginal(*next, node.g, view);
            }
    }
    void refresh(SearchState state, View& view, bool keep = false) {
        if constexpr (original) {
            modifyOriginal(state, view, keep);
        } else {
            charge(view);
            auto existing = find(state);
            if (!present(state, view)) {
                if (existing) {
                    auto& node = nodes_[*existing];
                    node.rhs = {};
                    node.parent.reset();
                    node.priority = 0;
                    queue(*existing, view);
                }
                return;
            }
            const auto estimate = bound(state, view);
            Distance rhs;
            std::optional<Parent> parent;
            int priority{};
            if (state == (backward() ? request_.terminal : request_.initial))
                rhs = {0, 0};
            else {
                const auto incoming =
                    arcs(state,
                         backward() ? SearchAdjacency::outgoing : SearchAdjacency::incoming,
                         view);
                for (const auto& edge : incoming) {
                    validate(edge, view);
                    if (const auto predecessor = find(backward() ? edge.target : edge.from)) {
                        const auto proposed = extend(nodes_[*predecessor].g, edge.cost, memory_);
                        if (proposed < rhs
                            || (proposed == rhs && proposed.cost.finite()
                                && edge.priority > priority)) {
                            rhs = proposed;
                            parent = Parent{*predecessor, edge.action, edge.cost};
                            priority = edge.priority;
                        }
                    }
                }
            }
            if (!existing) {
                if (!keep && !rhs.cost.finite())
                    return;
                require(nodes_.size() < limits_.maximumStates, SearchStatus::stateLimit);
                // N records: expected amortized O(1) vector/hash insertion, O(N)
                // worst-case relocation/rehash or hash lookup, not a CPU deadline.
                // Old/new buffers coexist under the retained quota during growth.
                // Stable indexes avoid pointers invalidated by vector relocation.
                const auto index = nodes_.size();
                nodes_.push_back(Node{state, estimate, {}, {}, {}, {}, 0, {}});
                indices_.emplace(state.value, index);
                existing = index;
            }
            auto& node = nodes_[*existing];
            node.rhs = rhs;
            node.parent = parent;
            node.priority = priority;
            queue(*existing, view);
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
    const Algorithm algorithm_;
    detail::BinaryCost km_{0};
    bool anchorDirty_{};
};
}
std::unique_ptr<IncrementalSearchSession>
makeLpaStar(std::shared_ptr<const RevisableSearchGraph> graph,
            IncrementalSearchRequest request,
            IncrementalSearchLimits limits,
            WorkBudget& work,
            std::pmr::memory_resource& memory) {
    return std::make_unique<RepairSession<Family::consistent>>(
        Algorithm::lpaStar, std::move(graph), request, limits, work, memory);
}
std::unique_ptr<IncrementalSearchSession>
makeDStarLite(std::shared_ptr<const RevisableSearchGraph> graph,
              IncrementalSearchRequest request,
              IncrementalSearchLimits limits,
              WorkBudget& work,
              std::pmr::memory_resource& memory) {
    return std::make_unique<RepairSession<Family::consistent>>(
        Algorithm::dStarLite, std::move(graph), request, limits, work, memory);
}
std::unique_ptr<IncrementalSearchSession>
makeDStar(std::shared_ptr<const RevisableSearchGraph> graph,
          IncrementalSearchRequest request,
          IncrementalSearchLimits limits,
          WorkBudget& work,
          std::pmr::memory_resource& memory) {
    return std::make_unique<RepairSession<Family::original>>(
        Algorithm::dStar, std::move(graph), request, limits, work, memory);
}
} // namespace rgn::search_detail

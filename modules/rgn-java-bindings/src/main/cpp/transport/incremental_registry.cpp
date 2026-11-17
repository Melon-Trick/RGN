// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "incremental_registry.h"
#include "search_query.h"
#include "plan.h"
#include "borrow_token.h"
#include <rgn/support/quota_resource.h>
#include <cmath>
#include <list>
#include <string>
#include <vector>

namespace rgn_java::incremental_wire {
using namespace rgn;
using namespace search_wire;
namespace {
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::accepted) == rgnIncrementalAccepted);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::busy) == rgnIncrementalBusy);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::terminal) == rgnIncrementalTerminal);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::invalidUpdate)
              == rgnIncrementalInvalidUpdate);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::requiresRestart)
              == rgnIncrementalRequiresRestart);
static_assert(static_cast<uint32_t>(IncrementalUpdateStatus::refused) == rgnIncrementalRefused);
void writeReport(const rgn::IncrementalSearchReport& value, RgnIncrementalReport& output) noexcept {
    output = {};
    rgn_java::search_wire::writeReport(value.search, output.search);
    output.graph = {value.graph.identity, value.graph.revision};
    output.episode = value.episode;
    output.totalWork = value.totalWork;
    output.peakScratchBytes = value.peakScratchBytes;
    output.pendingChangedStates = value.pendingChangedStates;
}
}
struct RegistryState {
    RgnSearchRegistryInput limits;
    RgnSearchDelegationLimits delegation;
    WorkBudget work;
    IncrementalSearchRegistry registry;
    uint64_t strategies{}, keyBytes{}, live{}, retirementFailures{};
    RegistryState(RgnSearchRegistryInput input, RgnSearchDelegationLimits children)
        : limits(input), delegation(children), work(input.work) {}
};
struct Ledger {
    RgnSearchDelegationLimits limits;
    uint64_t created{};
};
struct CreationFrame {
    Ledger& ledger;
    uint64_t depth;
    uint64_t* steps;
    CreationFrame* previous;
    static thread_local CreationFrame* active;
    CreationFrame(Ledger& input, uint64_t level, uint64_t* remaining)
        : ledger(input), depth(level), steps(remaining), previous(active) {
        active = this;
    }
    ~CreationFrame() {
        active = previous;
    }
};
thread_local CreationFrame* CreationFrame::active{};
class CallbackSession;
struct CallbackContext {
    CallbackSession& owner;
    std::shared_ptr<const RevisableSearchGraph> graph;
    const SearchChangeSet* changes;
    IncrementalSearchRequest request;
    WorkBudget& grant;
    QuotaResource scratch;
    WorkContext work;
    SourceScope scope;
    uint64_t localSteps, beforeWork;
    uint64_t* steps;
    uint32_t operation;
    uint64_t episode;
    bool copyOnly{}, irreversible{};
    CallbackContext(CallbackSession&,
                    std::shared_ptr<const RevisableSearchGraph>,
                    IncrementalSearchRequest,
                    WorkBudget&,
                    uint64_t,
                    uint32_t operation = UINT32_MAX,
                    const SearchChangeSet* = nullptr,
                    bool inheritCreation = false);
};
SearchStatus problem(RgnStatus status) noexcept {
    switch (status) {
        case rgnWorkLimit:
            return SearchStatus::workLimit;
        case rgnMemoryLimit:
            return SearchStatus::memoryLimit;
        case rgnAllocationFailure:
            return SearchStatus::allocationFailure;
        case rgnStale:
            return SearchStatus::stale;
        case rgnUnsupported:
            return SearchStatus::unsupported;
        case rgnMissingData:
            return SearchStatus::missingData;
        case rgnNumericRange:
            return SearchStatus::numericRange;
        case rgnCancelled:
            return SearchStatus::cancelled;
        case rgnCallbackFailure:
            return SearchStatus::callbackFailure;
        default:
            return SearchStatus::invalidSource;
    }
}
class CallbackSession final : public IncrementalSearchSession {
public:
    CallbackSession(std::shared_ptr<RegistryState>,
                    RgnIncrementalAlgorithmDefinition,
                    std::shared_ptr<const RevisableSearchGraph>,
                    IncrementalSearchRequest,
                    IncrementalSearchLimits,
                    WorkBudget&,
                    std::pmr::memory_resource&);
    ~CallbackSession() override;
    IncrementalSearchReport report() const noexcept override;
    IncrementalSearchReport advance(uint64_t) override;
    IncrementalSearchUpdate update(std::shared_ptr<const RevisableSearchGraph> graph,
                                   const SearchChangeSet& changes,
                                   IncrementalSearchRequest request,
                                   WorkBudget& grant) override {
        return mutate(std::move(graph), &changes, request, grant, rgnIncrementalUpdateOperation);
    }
    IncrementalSearchUpdate reanchor(IncrementalSearchRequest request, WorkBudget& grant) override {
        return mutate(graph_, nullptr, request, grant, rgnIncrementalReanchorOperation);
    }
    IncrementalSearchUpdate refresh(IncrementalSearchRequest request, WorkBudget& grant) override {
        return mutate(graph_, nullptr, request, grant, rgnIncrementalRefreshOperation);
    }
    void cancel() noexcept override;
    SearchCopyStatus copyPath(std::span<SearchPathStep>) noexcept override;
    struct Child {
        uint64_t id;
        IncrementalSearchLimits limits;
        WorkBudget* grant;
        uint64_t episode;
        std::unique_ptr<IncrementalSearchSession> query;
        IncrementalSearchReport cached{};
        uint64_t pendingTracked{};
        bool uncertain{};
    };
    using ChildList = std::pmr::list<Child>;
    RgnStatus releaseChild(CallbackContext&, uint64_t);
    Child* child(uint64_t id) noexcept {
        for (auto& value : children_)
            if (value.id == id)
                return &value;
        return nullptr;
    }
    RgnStatus createChild(CallbackContext&,
                          RgnSearchKey,
                          const RgnIncrementalLimits*,
                          uint64_t*,
                          RgnIncrementalReport*);
    void record(CallbackContext&, Child&, const IncrementalSearchReport&) noexcept;
    void prune(uint64_t, bool keep) noexcept;
    RgnStatus allocationStatus(const CallbackContext& context) const noexcept {
        return memory_.exhausted() || context.scratch.exhausted() ? rgnMemoryLimit
                                                                  : rgnAllocationFailure;
    }
    friend struct CallbackContext;

private:
    IncrementalSearchUpdate mutate(std::shared_ptr<const RevisableSearchGraph>,
                                   const SearchChangeSet*,
                                   IncrementalSearchRequest,
                                   WorkBudget&,
                                   uint32_t);
    ChildList::iterator eraseChild(ChildList::iterator) noexcept;
    bool accept(const RgnIncrementalAlgorithmSnapshot&, CallbackContext&) noexcept;
    void fail(SearchStatus status) noexcept {
        result_.search.status = status;
        result_.search.pathSize = 0;
    }
    bool healthy(CallbackContext&);
    void account(CallbackContext&, uint64_t before, bool episode) noexcept;
    std::shared_ptr<RegistryState> registry_;
    RgnIncrementalAlgorithmDefinition definition_;
    std::shared_ptr<const RevisableSearchGraph> graph_;
    IncrementalSearchRequest request_;
    IncrementalSearchLimits limits_;
    WorkBudget* grant_;
    std::pmr::memory_resource& upstream_;
    QuotaResource memory_;
    std::pmr::monotonic_buffer_resource workspace_;
    Ledger local_;
    Ledger* ledger_;
    uint64_t depth_{}, reservedStates_{}, reservedQueued_{}, childStates_{}, childQueued_{};
    uint64_t childControls_{}, childPending_{}, ownPending_{}, pendingLimit_{};
    uint64_t ownSteps_{}, ownExpansions_{};
    ChildList children_;
    IncrementalSearchReport result_{};
    void* state_{};
    bool ownsState_{}, retained_{};
};
CallbackContext::CallbackContext(CallbackSession& parent,
                                 std::shared_ptr<const RevisableSearchGraph> input,
                                 IncrementalSearchRequest query,
                                 WorkBudget& budget,
                                 uint64_t maximumSteps,
                                 uint32_t kind,
                                 const SearchChangeSet* batch,
                                 bool inheritCreation)
    : owner(parent), graph(std::move(input)), changes(batch), request(query), grant(budget),
      scratch(parent.limits_.maximumScratchBytes, parent.upstream_), work{budget, scratch},
      scope(work, nullptr, nullptr, &parent.workspace_), localSteps(maximumSteps),
      beforeWork(budget.used()),
      steps(inheritCreation && CreationFrame::active ? CreationFrame::active->steps : &localSteps),
      operation(kind), episode(parent.result_.episode + (kind != UINT32_MAX ? 1U : 0U)) {
    scope.incremental = this;
}
CallbackSession::CallbackSession(std::shared_ptr<RegistryState> registry,
                                 RgnIncrementalAlgorithmDefinition definition,
                                 std::shared_ptr<const RevisableSearchGraph> graph,
                                 IncrementalSearchRequest request,
                                 IncrementalSearchLimits limits,
                                 WorkBudget& grant,
                                 std::pmr::memory_resource& memory)
    : registry_(std::move(registry)), definition_(definition), graph_(std::move(graph)),
      request_(request), limits_(limits), grant_(&grant), upstream_(memory),
      memory_(limits.maximumRetainedBytes, memory), workspace_(&memory_),
      local_{registry_->delegation},
      ledger_(CreationFrame::active ? &CreationFrame::active->ledger : &local_),
      depth_(CreationFrame::active ? CreationFrame::active->depth : 0), children_(&memory_) {
    result_.graph = graph_->revision();
    result_.search.revision = request.revision;
    result_.episode = 1;
    if (!result_.graph.identity || !result_.graph.revision || !request.revision.identity
        || !request.revision.revision) {
        fail(SearchStatus::invalidSource);
        return;
    }
    if (registry_->live == UINT64_MAX) {
        fail(SearchStatus::numericRange);
        return;
    }
    ++registry_->live;
    retained_ = true;
    const CallGuard guard;
    CallbackContext context(*this, graph_, request_, grant, UINT64_MAX, UINT32_MAX, nullptr, true);
    const auto before = grant.used();
    try {
        if (!context.scope.token)
            fail(SearchStatus::numericRange);
        else if (!grant.consume(1))
            fail(SearchStatus::workLimit);
        else {
            const RgnIncrementalFactoryInput input{
                {result_.graph.identity, result_.graph.revision},
                {request.initial.value,
                 request.terminal.value,
                 {request.revision.identity, request.revision.revision}},
                {limits.maximumStates,
                 limits.maximumQueuedEntries,
                 limits.maximumRetainedBytes,
                 limits.maximumScratchBytes,
                 limits.maximumChangedStates}};
            RgnIncrementalAlgorithmSnapshot output{};
            output.search.revision = input.request.revision;
            const auto code =
                definition_.create(definition_.user, context.scope.token, &input, &state_, &output);
            ownsState_ = state_ || code == rgnReady;
            context.scope.endCallback();
            if (code == rgnReady)
                (void)accept(output, context);
            else
                fail(problem(code));
        }
    } catch (const std::bad_alloc&) {
        ownsState_ = state_ != nullptr;
        fail(SearchStatus::allocationFailure);
    } catch (...) {
        ownsState_ = state_ != nullptr;
        fail(SearchStatus::callbackFailure);
    }
    context.scope.endCallback();
    account(context, before, true);
    (void)healthy(context);
}
CallbackSession::~CallbackSession() {
    const CallGuard guard;
    if (ownsState_) {
        try {
            if (definition_.destroy(state_) != rgnReady
                && registry_->retirementFailures != UINT64_MAX)
                ++registry_->retirementFailures;
        } catch (...) {
            if (registry_->retirementFailures != UINT64_MAX)
                ++registry_->retirementFailures;
        }
    }
    children_.clear();
    if (retained_)
        --registry_->live;
}
IncrementalSearchReport CallbackSession::report() const noexcept {
    auto value = result_;
    value.search.statistics.residentBytes = memory_.resident();
    value.search.statistics.peakBytes = memory_.peak();
    value.search.statistics.controlBytes = sizeof(CallbackSession) + childControls_;
    return value;
}
bool CallbackSession::accept(const RgnIncrementalAlgorithmSnapshot& snapshot,
                             CallbackContext& context) noexcept {
    const auto& value = snapshot.search;
    if (snapshot.ownSteps < ownSteps_ || snapshot.ownExpansions < ownExpansions_
        || snapshot.ownSteps - ownSteps_ > *context.steps
        || snapshot.ownSteps - ownSteps_ > context.grant.used() - context.beforeWork
        || snapshot.ownExpansions - ownExpansions_ > snapshot.ownSteps - ownSteps_
        || snapshot.ownPendingChangedStates > pendingLimit_) {
        fail(SearchStatus::invalidSource);
        return false;
    }
    if (value.reserved || value.status > rgnSearchNumericRange || !std::isfinite(value.cost)
        || value.cost < 0 || value.revision.identity != request_.revision.identity
        || value.revision.revision != request_.revision.revision
        || value.statistics.states > limits_.maximumStates
        || value.statistics.queued > limits_.maximumQueuedEntries
        || value.statistics.states < childStates_ || value.statistics.queued < childQueued_
        || value.statistics.staleEntries < result_.search.statistics.staleEntries
        || value.statistics.staleEntries > context.grant.used()
        || (value.status == rgnSearchFound
            && (!value.pathSize || value.pathSize > limits_.maximumStates))
        || (value.status != rgnSearchFound && value.pathSize)) {
        fail(SearchStatus::invalidSource);
        return false;
    }
    *context.steps -= snapshot.ownSteps - ownSteps_;
    context.scope.expansions += snapshot.ownExpansions - ownExpansions_;
    ownSteps_ = snapshot.ownSteps;
    ownExpansions_ = snapshot.ownExpansions;
    ownPending_ = snapshot.ownPendingChangedStates;
    if (ownPending_ > UINT64_MAX - childPending_) {
        fail(SearchStatus::numericRange);
        return false;
    }
    result_.pendingChangedStates = ownPending_ + childPending_;
    result_.search.status = static_cast<SearchStatus>(value.status);
    result_.search.pathSize = value.pathSize;
    result_.search.cost = value.cost;
    result_.search.statistics.states = value.statistics.states;
    result_.search.statistics.queued = value.statistics.queued;
    result_.search.statistics.staleEntries = value.statistics.staleEntries;
    return true;
}
void CallbackSession::account(CallbackContext& context, uint64_t before, bool episode) noexcept {
    const auto used = context.grant.used() - before;
    if (used > UINT64_MAX - result_.totalWork) {
        fail(SearchStatus::numericRange);
        return;
    }
    result_.totalWork += used;
    result_.peakScratchBytes = std::max(result_.peakScratchBytes, context.scratch.peak());
    if (episode) {
        auto& stats = result_.search.statistics;
        if (used > UINT64_MAX - stats.work
            || context.scope.sourceCalls > UINT64_MAX - stats.sourceCalls
            || context.scope.expansions > UINT64_MAX - stats.expansions
            || context.scope.generated > UINT64_MAX - stats.generated) {
            fail(SearchStatus::numericRange);
            return;
        }
        stats.work += used;
        stats.sourceCalls += context.scope.sourceCalls;
        stats.expansions += context.scope.expansions;
        stats.generated += context.scope.generated;
    }
}
bool CallbackSession::healthy(CallbackContext& context) {
    auto status = context.scope.status(SearchSourceStatus::ready);
    if (status == SearchSourceStatus::memoryLimit
        || status == SearchSourceStatus::allocationFailure) {
        if (memory_.exhausted() || context.scratch.exhausted())
            status = SearchSourceStatus::memoryLimit;
        else if (memory_.allocationFailed() || context.scratch.allocationFailed())
            status = SearchSourceStatus::allocationFailure;
    }
    if (status != SearchSourceStatus::ready)
        fail(problem(wire(status)));
    else if (memory_.allocationFailed() || context.scratch.allocationFailed())
        fail(SearchStatus::allocationFailure);
    else if (memory_.exhausted() || context.scratch.exhausted())
        fail(SearchStatus::memoryLimit);
    else if (context.graph->revision() != result_.graph)
        fail(SearchStatus::stale);
    if (result_.search.status == SearchStatus::noPath) {
        const auto status = context.graph->exhaustionStatus();
        if (status != SearchSourceStatus::ready)
            fail(problem(wire(status)));
    }
    return result_.search.status == SearchStatus::found
           || result_.search.status == SearchStatus::noPath
           || result_.search.status == SearchStatus::inProgress;
}
IncrementalSearchReport CallbackSession::advance(uint64_t steps) {
    if (result_.search.status != SearchStatus::inProgress || !steps)
        return report();
    const CallGuard guard;
    CallbackContext context(*this, graph_, request_, *grant_, steps);
    const auto before = grant_->used();
    try {
        if (!context.scope.token)
            fail(SearchStatus::numericRange);
        else if (healthy(context) && grant_->consume(1)) {
            RgnIncrementalAlgorithmSnapshot output{};
            output.search.revision = {request_.revision.identity, request_.revision.revision};
            const auto code = definition_.advance(state_, context.scope.token, steps, &output);
            context.scope.endCallback();
            if (code == rgnReady)
                (void)accept(output, context);
            else
                fail(problem(code));
        } else if (grant_->exhausted())
            fail(SearchStatus::workLimit);
    } catch (const std::bad_alloc&) {
        fail(SearchStatus::allocationFailure);
    } catch (...) {
        fail(SearchStatus::callbackFailure);
    }
    context.scope.endCallback();
    account(context, before, true);
    (void)healthy(context);
    return report();
}

// Q children: O(Q) metadata retirement, no graph/path copy. All child destructors
// run while both candidate/old grants are still alive in the calling owner.
CallbackSession::ChildList::iterator CallbackSession::eraseChild(ChildList::iterator it) noexcept {
    reservedStates_ -= it->limits.maximumStates;
    reservedQueued_ -= it->limits.maximumQueuedEntries;
    childStates_ -= it->cached.search.statistics.states;
    childQueued_ -= it->cached.search.statistics.queued;
    childControls_ -= it->cached.search.statistics.controlBytes;
    childPending_ -= it->pendingTracked;
    auto next = children_.erase(it);
    result_.pendingChangedStates =
        ownPending_ <= UINT64_MAX - childPending_ ? ownPending_ + childPending_ : 0;
    return next;
}
void CallbackSession::prune(uint64_t episode, bool keep) noexcept {
    for (auto it = children_.begin(); it != children_.end();) {
        if (it->uncertain || ((it->episode == episode) != keep)) {
            it = eraseChild(it);
        } else
            ++it;
    }
}
IncrementalSearchUpdate CallbackSession::mutate(std::shared_ptr<const RevisableSearchGraph> next,
                                                const SearchChangeSet* changes,
                                                IncrementalSearchRequest request,
                                                WorkBudget& grant,
                                                uint32_t operation) {
    using Status = IncrementalUpdateStatus;
    if (result_.search.status == SearchStatus::inProgress)
        return {Status::busy, SearchStatus::inProgress, 0};
    if (result_.search.status != SearchStatus::found
        && result_.search.status != SearchStatus::noPath)
        return {Status::terminal, result_.search.status, 0};
    if (graph_->revision() != result_.graph) {
        fail(SearchStatus::stale);
        return {Status::terminal, SearchStatus::stale, 0};
    }
    const auto revision = next->revision();
    if (revision.identity != result_.graph.identity || request.terminal != request_.terminal
        || request.revision.identity != request_.revision.identity
        || (request.initial != request_.initial
            && !(definition_.capabilities & rgnIncrementalMovingStart)))
        return {Status::requiresRestart, SearchStatus::unsupported, 0};
    if ((operation == rgnIncrementalReanchorOperation
         && !(definition_.capabilities & rgnIncrementalMovingStart))
        || (operation == rgnIncrementalRefreshOperation
            && !(definition_.capabilities & rgnIncrementalCanRefresh)))
        return {Status::requiresRestart, SearchStatus::unsupported, 0};
    if (request.revision.revision <= request_.revision.revision
        || (changes ? changes->from() != result_.graph || changes->to() != revision
                          || revision.revision <= result_.graph.revision
                    : revision != result_.graph)
        || (operation == rgnIncrementalReanchorOperation && request.initial == request_.initial)
        || (operation == rgnIncrementalRefreshOperation && request.initial != request_.initial))
        return {Status::invalidUpdate, SearchStatus::invalidSource, 0};
    if (changes && changes->states().size() > limits_.maximumChangedStates)
        return {Status::refused, SearchStatus::stateLimit, 0};
    if (result_.episode == UINT64_MAX)
        return {Status::refused, SearchStatus::numericRange, 0};
    const CallGuard guard;
    CallbackContext context(*this, std::move(next), request, grant, 0, operation, changes);
    const auto before = grant.used();
    RgnIncrementalAlgorithmUpdate output{};
    output.status = rgnIncrementalRefused;
    output.problem = rgnSearchInvalidSource;
    SearchStatus failure = SearchStatus::inProgress;
    bool entered{};
    try {
        RgnSearchPresence initial{}, terminal{};
        if (!context.scope.token)
            failure = SearchStatus::numericRange;
        else if (!grant.consume(1))
            failure = SearchStatus::workLimit;
        else if (auto code = rgnIncrementalGraphPresence(
                     context.scope.token, request.initial.value, &initial);
                 code != rgnReady)
            failure = problem(code);
        else if (auto code = rgnIncrementalGraphPresence(
                     context.scope.token, request.terminal.value, &terminal);
                 code != rgnReady)
            failure = problem(code);
        else if (!initial.present || !terminal.present)
            failure = SearchStatus::invalidSource;
        else {
            const RgnIncrementalMutationInput input{
                operation,
                0,
                {revision.identity, revision.revision},
                {request.initial.value,
                 request.terminal.value,
                 {request.revision.identity, request.revision.revision}},
                changes ? changes->states().size() : 0};
            entered = true;
            auto code = definition_.mutate(state_, context.scope.token, &input, &output);
            if (code != rgnReady) {
                failure = problem(code);
                context.irreversible = true;
            }
            if (output.status > rgnIncrementalRefused || output.problem > rgnSearchNumericRange) {
                failure = SearchStatus::invalidSource;
                context.irreversible = true;
            }
        }
    } catch (const std::bad_alloc&) {
        failure = SearchStatus::allocationFailure;
        context.irreversible = context.irreversible || entered;
    } catch (...) {
        failure = SearchStatus::callbackFailure;
        context.irreversible = context.irreversible || entered;
    }
    context.scope.endCallback();
    const auto source = context.scope.status(SearchSourceStatus::ready);
    if (source != SearchSourceStatus::ready) {
        failure = problem(wire(source));
        context.irreversible = context.irreversible || entered;
    }
    bool accepted = output.status == rgnIncrementalAccepted;
    if (context.irreversible && !accepted) {
        accepted = true;
        failure = SearchStatus::callbackFailure;
    }
    if (accepted) {
        // Every surviving descendant must borrow the candidate, not the old
        // grant that callers may now release. A contradictory host is terminal.
        for (const auto& child : children_)
            if (child.episode != context.episode || child.uncertain)
                failure = SearchStatus::callbackFailure;
        prune(context.episode, true);
        graph_ = context.graph;
        grant_ = &grant;
        request_ = request;
        const auto total = result_.totalWork, episode = result_.episode,
                   peak = result_.peakScratchBytes;
        result_ = {};
        result_.totalWork = total;
        result_.episode = episode + 1;
        result_.peakScratchBytes = peak;
        result_.graph = revision;
        result_.search.revision = request.revision;
        ownSteps_ = 0;
        ownExpansions_ = 0;
        ownPending_ = 0;
        pendingLimit_ = changes ? changes->states().size() : 0;
        result_.pendingChangedStates = childPending_;
        if (failure == SearchStatus::inProgress)
            (void)accept(output.snapshot, context);
        else
            fail(failure);
        (void)healthy(context);
    } else {
        prune(context.episode, false);
        if (failure == SearchStatus::inProgress)
            failure = static_cast<SearchStatus>(output.problem);
    }
    account(context, before, accepted);
    return {accepted ? Status::accepted
            : failure != static_cast<SearchStatus>(output.problem)
                ? Status::refused
                : static_cast<Status>(output.status),
            accepted ? result_.search.status : failure,
            grant.used() - before};
}
void CallbackSession::cancel() noexcept {
    if (result_.search.status != SearchStatus::inProgress
        && result_.search.status != SearchStatus::found
        && result_.search.status != SearchStatus::noPath)
        return;
    const CallGuard guard;
    try {
        auto code = definition_.cancel(state_);
        fail(code == rgnReady ? SearchStatus::cancelled : problem(code));
    } catch (...) {
        fail(SearchStatus::callbackFailure);
    }
    // O(1) invalidation, no new grant. Retiring a completed publication obeys
    // the same contract as integrated sessions; host callback costs excluded.
    result_.search.cost = 0;
}
SearchCopyStatus CallbackSession::copyPath(std::span<SearchPathStep> output) noexcept {
    if (result_.search.status != SearchStatus::found)
        return SearchCopyStatus::notReady;
    if (output.size() < result_.search.pathSize)
        return SearchCopyStatus::bufferTooSmall;
    const CallGuard guard;
    CallbackContext context(*this, graph_, request_, *grant_, 0);
    context.copyOnly = true;
    const auto before = grant_->used();
    try {
        if (!context.scope.token)
            fail(SearchStatus::numericRange);
        else if (healthy(context) && grant_->consume(result_.search.pathSize)) {
            // P steps: O(P) bounded staging/shape validation; caller output is
            // untouched until success. Child copy/host/allocator costs excluded.
            std::pmr::vector<RgnSearchPathStep> path(&context.scratch);
            path.resize(result_.search.pathSize);
            const auto code =
                definition_.copy(state_, context.scope.token, path.data(), path.size());
            context.scope.endCallback();
            if (code != rgnReady)
                fail(problem(code));
            else
                for (std::size_t i = 0; i < path.size(); ++i) {
                    const auto& step = path[i];
                    if (step.reserved || step.hasAction > 1 || !std::isfinite(step.cost)
                        || step.cost < 0
                        || (!i
                            && (step.state != request_.initial.value || step.hasAction
                                || step.cost != 0))
                        || (i && (!step.hasAction || step.cost < path[i - 1].cost))) {
                        fail(SearchStatus::invalidSource);
                        break;
                    }
                }
            if (result_.search.status == SearchStatus::found
                && (path.back().state != request_.terminal.value
                    || path.back().cost != result_.search.cost))
                fail(SearchStatus::invalidSource);
            if (healthy(context) && result_.search.status == SearchStatus::found) {
                for (std::size_t i = 0; i < path.size(); ++i)
                    output[i] = {{path[i].state},
                                 path[i].hasAction ? std::optional<SearchAction>{{path[i].action}}
                                                   : std::nullopt,
                                 path[i].cost};
            }
        } else if (grant_->exhausted())
            fail(SearchStatus::workLimit);
    } catch (const std::bad_alloc&) {
        fail(context.scratch.exhausted() ? SearchStatus::memoryLimit
                                         : SearchStatus::allocationFailure);
    } catch (...) {
        fail(SearchStatus::callbackFailure);
    }
    context.scope.endCallback();
    account(context, before, true);
    (void)healthy(context);
    return result_.search.status == SearchStatus::found       ? SearchCopyStatus::copied
           : result_.search.status == SearchStatus::workLimit ? SearchCopyStatus::workLimit
           : result_.search.status == SearchStatus::stale     ? SearchCopyStatus::stale
                                                              : SearchCopyStatus::notReady;
}
// Q owned aliases: O(Q) lookup, O(1) temporary controls. Cached aggregates avoid
// repeated tree scans in report; descendants and allocator work are excluded.
void CallbackSession::record(CallbackContext& context,
                             Child& child,
                             const IncrementalSearchReport& after) noexcept {
    auto& before = child.cached;
    childStates_ = childStates_ - before.search.statistics.states + after.search.statistics.states;
    childQueued_ = childQueued_ - before.search.statistics.queued + after.search.statistics.queued;
    childControls_ = childControls_ - before.search.statistics.controlBytes
                     + after.search.statistics.controlBytes;
    const bool same = before.episode == after.episode;
    context.scope.sourceCalls +=
        after.search.statistics.sourceCalls - (same ? before.search.statistics.sourceCalls : 0);
    context.scope.expansions +=
        after.search.statistics.expansions - (same ? before.search.statistics.expansions : 0);
    context.scope.generated +=
        after.search.statistics.generated - (same ? before.search.statistics.generated : 0);
    const auto base = childPending_ - child.pendingTracked;
    if (after.pendingChangedStates > UINT64_MAX - base) {
        context.scope.failure = SearchSourceStatus::numericRange;
        child.pendingTracked = 0;
        childPending_ = base;
    } else {
        child.pendingTracked = after.pendingChangedStates;
        childPending_ = base + child.pendingTracked;
    }
    if (ownPending_ > UINT64_MAX - childPending_) {
        context.scope.failure = SearchSourceStatus::numericRange;
        result_.pendingChangedStates = 0;
    } else
        result_.pendingChangedStates = ownPending_ + childPending_;
    child.cached = after;
}
RgnStatus latch(CallbackContext& context, RgnStatus code) noexcept {
    if (code != rgnReady && context.scope.failure == SearchSourceStatus::ready)
        context.scope.failure = callbackCode(code);
    return code;
}
RgnStatus CallbackSession::releaseChild(CallbackContext& context, uint64_t id) {
    for (auto it = children_.begin(); it != children_.end(); ++it) {
        if (it->id != id)
            continue;
        if (context.operation != UINT32_MAX && it->episode != context.episode)
            context.irreversible = true;
        const auto failures = registry_->retirementFailures;
        (void)eraseChild(it);
        return registry_->retirementFailures == failures ? rgnReady
                                                         : latch(context, rgnCallbackFailure);
    }
    return latch(context, rgnInvalid);
}
RgnStatus CallbackSession::createChild(CallbackContext& context,
                                       RgnSearchKey key,
                                       const RgnIncrementalLimits* input,
                                       uint64_t* id,
                                       RgnIncrementalReport* output) {
    if (!input || !id || !output || !key.data || !key.bytes || key.bytes > PTRDIFF_MAX
        || key.bytes > ledger_->limits.maximumKeyBytes || context.copyOnly)
        return latch(context, rgnInvalid);
    *id = 0;
    *output = {};
    if (ledger_->created >= ledger_->limits.maximumQueries
        || depth_ >= ledger_->limits.maximumDepth)
        return latch(context, rgnMemoryLimit);
    if (input->maximumStates > limits_.maximumStates - reservedStates_
        || input->maximumQueuedEntries > limits_.maximumQueuedEntries - reservedQueued_
        || input->maximumRetainedBytes > limits_.maximumRetainedBytes
        || input->maximumScratchBytes > limits_.maximumScratchBytes
        || input->maximumChangedStates > limits_.maximumChangedStates)
        return latch(context, rgnMemoryLimit);
    if (!context.grant.consume(1) || !context.grant.consume(key.bytes))
        return latch(context, rgnWorkLimit);
    const auto token = borrowToken();
    if (!token)
        return latch(context, rgnNumericRange);
    ++ledger_->created;
    const IncrementalSearchLimits limits{input->maximumStates,
                                         input->maximumQueuedEntries,
                                         input->maximumRetainedBytes,
                                         input->maximumScratchBytes,
                                         input->maximumChangedStates};
    children_.push_back({token, limits, &context.grant, context.episode, {}, {}, 0, false});
    auto& child = children_.back();
    context.scope.sourceBusy = true;
    try {
        CreationFrame frame(*ledger_, depth_ + 1, context.steps);
        auto created = registry_->registry.create(std::string_view(key.data, key.bytes),
                                                  context.graph,
                                                  context.request,
                                                  limits,
                                                  context.grant,
                                                  memory_);
        if (!created.session) {
            children_.pop_back();
            context.scope.sourceBusy = false;
            return latch(context,
                         created.status == IncrementalCreationStatus::unknownStrategy
                             ? rgnUnsupported
                         : created.status == IncrementalCreationStatus::allocationFailure
                             ? rgnAllocationFailure
                             : rgnCallbackFailure);
        }
        child.query = std::move(created.session);
        reservedStates_ += limits.maximumStates;
        reservedQueued_ += limits.maximumQueuedEntries;
        record(context, child, child.query->report());
        writeReport(child.cached, *output);
        output->grantWork = context.grant.used();
        *id = token;
        context.scope.sourceBusy = false;
        return rgnReady;
    } catch (...) {
        children_.pop_back();
        context.scope.sourceBusy = false;
        throw;
    }
}
CallbackContext* contextFor(uint64_t token) noexcept {
    auto* scope = sourceScope(token);
    if (!scope)
        return nullptr;
    if (!scope->incremental || scope->sourceBusy) {
        scope->failure = SearchSourceStatus::invalid;
        return nullptr;
    }
    return scope->incremental;
}
RgnStatus missingContext(uint64_t token) noexcept {
    return sourceScope(token) ? rgnInvalid : rgnStale;
}
}
using namespace rgn_java;
using namespace rgn_java::incremental_wire;
using namespace rgn_java::search_wire;
using namespace rgn;
struct RgnIncrementalRegistry {
    const std::thread::id owner = std::this_thread::get_id();
    std::shared_ptr<RegistryState> state;
};
namespace {
RgnStatus accessRegistry(const RgnIncrementalRegistry* owner) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!owner)
        return rgnInvalid;
    return owner->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
void inspect(const RgnIncrementalRegistry& owner, RgnSearchRegistryReport& output) noexcept {
    auto& state = *owner.state;
    output = {state.strategies,
              state.keyBytes,
              state.work.used(),
              sizeof(RgnIncrementalRegistry) + sizeof(RegistryState),
              state.retirementFailures};
}
}
RgnStatus rgn_java::incremental_wire::shareRegistry(
    const RgnIncrementalRegistry* handle,
    std::shared_ptr<const IncrementalSearchRegistry>& output) noexcept {
    if (auto code = accessRegistry(handle); code != rgnReady)
        return code;
    output = {handle->state, &handle->state->registry};
    return rgnReady;
}
extern "C" RgnStatus rgnIncrementalRegistryCreate(const RgnSearchRegistryInput* input,
                                                  const RgnSearchDelegationLimits* children,
                                                  RgnIncrementalRegistry** output,
                                                  RgnSearchRegistryReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || !children)
        return rgnInvalid;
    const CallGuard guard;
    try {
        auto owner = std::make_unique<RgnIncrementalRegistry>();
        owner->state = std::make_shared<RegistryState>(*input, *children);
        if (!owner->state->work.consume(1))
            return rgnWorkLimit;
        inspect(*owner, *report);
        *output = owner.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnIncrementalRegistryAdd(RgnIncrementalRegistry* owner,
                                               RgnSearchKey key,
                                               const RgnIncrementalAlgorithmDefinition* definition,
                                               RgnSearchRegistryReport* output) {
    if (auto code = accessRegistry(owner); code != rgnReady)
        return code;
    if (!output)
        return rgnInvalid;
    inspect(*owner, *output);
    if (!definition || !definition->create || !definition->advance || !definition->mutate
        || !definition->copy || !definition->cancel || !definition->destroy || definition->reserved
        || (definition->capabilities & ~(rgnIncrementalMovingStart | rgnIncrementalCanRefresh))
        || !key.data || !key.bytes || key.bytes > PTRDIFF_MAX)
        return rgnInvalid;
    const CallGuard guard;
    auto& state = *owner->state;
    if (state.strategies >= state.limits.maximumStrategies
        || key.bytes > state.limits.maximumKeyBytes - state.keyBytes)
        return rgnMemoryLimit;
    if (!state.work.consume(1) || !state.work.consume(key.bytes)) {
        inspect(*owner, *output);
        return rgnWorkLimit;
    }
    try {
        std::weak_ptr<RegistryState> weak = owner->state;
        const auto owned = *definition;
        // N registrations/B key bytes: O(N+B) retained controls/key storage.
        // K-byte add/hash is average O(K), worst O(N*K); allocator, userdata
        // and integrated entries are separate from these charged setup grants.
        const bool added = state.registry.add(
            std::string(key.data, key.bytes),
            [weak, owned](auto graph, auto request, auto limits, auto& work, auto& memory)
                -> std::unique_ptr<IncrementalSearchSession> {
                auto state = weak.lock();
                if (!state)
                    return {};
                return std::make_unique<CallbackSession>(
                    std::move(state), owned, std::move(graph), request, limits, work, memory);
            });
        if (added) {
            ++state.strategies;
            state.keyBytes += key.bytes;
        }
        inspect(*owner, *output);
        return added ? rgnReady : rgnInvalid;
    } catch (const std::bad_alloc&) {
        inspect(*owner, *output);
        return rgnAllocationFailure;
    } catch (...) {
        inspect(*owner, *output);
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnIncrementalRegistryInspect(const RgnIncrementalRegistry* owner,
                                                   RgnSearchRegistryReport* output) {
    if (auto code = accessRegistry(owner); code != rgnReady)
        return code;
    if (!output)
        return rgnInvalid;
    inspect(*owner, *output);
    return rgnReady;
}
extern "C" RgnStatus rgnIncrementalRegistryDestroy(RgnIncrementalRegistry* owner) {
    if (auto code = accessRegistry(owner); code != rgnReady)
        return code;
    if (owner->state.use_count() != 1 || owner->state->live)
        return rgnAuthorityUnresolved;
    const CallGuard guard;
    delete owner;
    return rgnReady;
}

namespace {
struct Busy {
    SourceScope& scope;
    explicit Busy(SourceScope& input) : scope(input) {
        scope.sourceBusy = true;
    }
    ~Busy() {
        scope.sourceBusy = false;
    }
};
RgnStatus settleView(CallbackContext& context, SearchSourceStatus code) noexcept {
    if (code != SearchSourceStatus::ready && context.scope.failure == SearchSourceStatus::ready)
        context.scope.failure = code;
    return wire(context.scope.status(context.scope.failure));
}
}
extern "C" RgnStatus
rgnIncrementalGraphPresence(uint64_t token, uint64_t state, RgnSearchPresence* output) {
    auto* context = contextFor(token);
    if (!context)
        return missingContext(token);
    if (!output)
        return latch(*context, rgnInvalid);
    Busy busy(context->scope);
    try {
        if (!context->grant.consume(1))
            return rgnWorkLimit;
        ++context->scope.sourceCalls;
        auto result = context->graph->presence({state}, context->work);
        *output = {static_cast<uint32_t>(result.status), result.present ? 1U : 0U};
        return settleView(*context, result.status);
    } catch (const std::bad_alloc&) {
        return latch(*context, rgnAllocationFailure);
    } catch (...) {
        return latch(*context, rgnCallbackFailure);
    }
}
extern "C" RgnStatus
rgnIncrementalGraphEstimate(uint64_t token, uint64_t from, uint64_t to, RgnSearchBound* output) {
    auto* context = contextFor(token);
    if (!context)
        return missingContext(token);
    if (!output)
        return latch(*context, rgnInvalid);
    Busy busy(context->scope);
    try {
        if (!context->grant.consume(1))
            return rgnWorkLimit;
        ++context->scope.sourceCalls;
        auto result = context->graph->estimate({from}, {to}, context->work);
        if (!std::isfinite(result.value) || result.value < 0 || (from == to && result.value != 0))
            result.status = SearchSourceStatus::invalid;
        *output = {static_cast<uint32_t>(result.status), 0, result.value};
        return settleView(*context, result.status);
    } catch (const std::bad_alloc&) {
        return latch(*context, rgnAllocationFailure);
    } catch (...) {
        return latch(*context, rgnCallbackFailure);
    }
}
namespace {
class Consumer final : public SearchArcSink {
public:
    Consumer(CallbackContext& context, RgnSearchArcConsumer callback, void* user)
        : context_(context), callback_(callback), user_(user) {}
    bool offer(const SearchArc& arc) override {
        if (stopped_ || !std::isfinite(arc.cost) || arc.cost < 0) {
            (void)latch(context_, rgnInvalid);
            return false;
        }
        if (!context_.grant.consume(1))
            return false;
        ++context_.scope.generated;
        RgnSearchArc value{
            arc.from.value, arc.target.value, arc.action.value, arc.cost, arc.priority, 0};
        // O(1) borrowed resource pointer, no independent owner/quota. Workspace
        // allocations remain charged to the parent and live through retirement;
        // allocation/host costs are excluded from this scope setup bound.
        SourceScope borrow(context_.work, nullptr, nullptr, context_.scope.workspace);
        const auto code = callback_(user_, borrow.token, &value);
        const auto settled = borrow.status(callbackCode(code));
        if (settled != SearchSourceStatus::ready) {
            stopped_ = true;
            context_.scope.failure = settled;
            return false;
        }
        return true;
    }

private:
    CallbackContext& context_;
    RgnSearchArcConsumer callback_;
    void* user_;
    bool stopped_{};
};
}
extern "C" RgnStatus rgnIncrementalGraphArcs(uint64_t token,
                                             uint64_t state,
                                             uint32_t direction,
                                             RgnSearchArcConsumer callback,
                                             void* user,
                                             uint32_t* output) {
    auto* context = contextFor(token);
    if (!context)
        return missingContext(token);
    if (!output || !callback || direction > rgnSearchIncoming || context->copyOnly)
        return latch(*context, rgnInvalid);
    Busy busy(context->scope);
    try {
        if (!context->grant.consume(1))
            return rgnWorkLimit;
        ++context->scope.sourceCalls;
        Consumer consumer(*context, callback, user);
        auto result = context->graph->arcs(
            {state},
            direction == rgnSearchOutgoing ? SearchAdjacency::outgoing : SearchAdjacency::incoming,
            consumer,
            context->work);
        *output = static_cast<uint32_t>(result);
        return settleView(*context, result);
    } catch (const std::bad_alloc&) {
        return latch(*context, rgnAllocationFailure);
    } catch (...) {
        return latch(*context, rgnCallbackFailure);
    }
}
extern "C" RgnStatus rgnIncrementalChangedState(uint64_t token, uint64_t index, uint64_t* output) {
    auto* context = contextFor(token);
    if (!context)
        return missingContext(token);
    if (!output || !context->changes || index >= context->changes->states().size())
        return latch(*context, rgnInvalid);
    if (!context->grant.consume(1))
        return rgnWorkLimit;
    *output = context->changes->states()[index].value;
    return rgnReady;
}
extern "C" RgnStatus rgnIncrementalDelegateCreate(uint64_t token,
                                                  RgnSearchKey key,
                                                  const RgnIncrementalLimits* limits,
                                                  uint64_t* id,
                                                  RgnIncrementalReport* output) {
    auto* context = contextFor(token);
    if (!context)
        return missingContext(token);
    try {
        return context->owner.createChild(*context, key, limits, id, output);
    } catch (const std::bad_alloc&) {
        return latch(*context, context->owner.allocationStatus(*context));
    } catch (...) {
        return latch(*context, rgnCallbackFailure);
    }
}
namespace {
enum class ChildOperation {
    advance,
    mutate,
    copy,
    release
};
RgnStatus operate(uint64_t token,
                  uint64_t id,
                  ChildOperation operation,
                  uint64_t steps,
                  RgnIncrementalReport* output,
                  RgnIncrementalUpdateReport* update = nullptr,
                  RgnSearchPathStep* path = nullptr,
                  uint64_t* count = nullptr) {
    auto* context = contextFor(token);
    if (!context)
        return missingContext(token);
    auto* child = context->owner.child(id);
    if (!child || !output)
        return latch(*context, rgnInvalid);
    if (context->copyOnly && operation != ChildOperation::copy)
        return latch(*context, rgnInvalid);
    if (operation == ChildOperation::mutate && (!update || context->operation == UINT32_MAX))
        return latch(*context, rgnInvalid);
    if (child->episode != context->episode && operation != ChildOperation::mutate
        && operation != ChildOperation::release)
        return latch(*context, rgnInvalid);
    Busy busy(context->scope);
    try {
        if (!context->grant.consume(1))
            return rgnWorkLimit;
        if (operation == ChildOperation::release)
            return context->owner.releaseChild(*context, id);
        if (operation == ChildOperation::advance) {
            if (steps > *context->steps)
                return latch(*context, rgnInvalid);
            *context->steps -= steps;
            (void)child->query->advance(steps);
        } else if (operation == ChildOperation::mutate) {
            const bool previous = context->irreversible;
            context->irreversible = true;
            child->uncertain = true;
            IncrementalSearchUpdate result;
            if (context->operation == rgnIncrementalUpdateOperation)
                result = child->query->update(
                    context->graph, *context->changes, context->request, context->grant);
            else if (context->operation == rgnIncrementalReanchorOperation)
                result = child->query->reanchor(context->request, context->grant);
            else
                result = child->query->refresh(context->request, context->grant);
            child->uncertain = false;
            if (result.accepted()) {
                child->grant = &context->grant;
                child->episode = context->episode;
            } else
                context->irreversible = previous;
            *update = {static_cast<uint32_t>(result.status),
                       static_cast<uint32_t>(result.problem),
                       result.work,
                       {}};
        } else if (operation == ChildOperation::copy) {
            auto report = child->query->report();
            if (!count || (!path && steps))
                return latch(*context, rgnInvalid);
            *count = report.search.status == SearchStatus::found ? report.search.pathSize : 0;
            if (report.search.status != SearchStatus::found || steps < *count) {
                incremental_wire::writeReport(report, *output);
                return rgnRefused;
            }
            std::pmr::vector<SearchPathStep> staging(&context->scratch);
            staging.resize(*count);
            auto copied = child->query->copyPath(staging);
            if (copied != SearchCopyStatus::copied) {
                context->owner.record(*context, *child, child->query->report());
                incremental_wire::writeReport(child->cached, *output);
                return copied == SearchCopyStatus::workLimit ? latch(*context, rgnWorkLimit)
                       : copied == SearchCopyStatus::stale   ? latch(*context, rgnStale)
                                                             : latch(*context, rgnInvalid);
            }
            for (std::size_t i = 0; i < staging.size(); ++i) {
                auto& value = staging[i];
                path[i] = {value.state.value,
                           value.action ? value.action->value : 0,
                           value.cost,
                           value.action ? 1U : 0U,
                           0};
            }
        }
        context->owner.record(*context, *child, child->query->report());
        incremental_wire::writeReport(child->cached, *output);
        output->grantWork = child->grant->used();
        if (update)
            update->current = *output;
        auto phase = child->cached.search.status;
        if (phase != SearchStatus::found && phase != SearchStatus::noPath
            && phase != SearchStatus::inProgress && phase != SearchStatus::cancelled)
            return latch(*context, queryStatus(phase));
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return latch(*context, context->owner.allocationStatus(*context));
    } catch (...) {
        return latch(*context, rgnCallbackFailure);
    }
}
}
extern "C" RgnStatus rgnIncrementalDelegateAdvance(uint64_t token,
                                                   uint64_t id,
                                                   uint64_t steps,
                                                   RgnIncrementalReport* output) {
    return operate(token, id, ChildOperation::advance, steps, output);
}
extern "C" RgnStatus
rgnIncrementalDelegateMutate(uint64_t token, uint64_t id, RgnIncrementalUpdateReport* output) {
    if (!output) {
        auto* context = contextFor(token);
        return context ? latch(*context, rgnInvalid) : missingContext(token);
    }
    return operate(token, id, ChildOperation::mutate, 0, &output->current, output);
}
extern "C" RgnStatus rgnIncrementalDelegateCopy(uint64_t token,
                                                uint64_t id,
                                                RgnSearchPathStep* output,
                                                uint64_t capacity,
                                                uint64_t* count,
                                                RgnIncrementalReport* report) {
    return operate(token, id, ChildOperation::copy, capacity, report, nullptr, output, count);
}
extern "C" RgnStatus rgnIncrementalRemainingSteps(uint64_t token, uint64_t* output) {
    auto* context = contextFor(token);
    if (!context)
        return missingContext(token);
    if (!output)
        return latch(*context, rgnInvalid);
    *output = *context->steps;
    return rgnReady;
}

extern "C" RgnStatus rgnIncrementalDelegateRelease(uint64_t token, uint64_t id) {
    RgnIncrementalReport ignored{};
    return operate(token, id, ChildOperation::release, 0, &ignored);
}
